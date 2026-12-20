#ifndef NK_CONSOLE_PAGINATION_H__
#define NK_CONSOLE_PAGINATION_H__

#ifndef NK_CONSOLE_PAGINATION_TEXT
/**
 * The text displayed before the page indicator, like "Page 2/5".
 */
#define NK_CONSOLE_PAGINATION_TEXT "Page"
#endif

typedef struct nk_console_pagination_data {
    struct nk_console** referenced_children; /** The widgets the pagination shows, which are siblings of the pagination widget. */
    int items_per_page; /** The amount of widgets shown on each page. */
    int page; /** The index of the current page. */
    char text[64]; /** The page indicator text, like "Page 2/5". */
} nk_console_pagination_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Create a Pagination widget, which shows the widgets added to it a page at a time, along with ◀ / ▶ controls and a "Page 2/5" indicator.
 *
 * Add widgets to it with the usual widget functions. Flip pages with LB/RB (Shift+Up/Down on keyboard) while the controls or a widget on the
 * page is focused, with Left/Right when the controls are focused, or by clicking the arrows. Pages don't wrap around. Changing the page
 * triggers NK_CONSOLE_EVENT_CHANGED, and when focus was on the page, moves it to the first selectable widget of the new page.
 *
 * Up/Down move between the widgets of the current page. Moving down from the last widget of the page leaves the pagination, rather than
 * flipping to the next page, and moving up from the first one focuses the controls.
 *
 * Widgets the user hides, through their `visible` flag, don't take up a spot on a page. Disabled widgets do.
 *
 * @param parent The parent widget.
 * @param items_per_page The amount of widgets to show on each page. Values below 1 are treated as 1.
 *
 * @return The created widget.
 */
NK_API nk_console* nk_console_pagination(nk_console* parent, int items_per_page);

/**
 * Get the index of the current page.
 *
 * @param pagination The Pagination widget.
 *
 * @return The zero-based index of the current page.
 */
NK_API int nk_console_pagination_page(nk_console* pagination);

/**
 * Get the amount of pages.
 *
 * @param pagination The Pagination widget.
 *
 * @return The amount of pages, which is at least 1, even without any widgets.
 */
NK_API int nk_console_pagination_page_count(nk_console* pagination);

/**
 * Switch to the given page, triggering NK_CONSOLE_EVENT_CHANGED when the page changes.
 *
 * @param pagination The Pagination widget.
 * @param page The zero-based index of the page, which is clamped to the available pages.
 */
NK_API void nk_console_pagination_set_page(nk_console* pagination, int page);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_PAGINATION_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_PAGINATION_IMPLEMENTATION_ONCE
#define NK_CONSOLE_PAGINATION_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

NK_API int nk_console_pagination_page_count(nk_console* pagination) {
    NK_ASSERT(pagination != NULL);
    NK_ASSERT(pagination->data != NULL);
    NK_ASSERT(pagination->type == NK_CONSOLE_PAGINATION);
    nk_console_pagination_data* data = (nk_console_pagination_data*)pagination->data;

    // Only the widgets the user hasn't hidden take up a spot.
    int count = 0;
    for (size_t i = 0; i < cvector_size(data->referenced_children); i++) {
        if (data->referenced_children[i]->visible) {
            count++;
        }
    }
    return count <= 0 ? 1 : (count + data->items_per_page - 1) / data->items_per_page;
}

NK_API int nk_console_pagination_page(nk_console* pagination) {
    NK_ASSERT(pagination != NULL);
    NK_ASSERT(pagination->data != NULL);
    NK_ASSERT(pagination->type == NK_CONSOLE_PAGINATION);
    nk_console_pagination_data* data = (nk_console_pagination_data*)pagination->data;
    int count = nk_console_pagination_page_count(pagination);
    return data->page >= count ? count - 1 : data->page;
}

/**
 * Get the first selectable widget on the current page, or NULL if there isn't one.
 */
static nk_console* nk_console_pagination_first_selectable(nk_console* pagination) {
    nk_console_pagination_data* data = (nk_console_pagination_data*)pagination->data;
    for (size_t i = 0; i < cvector_size(data->referenced_children); i++) {
        if (nk_console_selectable(data->referenced_children[i])) {
            return data->referenced_children[i];
        }
    }
    return NULL;
}

/**
 * Show the current page's widgets, and hide all the others. Widgets within those, like a Tree's children, follow along.
 *
 * When focus was on a widget that is no longer shown, it moves to the first selectable widget of the page.
 */
static void nk_console_pagination_apply(nk_console* pagination) {
    nk_console_pagination_data* data = (nk_console_pagination_data*)pagination->data;

    // Keep the page within bounds, as widgets may have been removed or hidden.
    data->page = nk_console_pagination_page(pagination);
    int spot = 0;
    for (size_t i = 0; i < cvector_size(data->referenced_children); i++) {
        nk_console* child = data->referenced_children[i];
        child->hidden = (child->visible && spot / data->items_per_page == data->page) ? nk_false : nk_true;
        if (child->visible) {
            spot++;
        }
    }

    // Move focus off of a widget that is now on another page.
    nk_console* screen = pagination->parent;
    nk_console* active = screen != NULL ? screen->activeWidget : NULL;
    if (active != NULL && nk_console_is_within(active, pagination) && !nk_console_selectable(active)) {
        nk_console* target = nk_console_pagination_first_selectable(pagination);
        if (target == NULL && nk_console_selectable(pagination)) {
            target = pagination;
        }
        if (target != NULL) {
            nk_console_set_active_widget(target);
            nk_console* top = nk_console_get_top(pagination);
            ((nk_console_top_data*)top->data)->scroll_to_widget = target;
        }
    }
}

/**
 * Switch to the given page, clamped to the available pages.
 *
 * @return True if the page changed.
 */
static nk_bool nk_console_pagination_switch(nk_console* pagination, int page) {
    nk_console_pagination_data* data = (nk_console_pagination_data*)pagination->data;
    int count = nk_console_pagination_page_count(pagination);
    if (page >= count) {
        page = count - 1;
    }
    if (page < 0) {
        page = 0;
    }
    if (page == nk_console_pagination_page(pagination)) {
        return nk_false;
    }

    data->page = page;
    nk_console_pagination_apply(pagination);

    // Force the scrollbar to update if needed.
    nk_console* top = nk_console_get_top(pagination);
    if (top != NULL && top->data != NULL) {
        ((nk_console_top_data*)top->data)->scrollbar_hidden = nk_true;
    }

    nk_console_trigger_event(pagination, NK_CONSOLE_EVENT_CHANGED);
    return nk_true;
}

/**
 * Flip to the next or previous page, without wrapping around the ends.
 *
 * @return True if the page changed.
 */
static nk_bool nk_console_pagination_step(nk_console* pagination, int direction) {
    if (pagination->disabled) {
        return nk_false;
    }
    return nk_console_pagination_switch(pagination, nk_console_pagination_page(pagination) + direction);
}

/**
 * Find the Pagination widget that LB/RB should flip for the given widget: the pagination itself, or the closest one showing the widget.
 */
static nk_console* nk_console_pagination_find_for(nk_console* widget) {
    for (nk_console* w = widget; w != NULL; w = w->container) {
        if (w->type == NK_CONSOLE_PAGINATION) {
            return w;
        }
    }
    return NULL;
}

/**
 * Forget a widget the pagination references when the widget is freed.
 */
static void nk_console_pagination_child_destroyed(nk_console* child, void* user_data) {
    nk_console* pagination = (nk_console*)user_data;
    nk_console_pagination_data* data = (nk_console_pagination_data*)pagination->data;
    for (size_t i = 0; i < cvector_size(data->referenced_children); i++) {
        if (data->referenced_children[i] == child) {
            cvector_erase(data->referenced_children, i);
            break;
        }
    }

    // The widgets after it move up a spot, and the current page may no longer exist.
    nk_console_pagination_apply(pagination);
}

/**
 * Have the pagination show the given widget, which is a sibling of the pagination widget.
 */
static void nk_console_pagination_reference(nk_console* pagination, nk_console* child) {
    nk_console_pagination_data* data = (nk_console_pagination_data*)pagination->data;
    cvector_push_back(data->referenced_children, child);
    nk_console_add_event_handler(child, NK_CONSOLE_EVENT_DESTROYED, &nk_console_pagination_child_destroyed, pagination, NULL);
    child->container = pagination;
    nk_console_pagination_apply(pagination);
}

/**
 * Free all the widgets the pagination references, removing them from the parent.
 */
static void nk_console_pagination_free_referenced(nk_console* pagination) {
    nk_console_pagination_data* data = (nk_console_pagination_data*)pagination->data;

    // Freeing a tree also frees its children, which may change the list, so always take the first.
    while (cvector_size(data->referenced_children) > 0) {
        nk_console* child = data->referenced_children[0];
        cvector_erase(data->referenced_children, 0);
        child->container = NULL;

        // The child is going away, so stop listening for it being destroyed.
        nk_console_remove_event_handler(child, NK_CONSOLE_EVENT_DESTROYED, &nk_console_pagination_child_destroyed, pagination);

        // When the parent is freeing all its children, they're already detached from it, and the parent frees them itself.
        if (nk_console_get_widget_index(child) >= 0) {
            nk_console_free(child);
        }
    }
    data->page = 0;
}

static void nk_console_pagination_event_destroyed(nk_console* pagination, void* user_data) {
    NK_UNUSED(user_data);
    nk_console_pagination_data* data = (nk_console_pagination_data*)pagination->data;
    if (data == NULL || data->referenced_children == NULL) {
        return;
    }

    nk_console_pagination_free_referenced(pagination);
    cvector_free(data->referenced_children);
    data->referenced_children = NULL;
}

/**
 * Append the given text to the buffer, keeping it null terminated.
 *
 * @return The new length of the text in the buffer.
 */
static int nk_console_pagination_append(char* buffer, int length, int size, const char* text) {
    while (*text != '\0' && length < size - 1) {
        buffer[length++] = *text++;
    }
    buffer[length] = '\0';
    return length;
}

/**
 * Append the given non-negative number to the buffer, keeping it null terminated.
 *
 * @return The new length of the text in the buffer.
 */
static int nk_console_pagination_append_int(char* buffer, int length, int size, int value) {
    char digits[16];
    int count = 0;
    do {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    } while (value > 0 && count < (int)sizeof(digits));

    // The digits were collected in reverse.
    while (count > 0 && length < size - 1) {
        buffer[length++] = digits[--count];
    }
    buffer[length] = '\0';
    return length;
}

static struct nk_rect nk_console_pagination_render(nk_console* pagination) {
    NK_ASSERT(pagination != NULL);
    NK_ASSERT(pagination->data != NULL);
    nk_console_pagination_data* data = (nk_console_pagination_data*)pagination->data;
    struct nk_context* ctx = pagination->ctx;

    // Pick up any widgets the user has hidden or shown since the last frame.
    nk_console_pagination_apply(pagination);
    int page = data->page;
    int count = nk_console_pagination_page_count(pagination);

    // Build the page indicator, like "Page 2/5".
    int size = (int)sizeof(data->text);
    int length = nk_console_pagination_append(data->text, 0, size, NK_CONSOLE_PAGINATION_TEXT);
    length = nk_console_pagination_append(data->text, length, size, " ");
    length = nk_console_pagination_append_int(data->text, length, size, page + 1);
    length = nk_console_pagination_append(data->text, length, size, "/");
    nk_console_pagination_append_int(data->text, length, size, count);

    // ◀, the page indicator, and ▶.
    static const float ratios[] = {0.2f, 0.6f, 0.2f};
    nk_layout_row(ctx, NK_DYNAMIC, nk_console_layout_height(pagination), 3, ratios);
    struct nk_rect widget_bounds = nk_layout_widget_bounds(ctx);

    // Previous page, which is disabled on the first page.
    nk_bool previous_disabled = pagination->disabled || page <= 0;
    if (previous_disabled) {
        nk_widget_disable_begin(ctx);
    }
    nk_bool previous_clicked = nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_LEFT);
    if (previous_disabled) {
        nk_widget_disable_end(ctx);
    }

    // Highlight the page indicator when the pagination controls are focused.
    nk_bool active = nk_console_is_active_widget(pagination);
    struct nk_style_item normal_active = ctx->style.selectable.normal_active;
    struct nk_color text_normal_active = ctx->style.selectable.text_normal_active;
    if (active) {
        ctx->style.selectable.normal_active = ctx->style.selectable.hover_active;
        ctx->style.selectable.text_normal_active = ctx->style.selectable.text_hover_active;
    }
    if (pagination->disabled) {
        nk_widget_disable_begin(ctx);
    }
    nk_select_label(ctx, data->text, NK_TEXT_CENTERED, active);
    if (pagination->disabled) {
        nk_widget_disable_end(ctx);
    }
    ctx->style.selectable.normal_active = normal_active;
    ctx->style.selectable.text_normal_active = text_normal_active;

    // Next page, which is disabled on the last page.
    nk_bool next_disabled = pagination->disabled || page >= count - 1;
    if (next_disabled) {
        nk_widget_disable_begin(ctx);
    }
    struct nk_rect next_bounds = nk_layout_widget_bounds(ctx);
    nk_bool next_clicked = nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_RIGHT);
    if (next_disabled) {
        nk_widget_disable_end(ctx);
    }

    // Cover all three widgets.
    widget_bounds.w = next_bounds.x + next_bounds.w - widget_bounds.x;

    if (previous_clicked && !previous_disabled) {
        nk_console_pagination_step(pagination, -1);
    }
    else if (next_clicked && !next_disabled) {
        nk_console_pagination_step(pagination, 1);
    }

    // Left/Right flip pages while the pagination controls are focused.
    if (active && !pagination->disabled) {
        nk_console* top = nk_console_get_top(pagination);
        nk_console_top_data* top_data = (nk_console_top_data*)top->data;
        if (!top_data->input_processed) {
            if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LEFT)) {
                nk_console_pagination_step(pagination, -1);
                top_data->input_processed = nk_true;
            }
            else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RIGHT)) {
                nk_console_pagination_step(pagination, 1);
                top_data->input_processed = nk_true;
            }
        }
        nk_console_check_up_down(pagination);
        nk_console_check_tooltip(pagination);
    }

    return widget_bounds;
}

NK_API void nk_console_pagination_set_page(nk_console* pagination, int page) {
    NK_ASSERT(pagination != NULL);
    NK_ASSERT(pagination->data != NULL);
    NK_ASSERT(pagination->type == NK_CONSOLE_PAGINATION);
    nk_console_pagination_switch(pagination, page);
}

NK_API nk_console* nk_console_pagination(nk_console* parent, int items_per_page) {
    NK_ASSERT(parent != NULL);

    nk_console_pagination_data* data = (nk_console_pagination_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_pagination_data));
    if (data == NULL) {
        return NULL;
    }
    nk_zero(data, sizeof(nk_console_pagination_data));
    data->items_per_page = items_per_page < 1 ? 1 : items_per_page;

    nk_console* pagination = nk_console_label(parent, NULL);
    if (pagination == NULL) {
        NK_CONSOLE_FREE(nk_handle_id(0), data);
        return NULL;
    }
    pagination->type = NK_CONSOLE_PAGINATION;
    pagination->data = (void*)data;
    pagination->selectable = nk_true;
    pagination->render = nk_console_pagination_render;
    nk_console_add_event(pagination, NK_CONSOLE_EVENT_DESTROYED, &nk_console_pagination_event_destroyed);

    return pagination;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_PAGINATION_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
