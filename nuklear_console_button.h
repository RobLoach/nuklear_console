#ifndef NK_CONSOLE_BUTTON_H__
#define NK_CONSOLE_BUTTON_H__

typedef struct nk_console_button_data {
    enum nk_symbol_type symbol;
    struct nk_image image;
    nk_bool has_image;

    /**
     * When set, draws the button's content over an empty button frame, instead of its label, symbol or image.
     *
     * Used by widgets that build on the button, like the card. Called while the button's focus highlight is
     * applied, so it can use the context's button text colors.
     */
    void (*draw)(struct nk_console* button, struct nk_rect bounds);
} nk_console_button_data;

#if defined(__cplusplus)
extern "C" {
#endif

/** Add a button widget to @p parent. @return The new button widget. */
NK_API nk_console* nk_console_button(nk_console* parent, const char* text);
/** Render the button widget. @return The bounding rect. */
NK_API struct nk_rect nk_console_button_render(nk_console* console);
/** Navigate back to the parent menu; suitable as an NK_CONSOLE_EVENT_CLICKED callback. */
NK_API void nk_console_button_back(nk_console* button, void* user_data);
/** Add a button that fires @p onclick when clicked. @return The new button widget. */
NK_API nk_console* nk_console_button_onclick(nk_console* parent, const char* text, nk_console_event onclick);
/** Add a button with a full event handler (user data + destructor). @return The new button widget. */
NK_API nk_console* nk_console_button_onclick_handler(nk_console* parent, const char* text, nk_console_event callback, void* data, nk_console_event destructor);

/** Return the symbol type shown on the left side of @p button. */
NK_API enum nk_symbol_type nk_console_button_get_symbol(nk_console* button);
/** Set the symbol shown on the left side of @p button. */
NK_API void nk_console_button_set_symbol(nk_console* button, enum nk_symbol_type symbol);

/** Set an image to display on the left side of @p button. */
NK_API void nk_console_button_set_image(nk_console* button, struct nk_image image);
/** Return the image displayed on the left side of @p button. */
NK_API struct nk_image nk_console_button_get_image(nk_console* button);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_BUTTON_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_BUTTON_IMPLEMENTATION_ONCE
#define NK_CONSOLE_BUTTON_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

NK_API enum nk_symbol_type nk_console_button_get_symbol(nk_console* button) {
    NK_ASSERT(button != NULL);
    NK_ASSERT(button->data != NULL);
    nk_console_button_data* data = (nk_console_button_data*)button->data;
    return data->symbol;
}

NK_API void nk_console_button_set_symbol(nk_console* button, enum nk_symbol_type symbol) {
    NK_ASSERT(button != NULL);
    NK_ASSERT(button->data != NULL);
    nk_console_button_data* data = (nk_console_button_data*)button->data;
    data->symbol = symbol;
}

NK_API void nk_console_button_set_image(nk_console* button, struct nk_image image) {
    NK_ASSERT(button != NULL);
    NK_ASSERT(button->data != NULL);
    nk_console_button_data* data = (nk_console_button_data*)button->data;
    data->image = image;
    data->has_image = nk_true;
}

NK_API struct nk_image nk_console_button_get_image(nk_console* button) {
    NK_ASSERT(button != NULL);
    NK_ASSERT(button->data != NULL);
    nk_console_button_data* data = (nk_console_button_data*)button->data;
    return data->image;
}

/**
 * Render the widget as a button that displays the given label, rather than the widget's own.
 *
 * @internal
 */
static struct nk_rect nk_console_button_render_label(nk_console* console, const char* label, int label_length) {
    nk_console_button_data* data = (nk_console_button_data*)console->data;
    NK_ASSERT(data != NULL);

    nk_console* top = nk_console_get_top(console);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;

    nk_console_layout_widget(console);

    struct nk_rect widget_bounds = nk_layout_widget_bounds(console->ctx);

    if (console->disabled) {
        nk_widget_disable_begin(console->ctx);
    }

    // Check the button state.
    nk_bool selected = nk_false;
    if (!console->disabled && nk_console_is_active_widget(console) && !top_data->input_processed && nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_A)) {
        selected = nk_true;
    }

    // Apply the style.
    struct nk_style_item buttonStyle = console->ctx->style.button.normal;
    struct nk_color textColor = console->ctx->style.button.text_normal;
    if (nk_console_is_active_widget(console)) {
        if (selected) {
            console->ctx->style.button.normal = console->ctx->style.button.active;
            console->ctx->style.button.text_normal = console->ctx->style.button.text_active;
        }
        else {
            console->ctx->style.button.normal = console->ctx->style.button.hover;
            console->ctx->style.button.text_normal = console->ctx->style.button.text_hover;
        }
    }

    // Display the button.
    if (data->draw != NULL) {
        // Draw an empty button frame, and let the widget draw its own content over it. The layout's widget bounds
        // span the whole row, so use the button's own on-screen bounds, which follow scrolling and row columns.
        struct nk_rect draw_bounds = nk_widget_bounds(console->ctx);
        selected |= nk_button_symbol(console->ctx, NK_SYMBOL_NONE);
        data->draw(console, draw_bounds);
    }
    else if (!data->has_image) {
        if (label_length <= 0) {
            // Check if there is a Label
            if (label != NULL && nk_strlen(label) > 0) {
                if (data->symbol == NK_SYMBOL_NONE) {
                    selected |= nk_button_label(console->ctx, label);
                }
                else {
                    selected |= nk_button_symbol_label(console->ctx, data->symbol, label, console->alignment);
                }
            }
            else {
                // Display the button as just a symbol?
                selected |= nk_button_symbol(console->ctx, data->symbol);
            }
        }
        else {
            if (data->symbol == NK_SYMBOL_NONE) {
                selected |= nk_button_text(console->ctx, label, label_length);
            }
            else {
                selected |= nk_button_symbol_text(console->ctx, data->symbol, label, label_length, console->alignment);
            }
        }
    }
    else {
        // Display the button with an image
        if (label_length > 0) {
            selected |= nk_button_image_text(console->ctx, data->image, label, label_length, console->alignment);
        }
        else if (label != NULL && nk_strlen(label) > 0) {
            selected |= nk_button_image_label(console->ctx, data->image, label, console->alignment);
        }
        else {
            selected |= nk_button_image(console->ctx, data->image);
        }
    }

    // Restore the styles
    console->ctx->style.button.normal = buttonStyle;
    console->ctx->style.button.text_normal = textColor;

    // Act on the button
    if (selected) {
        top_data->input_processed = nk_true;

        // Trigger the click event. If no event was invoked, switch the parent.
        if (nk_console_trigger_event(console, NK_CONSOLE_EVENT_CLICKED) == nk_false) {
            if (console->children != NULL) {
                nk_console_set_active_parent(console);
            }
        }
    }

    if (console->disabled) {
        nk_widget_disable_end(console->ctx);
    }

    // Allow switching up/down in widgets
    if (nk_console_is_active_widget(console)) {
        nk_console_check_up_down(console);
        nk_console_check_tooltip(console);
    }

    return widget_bounds;
}

NK_API struct nk_rect nk_console_button_render(nk_console* console) {
    return nk_console_button_render_label(console, console->label, console->label_length);
}

/**
 * Create a button.
 */
NK_API nk_console* nk_console_button(nk_console* parent, const char* text) {
    // Create the widget data.
    nk_console_button_data* data = (nk_console_button_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_button_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_button_data));

    nk_console* button = nk_console_label(parent, text);
    button->type = NK_CONSOLE_BUTTON;
    button->data = (void*)data;
    button->selectable = nk_true;
    button->columns = 1;
    button->render = nk_console_button_render;
    return button;
}

/**
 * Take action on a BACK button.
 */
NK_API void nk_console_button_back(nk_console* button, void* user_data) {
    NK_UNUSED(user_data);
    NK_ASSERT(button != NULL);
    nk_console_navigate_back(button->parent);
}

NK_API nk_console* nk_console_button_onclick(nk_console* parent, const char* text, nk_console_event onclick) {
    nk_console* button = nk_console_button(parent, text);
    nk_console_add_event(button, NK_CONSOLE_EVENT_CLICKED, onclick);
    return button;
}

NK_API nk_console* nk_console_button_onclick_handler(nk_console* parent, const char* text, nk_console_event callback, void* data, nk_console_event destructor) {
    nk_console* button = nk_console_button(parent, text);
    nk_console_add_event_handler(button, NK_CONSOLE_EVENT_CLICKED, callback, data, destructor);
    return button;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_BUTTON_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
