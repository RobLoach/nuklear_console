#ifndef NK_CONSOLE_CONFIRM_H__
#define NK_CONSOLE_CONFIRM_H__

/**
 * Data for Confirm dialog widgets.
 */
typedef struct nk_console_confirm_data {
    struct nk_console* question; /** Displays the dialog's label. */
    struct nk_console* yes; /** The Yes button. */
    struct nk_console* no; /** The No button, which Back also triggers. */
    struct nk_console* return_parent; /** The active parent to return to when the dialog closes, or NULL while it isn't shown. */
    struct nk_console* return_widget; /** The widget that was focused when the dialog was shown. */
} nk_console_confirm_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Create a Confirm dialog, which asks the user a Yes or No question, like "Quit game?".
 *
 * The dialog isn't displayed in @p parent. Instead, nk_console_confirm_show() makes it the active parent, showing the
 * text along with a row of No and Yes buttons, with No focused. Choosing either button, or pressing Back, closes the
 * dialog and returns focus to the widget that was focused when it was shown. Back acts as No.
 *
 * To ask about something else, like "Delete Slot 2?", change the question with nk_console_set_label() before showing it.
 *
 * @param parent The parent widget.
 * @param text The question to display, or NULL for none.
 * @param yes_label The Yes button's label, or NULL for "Yes".
 * @param no_label The No button's label, or NULL for "No".
 * @param on_yes Invoked with the Yes button and @p user_data when Yes is chosen. May be NULL.
 * @param on_no Invoked with the No button and @p user_data when No is chosen, or Back is pressed. May be NULL.
 * @param user_data Custom user data passed to @p on_yes and @p on_no.
 *
 * @return The created widget.
 *
 * @see nk_console_confirm_show()
 * @see nk_console_confirm_onclick()
 */
NK_API nk_console* nk_console_confirm(nk_console* parent, const char* text, const char* yes_label, const char* no_label, nk_console_event on_yes, nk_console_event on_no, void* user_data);

/**
 * Show the given Confirm dialog, making it the active parent until Yes, No or Back is chosen.
 *
 * @param confirm The Confirm dialog to show.
 */
NK_API void nk_console_confirm_show(nk_console* confirm);

/**
 * Show the Confirm dialog passed as user data; suitable as an NK_CONSOLE_EVENT_CLICKED callback.
 *
 * @code
 * nk_console* quit = nk_console_confirm(console, "Quit game?", NULL, NULL, on_quit, NULL, NULL);
 * nk_console_button_onclick_handler(console, "Quit", nk_console_confirm_onclick, quit, NULL);
 * @endcode
 *
 * @param widget The widget that was clicked.
 * @param confirm The Confirm dialog to show.
 */
NK_API void nk_console_confirm_onclick(nk_console* widget, void* confirm);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_CONFIRM_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_CONFIRM_IMPLEMENTATION_ONCE
#define NK_CONSOLE_CONFIRM_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Whether or not @p widget is @p root or one of its descendants. Only compares pointers, so @p widget may be freed.
 *
 * @internal
 */
static nk_bool nk_console_confirm_exists(nk_console* root, const nk_console* widget) {
    if (root == widget) {
        return nk_true;
    }
    for (size_t i = 0; i < cvector_size(root->children); ++i) {
        if (root->children[i] != NULL && nk_console_confirm_exists(root->children[i], widget)) {
            return nk_true;
        }
    }
    return nk_false;
}

/**
 * Close the Confirm dialog, returning to the parent and widget that were active when it was shown.
 *
 * @internal
 */
static void nk_console_confirm_close(nk_console* confirm) {
    nk_console_confirm_data* data = (nk_console_confirm_data*)confirm->data;
    NK_ASSERT(data != NULL);

    // Fall back to the dialog's parent when it was made active without nk_console_confirm_show(), or when the parent
    // to return to was freed while the dialog was shown. A widget without children took a freed parent's address.
    // Don't return to another dialog that was answered in the meantime either.
    nk_console* return_parent = data->return_parent;
    if (!nk_console_confirm_exists(nk_console_get_top(confirm), return_parent) || return_parent->children == NULL ||
        (return_parent->type == NK_CONSOLE_CONFIRM && ((nk_console_confirm_data*)return_parent->data)->return_parent == NULL)) {
        return_parent = confirm->parent;
    }
    data->return_parent = NULL;

    // Restore focus to the widget that was focused, as long as it's still there. Going back focused the dialog instead.
    if (nk_console_confirm_exists(return_parent, data->return_widget)) {
        nk_console_set_active_widget(data->return_widget);
    }
    nk_console_set_active_parent(return_parent);
}

/**
 * Handle the click event for the Yes and No buttons, which sit in a row within the dialog.
 *
 * @internal
 */
static void nk_console_confirm_button_click(nk_console* button, void* user_data) {
    NK_UNUSED(user_data);
    NK_ASSERT(button != NULL && button->parent != NULL && button->parent->parent != NULL);
    nk_console_confirm_close(button->parent->parent);
}

/**
 * Handle Back on the dialog, which acts as clicking No.
 *
 * @internal
 */
static void nk_console_confirm_back(nk_console* confirm, void* user_data) {
    NK_UNUSED(user_data);
    nk_console_confirm_data* data = (nk_console_confirm_data*)confirm->data;
    NK_ASSERT(data != NULL);
    nk_console_trigger_event(data->no, NK_CONSOLE_EVENT_CLICKED);
}

/**
 * Display the dialog's label as its question, or nothing when it doesn't have one.
 *
 * @internal
 */
static void nk_console_confirm_update_question(nk_console* confirm) {
    nk_console* question = ((nk_console_confirm_data*)confirm->data)->question;
    nk_console_set_label(question, confirm->label, confirm->label_length);
    question->visible = question->label != NULL && question->label[0] != '\0';
}

NK_API void nk_console_confirm_show(nk_console* confirm) {
    NK_ASSERT(confirm != NULL);
    nk_console_confirm_data* data = (nk_console_confirm_data*)confirm->data;
    NK_ASSERT(data != NULL);

    nk_console* active_parent = nk_console_active_parent(confirm);
    if (active_parent == confirm) {
        return;
    }

    nk_console_confirm_update_question(confirm);

    // Remember where to return to.
    data->return_parent = active_parent;
    data->return_widget = active_parent->activeWidget;

    // Focus the No button, so that confirming takes a deliberate move.
    nk_console_set_active_widget(data->no);

    // Switch to the dialog, consuming the input that showed it.
    nk_console_set_active_parent(confirm);
    nk_console_top_data* top_data = (nk_console_top_data*)nk_console_get_top(confirm)->data;
    top_data->input_processed = nk_true;

    // Scroll up to the question, rather than to the buttons below it.
    top_data->scroll_to_widget = data->question->visible ? data->question : data->no->parent;
}

NK_API void nk_console_confirm_onclick(nk_console* widget, void* confirm) {
    NK_UNUSED(widget);
    nk_console_confirm_show((nk_console*)confirm);
}

NK_API nk_console* nk_console_confirm(nk_console* parent, const char* text, const char* yes_label, const char* no_label, nk_console_event on_yes, nk_console_event on_no, void* user_data) {
    // Create the widget data.
    nk_console_confirm_data* data = (nk_console_confirm_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_confirm_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_confirm_data));

    // The dialog itself isn't displayed in the parent, only its children are when it's shown, so don't leave a gap in rows.
    // Stay with the row's tree or tab, so that the dialog is freed along with it.
    while (parent->type == NK_CONSOLE_ROW) {
        parent = parent->container != NULL ? parent->container : parent->parent;
    }
    nk_console* confirm = nk_console_label(parent, text);
    confirm->type = NK_CONSOLE_CONFIRM;
    confirm->data = (void*)data;
    confirm->selectable = nk_false;
    confirm->render = NULL;
    nk_console_add_event(confirm, NK_CONSOLE_EVENT_BACK, &nk_console_confirm_back);

    // The question.
    data->question = nk_console_label(confirm, NULL);
    nk_console_confirm_update_question(confirm);

    // The No and Yes buttons, with No on the left. The dialog closes before the user's callbacks are invoked.
    nk_console* row = nk_console_row_begin(confirm);
    data->no = nk_console_button_onclick(row, no_label != NULL ? no_label : "No", &nk_console_confirm_button_click);
    data->yes = nk_console_button_onclick(row, yes_label != NULL ? yes_label : "Yes", &nk_console_confirm_button_click);
    if (on_yes != NULL) {
        nk_console_add_event_handler(data->yes, NK_CONSOLE_EVENT_CLICKED, on_yes, user_data, NULL);
    }
    if (on_no != NULL) {
        nk_console_add_event_handler(data->no, NK_CONSOLE_EVENT_CLICKED, on_no, user_data, NULL);
    }
    nk_console_row_end(row);

    return confirm;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_CONFIRM_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
