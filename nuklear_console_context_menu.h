#ifndef NK_CONSOLE_CONTEXT_MENU_H__
#define NK_CONSOLE_CONTEXT_MENU_H__

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Get the context menu attached to @p widget, creating it on the first call.
 *
 * The context menu is a list of actions that opens when the user presses NK_CONSOLE_CONTEXT_MENU_BUTTON on the
 * gamepad, NK_CONSOLE_KEY_CONTEXT_MENU on the keyboard, or right-clicks while @p widget is focused. Add actions to it
 * with the existing widget functions, like nk_console_button_onclick(). Choosing an action triggers its callback and
 * closes the menu, while Back closes it and returns focus to @p widget. The menu is freed along with @p widget.
 *
 * An action's callback must not free @p widget directly, as the menu and the action are freed with it. Defer that with
 * NK_CONSOLE_EVENT_POST_RENDER_ONCE instead.
 *
 * @code
 * nk_console* menu = nk_console_context_menu(widget);
 * nk_console_button_onclick(menu, "Rename", &on_rename);
 * nk_console_button_onclick(menu, "Delete", &on_delete);
 * @endcode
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
 * Open the context menu attached to @p widget, focusing its first action.
 *
 * @param widget The widget whose context menu to open.
 *
 * @return nk_true if the menu was opened, nk_false when @p widget has no context menu, or no actions to choose from.
 */
NK_API nk_bool nk_console_context_menu_open(nk_console* widget);

/**
 * Close the given context menu, returning focus to the widget it was opened from. Does nothing when it isn't open.
 *
 * @param menu The context menu to close.
 */
NK_API void nk_console_context_menu_close(nk_console* menu);

/**
 * Open @p widget's context menu when the context menu button, key or right-click is pressed.
 *
 * Internal helper called on the focused widget by nk_console_check_up_down(), and by widgets that handle their own input.
 *
 * @param widget The focused widget.
 *
 * @return nk_true if the context menu was opened, nk_false otherwise.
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
    menu->alignment = NK_TEXT_LEFT;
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
    if (menu == NULL) {
        return nk_false;
    }

    // Focus the first action each time the menu opens.
    for (size_t i = 0; i < cvector_size(menu->children); i++) {
        if (menu->children[i] != NULL && nk_console_selectable(menu->children[i])) {
            nk_console_set_active_widget(menu->children[i]);
            nk_console_set_active_parent(menu);
            return nk_true;
        }
    }

    return nk_false;
}

NK_API void nk_console_context_menu_close(nk_console* menu) {
    NK_ASSERT(menu != NULL);
    NK_ASSERT(menu->type == NK_CONSOLE_CONTEXT_MENU);

    // Only leave the menu when it, or a widget within it, is being displayed.
    for (nk_console* p = nk_console_active_parent(menu); p != NULL; p = p->parent) {
        if (p == menu) {
            nk_console_navigate_back(menu);
            return;
        }
    }
}

NK_API nk_bool nk_console_context_menu_check(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    if (widget->context_menu == NULL || widget->disabled) {
        return nk_false;
    }

    struct nk_context* ctx = widget->ctx;
    nk_bool pushed = nk_console_button_pushed(widget, NK_CONSOLE_CONTEXT_MENU_BUTTON) ||
                     nk_input_is_key_released(&ctx->input, NK_CONSOLE_KEY_CONTEXT_MENU) ||
                     (nk_input_is_mouse_released(&ctx->input, NK_BUTTON_RIGHT) && ctx->current != NULL && nk_window_is_hovered(ctx) && !nk_console_window_is_covered(nk_console_get_top(widget)));
    if (!pushed) {
        return nk_false;
    }

    return nk_console_context_menu_open(widget);
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_CONTEXT_MENU_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
