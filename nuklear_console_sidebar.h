#ifndef NK_CONSOLE_SIDEBAR_H__
#define NK_CONSOLE_SIDEBAR_H__

/**
 * One of the Sidebar's two panes, each of which scrolls on its own.
 *
 * @internal
 */
typedef struct nk_console_sidebar_pane {
    struct nk_scroll scroll; /** The scroll offset of the pane. */
    nk_bool overflow; /** Whether the content was taller than the pane last frame. */
} nk_console_sidebar_pane;

typedef struct nk_console_sidebar_data {
    float ratio; /** The width of the list of items, as a ratio of the Sidebar's width. */
    nk_bool detail_focused; /** Whether focus is on the selected item's widgets, rather than on the list of items. */
    nk_bool scroll_to_active; /** Internal: when set, the panes scroll to show the selected item and its active widget. */
    float list_height; /** Internal: the height the list of items needed last frame. */
    nk_console_sidebar_pane list; /** Internal: the list of items. */
    nk_console_sidebar_pane detail; /** Internal: the selected item's widgets. */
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
 * Select the given item. To also focus one of the item's widgets, use nk_console_set_active_widget() on the widget.
 *
 * @param item The item to select.
 */
NK_API void nk_console_sidebar_set_selected(nk_console* item);

/**
 * Get the selected item.
 *
 * @param sidebar The Sidebar widget.
 *
 * @return The selected item, or NULL when there are none to select.
 */
NK_API nk_console* nk_console_sidebar_get_selected_item(nk_console* sidebar);

/**
 * Set the width of the list of items, as a ratio of the Sidebar's width.
 *
 * @param sidebar The Sidebar widget.
 * @param ratio The ratio, clamped between 0.05 and 0.95. Defaults to 0.3.
 */
NK_API void nk_console_sidebar_set_ratio(nk_console* sidebar, float ratio);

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

static nk_bool nk_console_tabs_render_header(nk_console* tab, nk_bool selected, nk_bool focused, nk_flags alignment);

/**
 * Whether there's another selectable item in the given direction.
 */
static nk_bool nk_console_sidebar_has_next(nk_console* sidebar, int direction) {
    for (int i = nk_console_get_widget_index(sidebar->activeWidget) + direction; i >= 0 && i < (int)cvector_size(sidebar->children); i += direction) {
        if (nk_console_selectable(sidebar->children[i])) {
            return nk_true;
        }
    }
    return nk_false;
}

/**
 * Show a newly selected item from its top, with focus on the list. Called by nk_console_set_active_widget().
 */
static void nk_console_sidebar_changed(nk_console* sidebar) {
    nk_console_sidebar_data* data = (nk_console_sidebar_data*)sidebar->data;
    data->detail_focused = nk_false;
    data->detail.scroll.y = 0;
    data->scroll_to_active = nk_true;
    nk_console_trigger_event(sidebar, NK_CONSOLE_EVENT_CHANGED);
}

/**
 * Get the Sidebar's focused widget: the one within the selected item, or the item itself while the list is focused.
 */
static nk_console* nk_console_sidebar_focused(nk_console* sidebar) {
    nk_console* item = sidebar->activeWidget;
    return (item != NULL && ((nk_console_sidebar_data*)sidebar->data)->detail_focused) ? item->activeWidget : item;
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
 * Begin a pane.
 *
 * @return True if the pane is visible, and needs nk_console_sidebar_pane_end().
 */
static nk_bool nk_console_sidebar_pane_begin(struct nk_context* ctx, nk_console_sidebar_pane* pane, const char* name) {
    return nk_group_scrolled_begin(ctx, &pane->scroll, name, pane->overflow ? 0 : (nk_flags)NK_WINDOW_NO_SCROLLBAR) ? nk_true : nk_false;
}

/**
 * End a pane, showing its scrollbar next frame if it needs one.
 *
 * @return The height of the pane's content.
 */
static float nk_console_sidebar_pane_end(struct nk_context* ctx, nk_console_sidebar_pane* pane) {
    struct nk_panel* layout = ctx->current->layout;
    float height = layout->at_y + layout->row.height - layout->bounds.y;
    pane->overflow = (height > layout->bounds.h) ? nk_true : nk_false;
    if (!pane->overflow) {
        pane->scroll.y = 0;
    }
    nk_group_scrolled_end(ctx);
    return height;
}

/**
 * Get whether the mouse moved over the given bounds within the current pane.
 */
static nk_bool nk_console_sidebar_mouse_hovering(nk_console* top, struct nk_rect bounds, nk_console_sidebar_pane* pane) {
    struct nk_input* input = &top->ctx->input;
    bounds.y -= (float)pane->scroll.y;
    return !((nk_console_top_data*)top->data)->input_processed && nk_input_is_mouse_moved(input) && !nk_console_window_is_covered(top) && nk_input_is_mouse_hovering_rect(input, top->ctx->current->layout->clip) && nk_input_is_mouse_hovering_rect(input, bounds);
}

/**
 * Render the list of items.
 */
static void nk_console_sidebar_render_list(nk_console* sidebar, nk_bool list_focused) {
    nk_console_sidebar_data* data = (nk_console_sidebar_data*)sidebar->data;
    struct nk_context* ctx = sidebar->ctx;
    nk_console* top = nk_console_get_top(sidebar);
    if (!nk_console_sidebar_pane_begin(ctx, &data->list, "sidebar")) {
        return;
    }

    for (size_t i = 0; i < cvector_size(sidebar->children); i++) {
        nk_console* item = sidebar->children[i];
        if (!nk_console_is_visible(item)) {
            continue;
        }

        // Items are rendered directly rather than through nk_console_render(), so push any of their styles here.
        struct nk_style saved_style;
        nk_bool style_pushed = nk_console_style_begin(item, &saved_style);
        nk_layout_row_dynamic(ctx, nk_console_layout_height(item), 1);
        struct nk_rect bounds = nk_layout_widget_bounds(ctx);
        nk_bool clicked = nk_console_tabs_render_header(item, item == sidebar->activeWidget, list_focused, NK_TEXT_LEFT);
        nk_console_style_end(item, &saved_style, style_pushed);

        // Clicking or hovering over an item focuses the list.
        if (clicked) {
            nk_console_set_active_widget(item);
            nk_console_sidebar_focus(sidebar, nk_false);
        }
        else if (nk_console_selectable(item) && !sidebar->disabled && nk_console_sidebar_mouse_hovering(top, bounds, &data->list)) {
            nk_console_sidebar_focus(sidebar, nk_false);
            ((nk_console_top_data*)top->data)->input_processed = nk_true;
        }

        // Keep the selected item in view.
        if (data->scroll_to_active && item == sidebar->activeWidget) {
            nk_console_sidebar_scroll_to(ctx, bounds, &data->list.scroll.y);
        }
    }

    data->list_height = nk_console_sidebar_pane_end(ctx, &data->list) + ctx->style.window.group_padding.y * 2.0f + ctx->style.window.spacing.y;
}

/**
 * Render the selected item's widgets.
 */
static void nk_console_sidebar_render_detail(nk_console* sidebar) {
    nk_console_sidebar_data* data = (nk_console_sidebar_data*)sidebar->data;
    struct nk_context* ctx = sidebar->ctx;
    nk_console* top = nk_console_get_top(sidebar);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    nk_console* item = sidebar->activeWidget;
    if (item == NULL) {
        return;
    }

    if (!nk_console_sidebar_pane_begin(ctx, &data->detail, "sidebar_detail")) {
        // The pane isn't rendered while it's scrolled out of the window, so scroll back to it to navigate its widgets.
        if (data->detail_focused && !top_data->input_processed && (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_UP) || nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_DOWN) || nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_B))) {
            top_data->scroll_to_widget = sidebar;
            top_data->input_processed = nk_true;
        }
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
        nk_bool child_disabled = child->disabled;
        if (sidebar->disabled) {
            child->disabled = nk_true;
        }
        struct nk_rect bounds = child->render(child);
        if (sidebar->disabled) {
            child->disabled = child_disabled;
        }
        nk_console_style_end(child, &saved_style, style_pushed);

        // Hovering over a widget focuses it.
        if (!sidebar->disabled && nk_console_selectable(child) && nk_console_sidebar_mouse_hovering(top, bounds, &data->detail)) {
            nk_console_set_active_widget(child);
            top_data->input_processed = nk_true;
        }

        // Keep the focused widget in view.
        if (data->scroll_to_active && data->detail_focused && child == item->activeWidget) {
            nk_console_sidebar_scroll_to(ctx, bounds, &data->detail.scroll.y);
        }
    }

    nk_console_sidebar_pane_end(ctx, &data->detail);
}

static struct nk_rect nk_console_sidebar_render(nk_console* sidebar) {
    NK_ASSERT(sidebar != NULL);
    NK_ASSERT(sidebar->data != NULL);
    nk_console_sidebar_data* data = (nk_console_sidebar_data*)sidebar->data;
    struct nk_context* ctx = sidebar->ctx;
    nk_console* top = nk_console_get_top(sidebar);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;

    // Make sure a selectable item is selected.
    nk_console_ensure_active_widget(sidebar);
    nk_console* item = sidebar->activeWidget;

    // Focus can only be on the item's widgets while the Sidebar is focused, and the item has a widget to focus.
    nk_bool active = item != NULL && nk_console_is_active_widget(sidebar) && !sidebar->disabled;
    if (active && data->detail_focused) {
        nk_console_ensure_active_widget(item);
    }
    if (!active || item->activeWidget == NULL) {
        data->detail_focused = nk_false;
    }

    if (active && !data->detail_focused) {
        if (!top_data->input_processed && (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RIGHT) || nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_A))) {
            // Right/A move focus to the item's widgets.
            nk_console_ensure_active_widget(item);
            data->detail_focused = item->activeWidget != NULL;
            data->scroll_to_active = nk_true;
            top_data->input_processed = nk_true;
        }
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_B) || (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_UP) && !nk_console_sidebar_has_next(sidebar, -1)) || (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_DOWN) && !nk_console_sidebar_has_next(sidebar, 1))) {
            // Back leaves the Sidebar's parent, and Up/Down move off the Sidebar from the first and last items.
            nk_console_check_up_down(sidebar);
        }
        else {
            // Otherwise, move between the items as though they were siblings, including holding Up/Down and paging with LB/RB.
            nk_console_check_up_down(item);
        }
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

    // Navigating within the Sidebar scrolls its panes, rather than the window.
    nk_console* scroll_to = top_data->scroll_to_widget;
    if (scroll_to != NULL && nk_console_is_within(scroll_to, sidebar)) {
        top_data->scroll_to_widget = NULL;
        data->scroll_to_active = nk_true;
    }

    // Left returns focus to the list, when the focused widget didn't use it.
    if (active && data->detail_focused && !top_data->input_processed && nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LEFT)) {
        data->detail_focused = nk_false;
        top_data->input_processed = nk_true;
    }

    return widget_bounds;
}

NK_API nk_console* nk_console_sidebar_get_selected_item(nk_console* sidebar) {
    NK_ASSERT(sidebar != NULL);
    NK_ASSERT(sidebar->type == NK_CONSOLE_SIDEBAR);
    return sidebar->activeWidget;
}

NK_API void nk_console_sidebar_set_selected(nk_console* item) {
    NK_ASSERT(item != NULL);
    NK_ASSERT(item->type == NK_CONSOLE_SIDEBAR_ITEM);
    nk_console_set_active_widget(item);
}

NK_API void nk_console_sidebar_set_ratio(nk_console* sidebar, float ratio) {
    NK_ASSERT(sidebar != NULL);
    NK_ASSERT(sidebar->data != NULL);
    NK_ASSERT(sidebar->type == NK_CONSOLE_SIDEBAR);
    ((nk_console_sidebar_data*)sidebar->data)->ratio = NK_CLAMP(0.05f, ratio, 0.95f);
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

    // The first item starts out selected.
    if (sidebar->activeWidget == NULL) {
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
    data->ratio = 0.3f;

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
