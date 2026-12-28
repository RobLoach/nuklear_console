#ifndef NK_CONSOLE_SIDEBAR_H__
#define NK_CONSOLE_SIDEBAR_H__

#ifndef NK_CONSOLE_SIDEBAR_RATIO
/**
 * The default width of a Sidebar's list of items, as a ratio of the Sidebar's width.
 *
 * @see nk_console_sidebar_set_ratio()
 */
#define NK_CONSOLE_SIDEBAR_RATIO 0.3f
#endif

typedef struct nk_console_sidebar_data {
    struct nk_console* selected; /** The selected item, or NULL when there are no items. */
    float ratio; /** The width of the list of items, as a ratio of the Sidebar's width. */
    nk_bool detail_focused; /** Whether focus is on the selected item's widgets, rather than on the list of items. */
    nk_bool scroll_to_active; /** Internal: when set, the panes scroll to show the selected item and its active widget. */
    nk_bool list_overflow; /** Internal: whether the list of items was taller than its pane last frame. */
    nk_bool detail_overflow; /** Internal: whether the selected item's widgets were taller than their pane last frame. */
    float list_height; /** Internal: the height the list of items needed last frame. */
    nk_uint list_scroll_x, list_scroll_y; /** Internal: the scroll offset of the list of items. */
    nk_uint detail_scroll_x, detail_scroll_y; /** Internal: the scroll offset of the selected item's widgets. */
} nk_console_sidebar_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Create a Sidebar widget, which displays a vertical list of items on the left, and the selected item's widgets on the right.
 *
 * While the list is focused, Up/Down select an item, and Right or A move focus to the item's widgets. While the item's
 * widgets are focused, Back, or Left when the focused widget doesn't use it, returns focus to the list.
 *
 * The Sidebar fills the rest of the window's height, unless a height is set with nk_console_set_height().
 *
 * @param parent The parent widget.
 *
 * @return The created widget.
 *
 * @see nk_console_sidebar_item()
 */
NK_API nk_console* nk_console_sidebar(nk_console* parent);

/**
 * Add an item to the given Sidebar widget. Widgets added to the item are only displayed while the item is selected.
 *
 * @param sidebar The Sidebar widget.
 * @param label The label displayed in the list of items.
 *
 * @return The created item, which widgets can be added to.
 */
NK_API nk_console* nk_console_sidebar_item(nk_console* sidebar, const char* label);

/**
 * Get whether or not the given item is the selected item.
 *
 * @param item The item to check.
 *
 * @return True if the item is selected, false otherwise.
 */
NK_API nk_bool nk_console_sidebar_selected(nk_console* item);

/**
 * Select the given item.
 *
 * @param item The item to select.
 */
NK_API void nk_console_sidebar_set_selected(nk_console* item);

/**
 * Get the selected item.
 *
 * @param sidebar The Sidebar widget.
 *
 * @return The selected item, or NULL when there are no items.
 */
NK_API nk_console* nk_console_sidebar_get_selected_item(nk_console* sidebar);

/**
 * Get the index of the selected item.
 *
 * @param sidebar The Sidebar widget.
 *
 * @return The index of the selected item, or -1 when there are no items.
 */
NK_API int nk_console_sidebar_selected_index(nk_console* sidebar);

/**
 * Select the item at the given index.
 *
 * @param sidebar The Sidebar widget.
 * @param index The index of the item to select.
 */
NK_API void nk_console_sidebar_set_selected_index(nk_console* sidebar, int index);

/**
 * Set the width of the list of items, as a ratio of the Sidebar's width.
 *
 * @param sidebar The Sidebar widget.
 * @param ratio The ratio, clamped between 0.05 and 0.95. Defaults to NK_CONSOLE_SIDEBAR_RATIO.
 */
NK_API void nk_console_sidebar_set_ratio(nk_console* sidebar, float ratio);

/**
 * Get the width of the list of items, as a ratio of the Sidebar's width.
 *
 * @param sidebar The Sidebar widget.
 *
 * @return The ratio.
 */
NK_API float nk_console_sidebar_get_ratio(nk_console* sidebar);

/**
 * Get whether or not focus is on the selected item's widgets, rather than on the list of items.
 *
 * @param sidebar The Sidebar widget.
 *
 * @return True if the selected item's widgets are focused, false otherwise.
 */
NK_API nk_bool nk_console_sidebar_detail_focused(nk_console* sidebar);

/**
 * Move focus to the selected item's widgets, or back to the list of items. Either way, the Sidebar becomes the active widget.
 *
 * @param sidebar The Sidebar widget.
 * @param focused True to focus the selected item's widgets, false to focus the list of items.
 */
NK_API void nk_console_sidebar_set_detail_focused(nk_console* sidebar, nk_bool focused);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_SIDEBAR_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_SIDEBAR_IMPLEMENTATION_ONCE
#define NK_CONSOLE_SIDEBAR_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Get the item at the given index, or NULL if there isn't one.
 */
static nk_console* nk_console_sidebar_get_item(nk_console* sidebar, int index) {
    if (index < 0 || index >= (int)cvector_size(sidebar->children)) {
        return NULL;
    }
    nk_console* item = sidebar->children[index];
    return (item != NULL && item->type == NK_CONSOLE_SIDEBAR_ITEM) ? item : NULL;
}

/**
 * Find the next selectable item from the given index in the given direction, without wrapping around the ends.
 */
static nk_console* nk_console_sidebar_find_item(nk_console* sidebar, int index, int direction) {
    for (int i = index + direction; i >= 0 && i < (int)cvector_size(sidebar->children); i += direction) {
        nk_console* item = nk_console_sidebar_get_item(sidebar, i);
        if (item != NULL && nk_console_selectable(item)) {
            return item;
        }
    }
    return NULL;
}

/**
 * Select the given item.
 */
static void nk_console_sidebar_switch(nk_console* sidebar, nk_console* item) {
    nk_console_sidebar_data* data = (nk_console_sidebar_data*)sidebar->data;
    if (item == NULL || item == data->selected) {
        return;
    }

    data->selected = item;
    data->detail_scroll_y = 0;
    data->scroll_to_active = nk_true;
    nk_console_trigger_event(sidebar, NK_CONSOLE_EVENT_CHANGED);
}

/**
 * Get the widget that has focus within the given item, picking the first selectable one when there isn't one.
 *
 * @return The widget, or NULL when the item has no selectable widgets.
 */
static nk_console* nk_console_sidebar_detail_widget(nk_console* item) {
    nk_console* active = item->activeWidget;
    if (active != NULL && active->parent == item && nk_console_selectable(active)) {
        return active;
    }
    for (size_t i = 0; i < cvector_size(item->children); i++) {
        if (item->children[i] != NULL && nk_console_selectable(item->children[i])) {
            nk_console_set_active_widget(item->children[i]);
            return item->children[i];
        }
    }
    return NULL;
}

/**
 * Get the Sidebar's focused widget: the one within the selected item, or the item itself while the list is focused.
 */
static nk_console* nk_console_sidebar_focused(nk_console* sidebar) {
    nk_console_sidebar_data* data = (nk_console_sidebar_data*)sidebar->data;
    if (data == NULL || data->selected == NULL) {
        return NULL;
    }
    return data->detail_focused ? data->selected->activeWidget : data->selected;
}

/**
 * When the given widget is within a Sidebar item, select the item and focus the widget within it, so that navigating back
 * to the Sidebar returns to where the user was.
 */
static void nk_console_sidebar_reveal(nk_console* widget) {
    for (nk_console* w = widget; w != NULL && w->parent != NULL; w = w->parent) {
        nk_console* item = w->parent;
        nk_console* sidebar = item->parent;
        if (item->type != NK_CONSOLE_SIDEBAR_ITEM || sidebar == NULL || sidebar->type != NK_CONSOLE_SIDEBAR || sidebar->data == NULL) {
            continue;
        }
        nk_console_set_active_widget(w);
        nk_console_sidebar_switch(sidebar, item);
        nk_console_sidebar_data* data = (nk_console_sidebar_data*)sidebar->data;
        data->detail_focused = nk_true;
        data->scroll_to_active = nk_true;
    }
}

/**
 * Move focus to the selected item's widgets, or to the list of items, making the Sidebar the active widget.
 */
static void nk_console_sidebar_focus(nk_console* sidebar, nk_bool detail_focused) {
    ((nk_console_sidebar_data*)sidebar->data)->detail_focused = detail_focused;
    nk_console_set_active_widget(sidebar);
}

/**
 * Get the height of the Sidebar: its own height when set, otherwise the rest of the window's height, and at least the
 * height of its list of items.
 */
static float nk_console_sidebar_height(nk_console* sidebar) {
    if (sidebar->height > 0) {
        return (float)sidebar->height;
    }

    nk_console_sidebar_data* data = (nk_console_sidebar_data*)sidebar->data;
    struct nk_panel* layout = sidebar->ctx->current->layout;
    // The row's spacing is also part of the content, so leave room for it to keep the window from scrolling.
    float remaining = layout->bounds.y + layout->bounds.h - (layout->at_y + layout->row.height) - sidebar->ctx->style.window.spacing.y;
    return NK_MAX(remaining, data->list_height);
}

/**
 * Scroll the current pane so that the given bounds are shown.
 */
static void nk_console_sidebar_scroll_to(struct nk_context* ctx, struct nk_rect bounds, nk_uint* scroll_y) {
    struct nk_rect clip = ctx->current->layout->clip;
    if (bounds.y + bounds.h > clip.y + clip.h + (float)*scroll_y) {
        *scroll_y = (nk_uint)NK_MAX(0.0f, bounds.y + bounds.h - clip.y - clip.h);
    }
    else if (bounds.y < clip.y + (float)*scroll_y) {
        *scroll_y = (nk_uint)NK_MAX(0.0f, bounds.y - clip.y);
    }
}

/**
 * Get whether the current pane's content is taller than the pane, so that it needs to scroll.
 */
static nk_bool nk_console_sidebar_pane_overflows(struct nk_context* ctx) {
    struct nk_panel* layout = ctx->current->layout;
    return (layout->at_y + layout->row.height - layout->bounds.y > layout->bounds.h) ? nk_true : nk_false;
}

/**
 * Get whether the mouse moved over the given bounds within the current pane, which is scrolled by the given offset.
 */
static nk_bool nk_console_sidebar_mouse_hovering(nk_console* top, struct nk_rect bounds, nk_uint scroll_y) {
    struct nk_context* ctx = top->ctx;
    struct nk_input* input = &ctx->input;
    bounds.y -= (float)scroll_y;
    return nk_input_is_mouse_moved(input) && !nk_console_window_is_covered(top) && nk_input_is_mouse_hovering_rect(input, ctx->current->layout->clip) && nk_input_is_mouse_hovering_rect(input, bounds);
}

/**
 * Render the list of items.
 */
static void nk_console_sidebar_render_list(nk_console* sidebar, nk_bool list_focused) {
    nk_console_sidebar_data* data = (nk_console_sidebar_data*)sidebar->data;
    struct nk_context* ctx = sidebar->ctx;
    nk_console* top = nk_console_get_top(sidebar);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;

    nk_flags flags = data->list_overflow ? 0 : (nk_flags)NK_WINDOW_NO_SCROLLBAR;
    if (!nk_group_scrolled_offset_begin(ctx, &data->list_scroll_x, &data->list_scroll_y, "sidebar", flags)) {
        return;
    }

    for (int i = 0; i < (int)cvector_size(sidebar->children); i++) {
        nk_console* item = nk_console_sidebar_get_item(sidebar, i);
        if (item == NULL || !nk_console_is_visible(item)) {
            continue;
        }

        // Items are rendered directly rather than through nk_console_render(), so push any of their styles here.
        struct nk_style saved_style;
        nk_bool style_pushed = nk_console_style_begin(item, &saved_style);
        nk_layout_row_dynamic(ctx, nk_console_layout_height(item), 1);
        struct nk_rect bounds = nk_layout_widget_bounds(ctx);

        // Highlight the selected item when the list is focused.
        struct nk_style_item normal_active = ctx->style.selectable.normal_active;
        struct nk_color text_normal_active = ctx->style.selectable.text_normal_active;
        if (list_focused) {
            ctx->style.selectable.normal_active = ctx->style.selectable.hover_active;
            ctx->style.selectable.text_normal_active = ctx->style.selectable.text_hover_active;
        }

        nk_bool disabled = sidebar->disabled || item->disabled;
        if (disabled) {
            nk_widget_disable_begin(ctx);
        }
        nk_bool selected = (item == data->selected) ? nk_true : nk_false;
        const char* label = item->label != NULL ? item->label : "";
        nk_bool clicked = item->label_length > 0 ? nk_selectable_text(ctx, label, item->label_length, NK_TEXT_LEFT, &selected) : nk_selectable_label(ctx, label, NK_TEXT_LEFT, &selected);
        if (disabled) {
            nk_widget_disable_end(ctx);
        }

        ctx->style.selectable.normal_active = normal_active;
        ctx->style.selectable.text_normal_active = text_normal_active;
        nk_console_style_end(item, &saved_style, style_pushed);

        // Clicking or hovering over an item focuses the list.
        if (!disabled && clicked) {
            nk_console_sidebar_switch(sidebar, item);
            nk_console_sidebar_focus(sidebar, nk_false);
        }
        else if (!disabled && !top_data->input_processed && nk_console_sidebar_mouse_hovering(top, bounds, data->list_scroll_y)) {
            nk_console_sidebar_focus(sidebar, nk_false);
            top_data->input_processed = nk_true;
        }

        // Keep the selected item in view.
        if (data->scroll_to_active && item == data->selected) {
            nk_console_sidebar_scroll_to(ctx, bounds, &data->list_scroll_y);
        }
    }

    // Measure the list, so that the Sidebar is at least tall enough to show it.
    struct nk_panel* layout = ctx->current->layout;
    data->list_height = layout->at_y + layout->row.height - layout->bounds.y + ctx->style.window.group_padding.y * 2.0f + ctx->style.window.spacing.y;
    data->list_overflow = nk_console_sidebar_pane_overflows(ctx);
    if (!data->list_overflow) {
        data->list_scroll_y = 0;
    }

    nk_group_scrolled_end(ctx);
}

/**
 * Render the selected item's widgets.
 */
static void nk_console_sidebar_render_detail(nk_console* sidebar) {
    nk_console_sidebar_data* data = (nk_console_sidebar_data*)sidebar->data;
    struct nk_context* ctx = sidebar->ctx;
    nk_console* top = nk_console_get_top(sidebar);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    nk_console* item = data->selected;

    nk_flags flags = data->detail_overflow ? 0 : (nk_flags)NK_WINDOW_NO_SCROLLBAR;
    if (!nk_group_scrolled_offset_begin(ctx, &data->detail_scroll_x, &data->detail_scroll_y, "sidebar_detail", flags)) {
        return;
    }

    for (size_t i = 0; i < cvector_size(item->children); ++i) {
        nk_console* child = item->children[i];
        if (child->render == NULL || !nk_console_is_visible(child)) {
            continue;
        }

        // Children are rendered directly rather than through nk_console_render(), so push any of their styles here.
        struct nk_style saved_style;
        nk_bool style_pushed = nk_console_style_begin(child, &saved_style);

        // If the Sidebar is disabled, then temporarily disable the child when rendering.
        struct nk_rect bounds;
        if (sidebar->disabled) {
            nk_bool child_disabled = child->disabled;
            child->disabled = nk_true;
            bounds = child->render(child);
            child->disabled = child_disabled;
        }
        else {
            bounds = child->render(child);
        }

        nk_console_style_end(child, &saved_style, style_pushed);

        // Hovering over a widget focuses it.
        if (!sidebar->disabled && !top_data->input_processed && nk_console_selectable(child) && nk_console_sidebar_mouse_hovering(top, bounds, data->detail_scroll_y)) {
            nk_console_set_active_widget(child);
            nk_console_sidebar_focus(sidebar, nk_true);
            top_data->input_processed = nk_true;
        }

        // Keep the focused widget in view.
        if (data->scroll_to_active && data->detail_focused && child == item->activeWidget) {
            nk_console_sidebar_scroll_to(ctx, bounds, &data->detail_scroll_y);
        }
    }

    data->detail_overflow = nk_console_sidebar_pane_overflows(ctx);
    if (!data->detail_overflow) {
        data->detail_scroll_y = 0;
    }

    nk_group_scrolled_end(ctx);
}

static struct nk_rect nk_console_sidebar_render(nk_console* sidebar) {
    NK_ASSERT(sidebar != NULL);
    NK_ASSERT(sidebar->data != NULL);
    nk_console_sidebar_data* data = (nk_console_sidebar_data*)sidebar->data;
    struct nk_context* ctx = sidebar->ctx;
    nk_console* top = nk_console_get_top(sidebar);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;

    // Make sure a visible item is selected.
    if (data->selected == NULL || !nk_console_is_visible(data->selected)) {
        nk_console* first = NULL;
        for (int i = 0; i < (int)cvector_size(sidebar->children) && first == NULL; i++) {
            nk_console* item = nk_console_sidebar_get_item(sidebar, i);
            if (item != NULL && nk_console_is_visible(item)) {
                first = item;
            }
        }
        if (first == NULL) {
            return nk_rect(0, 0, 0, 0);
        }
        nk_console_sidebar_switch(sidebar, first);
    }
    nk_console* item = data->selected;

    // Focus can only be on the item's widgets while the Sidebar is focused, and the item has a widget to focus.
    nk_bool active = (nk_console_is_active_widget(sidebar) && !sidebar->disabled) ? nk_true : nk_false;
    if (!active || (data->detail_focused && nk_console_sidebar_detail_widget(item) == NULL)) {
        data->detail_focused = nk_false;
    }

    if (active && !data->detail_focused) {
        nk_bool up = nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_UP);
        nk_bool down = nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_DOWN);
        int index = nk_console_get_widget_index(item);
        if (!top_data->input_processed && (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RIGHT) || nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_A))) {
            // Right/A move focus to the item's widgets.
            if (nk_console_sidebar_detail_widget(item) != NULL) {
                data->detail_focused = nk_true;
                data->scroll_to_active = nk_true;
            }
            top_data->input_processed = nk_true;
        }
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_B) || (up && nk_console_sidebar_find_item(sidebar, index, -1) == NULL) || (down && nk_console_sidebar_find_item(sidebar, index, 1) == NULL)) {
            // Back leaves the Sidebar's parent, and Up/Down move off the Sidebar from the first and last items.
            nk_console_check_up_down(sidebar);
        }
        else {
            // Otherwise, move between the items as though they were siblings, including holding Up/Down and paging with LB/RB.
            sidebar->activeWidget = item;
            nk_console_check_up_down(item);
            nk_console* target = sidebar->activeWidget;
            if (target != NULL && target->type == NK_CONSOLE_SIDEBAR_ITEM) {
                nk_console_sidebar_switch(sidebar, target);
            }
            sidebar->activeWidget = data->selected;
            if (top_data->scroll_to_widget == target) {
                top_data->scroll_to_widget = NULL;
            }
        }
    }
    else if (active && !top_data->input_processed && nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_B)) {
        // Back returns focus to the list, before the item's widgets have a chance to navigate back themselves.
        data->detail_focused = nk_false;
        data->scroll_to_active = nk_true;
        top_data->input_processed = nk_true;
    }

    // Lay out the list and the item's widgets side by side.
    float ratio[2];
    ratio[0] = data->ratio;
    ratio[1] = 1.0f - data->ratio;
    nk_layout_row(ctx, NK_DYNAMIC, nk_console_sidebar_height(sidebar), 2, ratio);
    struct nk_rect widget_bounds = nk_layout_widget_bounds(ctx);

    nk_console_sidebar_render_list(sidebar, (active && !data->detail_focused) ? nk_true : nk_false);
    nk_console_sidebar_render_detail(sidebar);
    data->scroll_to_active = nk_false;

    // Navigating within the item's widgets scrolls its pane, rather than the window.
    nk_console* scroll_to = top_data->scroll_to_widget;
    if (scroll_to != NULL && scroll_to->parent == data->selected) {
        top_data->scroll_to_widget = NULL;
        data->scroll_to_active = nk_true;
    }

    // Left returns focus to the list, when the focused widget didn't use it.
    if (active && data->detail_focused && !top_data->input_processed && nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LEFT)) {
        data->detail_focused = nk_false;
        data->scroll_to_active = nk_true;
        top_data->input_processed = nk_true;
    }

    return widget_bounds;
}

/**
 * When the selected item is freed, select the first remaining one.
 */
static void nk_console_sidebar_item_event_destroyed(nk_console* item, void* user_data) {
    NK_UNUSED(user_data);

    // When the Sidebar itself is being freed, its data is already gone. The item is already detached from the Sidebar.
    nk_console* sidebar = item->parent;
    if (sidebar == NULL || sidebar->type != NK_CONSOLE_SIDEBAR || sidebar->data == NULL) {
        return;
    }
    nk_console_sidebar_data* data = (nk_console_sidebar_data*)sidebar->data;
    if (data->selected == item) {
        data->selected = NULL;
        data->detail_focused = nk_false;
        data->detail_scroll_y = 0;
        for (int i = 0; i < (int)cvector_size(sidebar->children) && data->selected == NULL; i++) {
            data->selected = nk_console_sidebar_get_item(sidebar, i);
        }
    }
    if (sidebar->activeWidget == item) {
        sidebar->activeWidget = data->selected;
    }
}

NK_API nk_console* nk_console_sidebar_get_selected_item(nk_console* sidebar) {
    NK_ASSERT(sidebar != NULL);
    NK_ASSERT(sidebar->data != NULL);
    NK_ASSERT(sidebar->type == NK_CONSOLE_SIDEBAR);
    return ((nk_console_sidebar_data*)sidebar->data)->selected;
}

NK_API nk_bool nk_console_sidebar_selected(nk_console* item) {
    NK_ASSERT(item != NULL);
    NK_ASSERT(item->type == NK_CONSOLE_SIDEBAR_ITEM);
    NK_ASSERT(item->parent != NULL);
    return nk_console_sidebar_get_selected_item(item->parent) == item;
}

NK_API void nk_console_sidebar_set_selected(nk_console* item) {
    NK_ASSERT(item != NULL);
    NK_ASSERT(item->type == NK_CONSOLE_SIDEBAR_ITEM);
    NK_ASSERT(item->parent != NULL);
    nk_console_sidebar_switch(item->parent, item);
}

NK_API int nk_console_sidebar_selected_index(nk_console* sidebar) {
    nk_console* selected = nk_console_sidebar_get_selected_item(sidebar);
    return selected != NULL ? nk_console_get_widget_index(selected) : -1;
}

NK_API void nk_console_sidebar_set_selected_index(nk_console* sidebar, int index) {
    NK_ASSERT(sidebar != NULL);
    NK_ASSERT(sidebar->data != NULL);
    NK_ASSERT(sidebar->type == NK_CONSOLE_SIDEBAR);
    nk_console_sidebar_switch(sidebar, nk_console_sidebar_get_item(sidebar, index));
}

NK_API void nk_console_sidebar_set_ratio(nk_console* sidebar, float ratio) {
    NK_ASSERT(sidebar != NULL);
    NK_ASSERT(sidebar->data != NULL);
    NK_ASSERT(sidebar->type == NK_CONSOLE_SIDEBAR);
    ((nk_console_sidebar_data*)sidebar->data)->ratio = NK_CLAMP(0.05f, ratio, 0.95f);
}

NK_API float nk_console_sidebar_get_ratio(nk_console* sidebar) {
    NK_ASSERT(sidebar != NULL);
    NK_ASSERT(sidebar->data != NULL);
    NK_ASSERT(sidebar->type == NK_CONSOLE_SIDEBAR);
    return ((nk_console_sidebar_data*)sidebar->data)->ratio;
}

NK_API nk_bool nk_console_sidebar_detail_focused(nk_console* sidebar) {
    NK_ASSERT(sidebar != NULL);
    NK_ASSERT(sidebar->data != NULL);
    NK_ASSERT(sidebar->type == NK_CONSOLE_SIDEBAR);
    return ((nk_console_sidebar_data*)sidebar->data)->detail_focused;
}

NK_API void nk_console_sidebar_set_detail_focused(nk_console* sidebar, nk_bool focused) {
    NK_ASSERT(sidebar != NULL);
    NK_ASSERT(sidebar->data != NULL);
    NK_ASSERT(sidebar->type == NK_CONSOLE_SIDEBAR);
    ((nk_console_sidebar_data*)sidebar->data)->scroll_to_active = nk_true;
    nk_console_sidebar_focus(sidebar, focused);
}

NK_API nk_console* nk_console_sidebar_item(nk_console* sidebar, const char* label) {
    NK_ASSERT(sidebar != NULL);
    NK_ASSERT(sidebar->type == NK_CONSOLE_SIDEBAR);

    nk_console* item = nk_console_label(sidebar, label);
    if (item == NULL) {
        return NULL;
    }
    item->type = NK_CONSOLE_SIDEBAR_ITEM;
    item->selectable = nk_true;
    item->render = NULL;
    item->container = sidebar;
    nk_console_add_event(item, NK_CONSOLE_EVENT_DESTROYED, &nk_console_sidebar_item_event_destroyed);

    // The first item starts out selected.
    nk_console_sidebar_data* data = (nk_console_sidebar_data*)sidebar->data;
    if (data->selected == NULL) {
        data->selected = item;
        sidebar->activeWidget = item;
    }

    return item;
}

NK_API nk_console* nk_console_sidebar(nk_console* parent) {
    NK_ASSERT(parent != NULL);

    nk_console_sidebar_data* data = (nk_console_sidebar_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_sidebar_data));
    if (data == NULL) {
        return NULL;
    }
    nk_zero(data, sizeof(nk_console_sidebar_data));
    data->ratio = NK_CONSOLE_SIDEBAR_RATIO;

    nk_console* sidebar = nk_console_label(parent, NULL);
    if (sidebar == NULL) {
        NK_CONSOLE_FREE(nk_handle_id(0), data);
        return NULL;
    }
    sidebar->type = NK_CONSOLE_SIDEBAR;
    sidebar->data = (void*)data;
    sidebar->selectable = nk_true;
    sidebar->render = nk_console_sidebar_render;

    return sidebar;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_SIDEBAR_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
