#ifndef NK_CONSOLE_CONTEXT_MENU_H__
#define NK_CONSOLE_CONTEXT_MENU_H__

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Get the context menu attached to @p widget, creating it on the first call.
 *
 * The context menu is a list of actions that opens when the user presses NK_CONSOLE_CONTEXT_MENU_BUTTON on the
 * gamepad or NK_CONSOLE_KEY_CONTEXT_MENU on the keyboard while @p widget is focused, or right-clicks it. Add actions to it
 * with the existing widget functions, like nk_console_button_onclick(). Choosing an action closes the menu
 * and triggers its callback, while Back closes it and returns focus to @p widget. The menu is freed along with @p widget.
 *
 * @code
 * nk_console* menu = nk_console_context_menu(widget);
 * nk_console_button_onclick(menu, "Rename", &on_rename);
 * nk_console_button_onclick(menu, "Delete", &on_delete);
 * @endcode
 *
 * To update the actions right before the menu opens, or to only create them once they're needed, handle
 * NK_CONSOLE_EVENT_CONTEXT_MENU on @p widget. It's triggered for widgets without a context menu too.
 *
 * @param widget The widget to attach the context menu to. Must not be the top-level console.
 *
 * @return The context menu to add actions to.
 *
 * @see nk_console_context_menu_get_target()
 */
NK_API nk_console* nk_console_context_menu(nk_console* widget);

/**
 * Get the widget that the given context menu, or an action within it, belongs to.
 *
 * @param widget The context menu, or a widget within it, like the action passed to an NK_CONSOLE_EVENT_CLICKED callback.
 *
 * @return The widget the context menu was opened from, or NULL if @p widget isn't within a context menu.
 */
NK_API nk_console* nk_console_context_menu_get_target(nk_console* widget);

/**
 * Open the context menu attached to @p widget, focusing its first action. Leave it with nk_console_navigate_back().
 *
 * This doesn't trigger NK_CONSOLE_EVENT_CONTEXT_MENU, so it's safe to call while handling that event.
 *
 * @param widget The widget whose context menu to open.
 *
 * @return nk_true if the menu was opened, nk_false when @p widget has no context menu, or no actions to choose from.
 */
NK_API nk_bool nk_console_context_menu_open(nk_console* widget);

/**
 * Open @p widget's context menu when the context menu button or key is pressed.
 *
 * Internal helper called on the focused widget by nk_console_check_up_down(), and by widgets that handle their own input.
 *
 * @param widget The focused widget. For a row, its focused child comes first.
 *
 * @return nk_true if the context menu was opened, or NK_CONSOLE_EVENT_CONTEXT_MENU was handled, nk_false otherwise.
 */
NK_API nk_bool nk_console_context_menu_check(nk_console* widget);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_CONTEXT_MENU_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_CONTEXT_MENU_IMPLEMENTATION_ONCE
#define NK_CONSOLE_CONTEXT_MENU_IMPLEMENTATION_ONCE

#ifndef NK_CONSOLE_CONTEXT_MENU_BUTTON
/**
 * The gamepad button, from `enum nk_gamepad_button`, that opens the focused widget's context menu.
 *
 * @see nk_console_context_menu()
 */
#define NK_CONSOLE_CONTEXT_MENU_BUTTON NK_GAMEPAD_BUTTON_Y
#endif

#ifndef NK_CONSOLE_KEY_CONTEXT_MENU
/**
 * The Nuklear `enum nk_keys` that opens the focused widget's context menu.
 *
 * @see nk_console_context_menu()
 */
#define NK_CONSOLE_KEY_CONTEXT_MENU NK_KEY_F10
#endif

#if defined(__cplusplus)
extern "C" {
#endif

NK_API nk_console* nk_console_context_menu(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(widget->parent != NULL);
    if (widget->context_menu != NULL) {
        return widget->context_menu;
    }

    // The menu belongs to the widget, but isn't one of its children, so it is never rendered in place.
    nk_handle handle = {0};
    nk_console* menu = (nk_console*)nk_console_malloc(handle, NULL, sizeof(nk_console));
    if (menu == NULL) return NULL;
    nk_zero(menu, sizeof(nk_console));
    menu->type = NK_CONSOLE_CONTEXT_MENU;
    menu->ctx = widget->ctx;
    menu->parent = widget;
    menu->visible = nk_true;
    menu->style_inherits = nk_true;
    widget->context_menu = menu;
    return menu;
}

NK_API nk_console* nk_console_context_menu_get_target(nk_console* widget) {
    for (; widget != NULL; widget = widget->parent) {
        if (widget->type == NK_CONSOLE_CONTEXT_MENU) {
            return widget->parent;
        }
    }
    return NULL;
}

NK_API nk_bool nk_console_context_menu_open(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    nk_console* menu = widget->context_menu;
    nk_console* first = menu != NULL ? nk_console_find_first_selectable(menu) : NULL;
    if (first == NULL) {
        return nk_false;
    }

    // Focus the widget for when the menu closes, and the first action each time the menu opens.
    nk_console_set_active_widget(widget);
    nk_console_set_active_widget(first);
    nk_console_set_active_parent(menu);
    return nk_true;
}

/**
 * Trigger NK_CONSOLE_EVENT_CONTEXT_MENU on the widget, and then open its context menu.
 *
 * @param widget The widget to open the context menu of. For a row, its focused child comes first.
 *
 * @return nk_true if the context menu was opened, or the event was handled, nk_false otherwise.
 *
 * @internal
 */
static nk_bool nk_console_context_menu_request(nk_console* widget) {
    if (widget->type == NK_CONSOLE_ROW && nk_console_selectable(widget)) {
        nk_console* child = nk_console_row_active_child(widget);
        if (child != NULL && nk_console_context_menu_request(child)) {
            return nk_true;
        }
    }
    if (!nk_console_selectable(widget) || (widget->context_menu == NULL && widget->events == NULL)) {
        return nk_false;
    }

    nk_console* active_parent = nk_console_active_parent(widget);
    nk_console_set_active_widget(widget);
    nk_bool handled = nk_console_trigger_event(widget, NK_CONSOLE_EVENT_CONTEXT_MENU);

    // The event may have navigated elsewhere, or freed the widget, which moves the focus away from it.
    if (nk_console_active_parent(widget) != active_parent) {
        return nk_true;
    }
    for (nk_console* w = widget; w != active_parent && w->parent != NULL; w = w->parent) {
        if (w->parent->activeWidget != w) {
            return nk_true;
        }
    }
    return nk_console_context_menu_open(widget) || handled;
}

NK_API nk_bool nk_console_context_menu_check(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    nk_bool pushed = nk_console_button_pushed(widget, NK_CONSOLE_CONTEXT_MENU_BUTTON) ||
                     nk_input_is_key_released(&widget->ctx->input, NK_CONSOLE_KEY_CONTEXT_MENU);
    return pushed && nk_console_context_menu_request(widget);
}

/**
 * Focus the widget and open its context menu when it's right-clicked.
 *
 * @param widget The widget that was rendered.
 * @param bounds The bounds the widget was rendered in, without the window's scroll applied.
 *
 * @internal
 */
static void nk_console_context_menu_check_mouse(nk_console* widget, struct nk_rect bounds) {
    struct nk_context* ctx = widget->ctx;
    nk_console* top = nk_console_get_top(widget);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    if (top_data->input_processed || !nk_input_is_mouse_released(&ctx->input, NK_BUTTON_RIGHT) || nk_console_window_is_covered(top)) {
        return;
    }

    nk_uint scroll_x, scroll_y;
    nk_window_get_scroll(ctx, &scroll_x, &scroll_y);
    bounds.x -= (float)scroll_x;
    bounds.y -= (float)scroll_y;
    if (!nk_input_is_mouse_hovering_rect(&ctx->input, nk_window_get_content_region(ctx)) || !nk_input_mouse_clicked(&ctx->input, NK_BUTTON_RIGHT, bounds)) {
        return;
    }
    if (widget->type == NK_CONSOLE_ROW) {
        nk_console_row_pick_hovered_child(widget, bounds);
    }
    if (nk_console_context_menu_request(widget)) {
        top_data->input_processed = nk_true;
    }
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_CONTEXT_MENU_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
