#ifndef NK_CONSOLE_WINDOW_H__
#define NK_CONSOLE_WINDOW_H__

/**
 * Data for an additional window.
 *
 * It starts with the same data as the top-level console, so each window has its own menus, focus, scroll and messages.
 */
typedef struct nk_console_window_data {
    nk_console_top_data top; /** Must be first, as the window is treated as a top-level console. */
    nk_console* console; /** The main console that owns the window. */
    nk_console* opener; /** The window that had focus when this one was created, or NULL for the main console. */
    struct nk_rect bounds; /** The bounds of the window. */
    nk_flags flags; /** The Nuklear window flags. */
    nk_bool modal; /** Keeps the focus until the window is closed. */
    nk_bool closing; /** The window is closed and freed once everything has rendered. */
    char name[64]; /** Unique Nuklear name, so that windows can share a title. */
} nk_console_window_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Create an additional window, shown on top of the main console's window. It's focused when created.
 *
 * Add widgets to it like any other parent. Each window has its own menus, focus, scroll and messages, while the gamepads
 * and user data are shared with the main console.
 *
 * Only the focused window receives keyboard and gamepad input. The titles of the others are dimmed, or use the style's
 * window.header.label_normal when it differs from window.header.label_active.
 *
 * Switch between windows with LB/RB (Ctrl+Tab/Ctrl+Shift+Tab or Shift+Up/Down on keyboard), or by clicking on one. Within
 * tabs, these switch tabs first, moving on to the next window after the last tab. Within list views, LB/RB page through
 * the list, while Ctrl+Tab/Ctrl+Shift+Tab still switch.
 *
 * Windows are rendered by nk_console_render_window(). When using nk_console_render() instead, call
 * nk_console_render_windows() after nk_end().
 *
 * @param console Any widget within the console family. The window always belongs to the main console.
 * @param title The title of the window, displayed with NK_WINDOW_TITLE. Change it with nk_console_set_label().
 * @param bounds The bounds of the window.
 * @param flags The Nuklear window flags. With NK_WINDOW_CLOSABLE, the close button and navigating back from the window's top menu both close it.
 *
 * @return The new window.
 *
 * @see nk_console_window_close()
 */
NK_API nk_console* nk_console_window(nk_console* console, const char* title, struct nk_rect bounds, nk_flags flags);

/**
 * Close and free the window containing the given widget, once everything has rendered.
 *
 * Safe to call from the event handlers of the window's own widgets. Does nothing for the main console.
 * NK_CONSOLE_EVENT_DESTROYED is triggered on the window when it's freed.
 *
 * @param widget The window, or any widget within it.
 */
NK_API void nk_console_window_close(nk_console* widget);

/**
 * Set whether or not the window is modal, like for a confirmation prompt.
 *
 * A modal window takes the focus, and keeps it until it's closed or hidden. Only the windows opened from it can be focused
 * in the meantime.
 *
 * @param window The window created with nk_console_window().
 * @param modal True to have the window keep the focus.
 */
NK_API void nk_console_window_set_modal(nk_console* window, nk_bool modal);

/**
 * Focus the window containing the given widget, bringing it to the front. Does nothing while a modal window blocks it.
 *
 * @param widget The window, or any widget within it. Use the main console to focus the main window.
 */
NK_API void nk_console_window_focus(nk_console* widget);

/**
 * Get the window that receives keyboard and gamepad input.
 *
 * @param widget Any widget within the console family.
 *
 * @return The focused window, or the main console when the main window has focus.
 */
NK_API nk_console* nk_console_focused_window(nk_console* widget);

/**
 * Move or resize a window.
 *
 * @param window The window created with nk_console_window().
 * @param bounds The new bounds of the window.
 */
NK_API void nk_console_window_set_bounds(nk_console* window, struct nk_rect bounds);

/**
 * Render the windows created with nk_console_window().
 *
 * Called by nk_console_render_window(), so it's only needed when rendering with nk_console_render(). Call it every frame,
 * after nk_end().
 *
 * @param console Any widget within the console family.
 */
NK_API void nk_console_render_windows(nk_console* console);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_WINDOW_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_WINDOW_IMPLEMENTATION_ONCE
#define NK_CONSOLE_WINDOW_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Get the main console for the given widget, even when the widget is in an additional window.
 *
 * @internal
 */
static nk_console* nk_console_window_main(nk_console* widget) {
    nk_console* top = nk_console_get_top(widget);
    if (top->type == NK_CONSOLE_WINDOW && top->data != NULL) {
        nk_console* main_console = ((nk_console_window_data*)top->data)->console;
        return main_console != NULL ? main_console : top;
    }
    return top;
}

/**
 * Get the data shared by all windows, like the gamepads.
 *
 * @internal
 */
static nk_console_top_data* nk_console_window_main_data(nk_console* widget) {
    return (nk_console_top_data*)nk_console_window_main(widget)->data;
}

/**
 * Whether or not the given top-level console or window has focus.
 *
 * @internal
 */
static nk_bool nk_console_window_has_focus(nk_console* top) {
    nk_console_top_data* data = nk_console_window_main_data(top);
    return data == NULL || data->focused_window == (top->type == NK_CONSOLE_WINDOW ? top : NULL);
}

/**
 * Whether or not the given top-level console or window accepts input this frame.
 *
 * Nothing does right after the focus changed, so that the same input doesn't also act on the newly focused window.
 *
 * @internal
 */
static nk_bool nk_console_window_has_input(nk_console* top) {
    nk_console_top_data* data = nk_console_window_main_data(top);
    return data == NULL || (!data->focus_changed && nk_console_window_has_focus(top));
}

/**
 * Have an unfocused window always use the style's normal header, as Nuklear treats windows as active when hovering them.
 *
 * The title is dimmed when the style doesn't already tell the two apart.
 *
 * @internal
 */
static void nk_console_window_header_style(nk_console* top, struct nk_style_window_header* header) {
    if (nk_console_window_has_focus(top)) {
        return;
    }
    if (nk_color_u32(header->label_normal) == nk_color_u32(header->label_active)) {
        struct nk_color color = header->label_normal;
        struct nk_color background = header->normal.type == NK_STYLE_ITEM_COLOR ? header->normal.data.color : top->ctx->style.window.background;
        color.r = (nk_byte)((color.r + background.r * 2) / 3);
        color.g = (nk_byte)((color.g + background.g * 2) / 3);
        color.b = (nk_byte)((color.b + background.b * 2) / 3);
        header->label_normal = color;
    }
    header->active = header->normal;
    header->hover = header->normal;
    header->label_active = header->label_normal;
    header->label_hover = header->label_normal;
}

/**
 * Get the Nuklear window that the top-level console or window was last rendered in, or NULL when there isn't one.
 *
 * @internal
 */
static struct nk_window* nk_console_window_find(nk_console* top) {
    nk_hash name = ((nk_console_top_data*)top->data)->window_name;
    if (name == 0 || top->ctx == NULL) {
        return NULL;
    }
    for (struct nk_window* win = top->ctx->begin; win != NULL; win = win->next) {
        if (win->name == name) {
            return win;
        }
    }
    return NULL;
}

/**
 * Get the front-most Nuklear window under the mouse.
 *
 * @internal
 */
static struct nk_window* nk_console_window_hovered(struct nk_context* ctx) {
    for (struct nk_window* win = ctx->end; win != NULL; win = win->prev) {
        struct nk_rect bounds = win->bounds;
        if ((win->flags & NK_WINDOW_HIDDEN) != 0) {
            continue;
        }
        if ((win->flags & NK_WINDOW_MINIMIZED) != 0) {
            bounds.h = ctx->style.font->height + 2.0f * (ctx->style.window.header.padding.y + ctx->style.window.header.label_padding.y);
        }
        if (nk_input_is_mouse_hovering_rect(&ctx->input, bounds)) {
            return win;
        }
    }
    return NULL;
}

/**
 * Whether or not another window covers the current one at the mouse position.
 *
 * @internal
 */
static nk_bool nk_console_window_is_covered(nk_console* top) {
    if (cvector_size(nk_console_window_main_data(top)->windows) == 0) {
        return nk_false;
    }
    struct nk_window* hovered = nk_console_window_hovered(top->ctx);
    return hovered != NULL && hovered != top->ctx->current;
}

/**
 * Get the modal window that keeps the given top-level console or window from being focused, or NULL if it can be.
 *
 * @internal
 */
static nk_console* nk_console_window_blocked_by(nk_console* top) {
    nk_console_top_data* data = nk_console_window_main_data(top);
    nk_console* modal = NULL;
    for (size_t i = cvector_size(data->windows); i-- > 0 && modal == NULL;) {
        nk_console_window_data* window_data = (nk_console_window_data*)data->windows[i]->data;
        if (window_data->modal && !window_data->closing && nk_console_is_visible(data->windows[i])) {
            modal = data->windows[i];
        }
    }
    if (modal == NULL) {
        return NULL;
    }

    // Windows opened from the modal one aren't blocked.
    for (nk_console* window = top->type == NK_CONSOLE_WINDOW ? top : NULL; window != NULL; window = ((nk_console_window_data*)window->data)->opener) {
        if (window == modal) {
            return NULL;
        }
    }
    return modal;
}

/**
 * Tell Nuklear whether or not the window has focus, as Nuklear ignores input for read-only windows.
 *
 * @internal
 */
static void nk_console_window_apply_focus(nk_console* top) {
    struct nk_window* win = nk_console_window_find(top);
    if (win == NULL) {
        return;
    }
    if (!nk_console_window_has_focus(top)) {
        win->flags |= (nk_flags)NK_WINDOW_ROM;
        return;
    }

    // Background windows stay behind the others, even when focused.
    if ((win->flags & NK_WINDOW_BACKGROUND) == 0) {
        nk_window_set_focus(top->ctx, win->name_string);
    }
    top->ctx->active = win;
    win->flags &= ~(nk_flags)NK_WINDOW_ROM;
}

/**
 * Apply the focus to all of the windows.
 *
 * @internal
 */
static void nk_console_windows_apply_focus(nk_console* main_console) {
    nk_console_top_data* data = (nk_console_top_data*)main_console->data;
    nk_console_window_apply_focus(main_console);
    for (size_t i = 0; i < cvector_size(data->windows); i++) {
        nk_console_window_apply_focus(data->windows[i]);
    }
}

/**
 * Prepare the windows for a new frame, focusing the one that was clicked. Only runs once per frame.
 *
 * @internal
 */
static void nk_console_windows_begin(nk_console* main_console) {
    nk_console_top_data* data = (nk_console_top_data*)main_console->data;
    if (data->windows_begun) {
        return;
    }
    data->windows_begun = nk_true;
    if (cvector_size(data->windows) == 0) {
        return;
    }
    data->focus_changed = nk_false;

    if (nk_input_is_mouse_pressed(&main_console->ctx->input, NK_BUTTON_LEFT)) {
        struct nk_window* hovered = nk_console_window_hovered(main_console->ctx);
        if (hovered != NULL && hovered->name == data->window_name && nk_console_window_blocked_by(main_console) == NULL) {
            data->focused_window = NULL;
        }
        for (size_t i = 0; hovered != NULL && i < cvector_size(data->windows); i++) {
            if (hovered->name == ((nk_console_top_data*)data->windows[i]->data)->window_name && nk_console_window_blocked_by(data->windows[i]) == NULL) {
                data->focused_window = data->windows[i];
            }
        }
    }

    // A window that isn't displayed can't hold the focus.
    if (data->focused_window != NULL && !nk_console_is_visible(data->focused_window)) {
        data->focused_window = NULL;
    }

    // A modal window takes the focus, like when it's shown again.
    nk_console* modal = nk_console_window_blocked_by(nk_console_focused_window(main_console));
    if (modal != NULL) {
        data->focused_window = modal;
    }
    nk_console_windows_apply_focus(main_console);
}

/**
 * Focus the next or previous visible window, wrapping around the ends.
 *
 * @return True if the focus changed.
 *
 * @internal
 */
static nk_bool nk_console_windows_step(nk_console* widget, int direction) {
    nk_console* main_console = nk_console_window_main(widget);
    nk_console_top_data* data = (nk_console_top_data*)main_console->data;
    int count = (int)cvector_size(data->windows);

    // The main window comes first, at 0, followed by the others.
    int index = 0;
    for (int i = 0; i < count; i++) {
        if (data->windows[i] == data->focused_window) {
            index = i + 1;
        }
    }
    for (int i = 0; i < count; i++) {
        index = (index + direction + count + 1) % (count + 1);
        nk_console* target = index == 0 ? main_console : data->windows[index - 1];
        if (nk_console_is_visible(target) && (index == 0 || !((nk_console_window_data*)target->data)->closing) && nk_console_window_blocked_by(target) == NULL) {
            nk_console_window_focus(target);
            return nk_true;
        }
    }
    return nk_false;
}

/**
 * Get the direction to switch in with the Tab key: 1 for Ctrl+Tab, -1 for Ctrl+Shift+Tab, or 0 when it wasn't pushed.
 *
 * @internal
 */
static int nk_console_tab_key_direction(nk_console* top) {
    const struct nk_input* input = &top->ctx->input;
    if (!nk_console_window_has_input(top) || !nk_input_is_key_released(input, NK_KEY_TAB) || !nk_input_is_key_down(input, NK_KEY_CTRL)) {
        return 0;
    }
    return nk_input_is_key_down(input, NK_KEY_SHIFT) ? -1 : 1;
}

/**
 * Switch tabs when the widget is a Tabs widget or within one, or switch windows otherwise.
 *
 * Moving past the first or last tab switches windows, or wraps around the tabs when there are no other windows.
 *
 * @param widget The focused widget.
 * @param direction 1 for the next, -1 for the previous, or 0 to do nothing.
 *
 * @return True if the input was used, which is always the case within tabs.
 *
 * @internal
 */
static nk_bool nk_console_switch(nk_console* widget, int direction) {
    if (direction == 0) {
        return nk_false;
    }
    nk_console* tabs = nk_console_tabs_find_for(widget);
    if (tabs != NULL && nk_console_tabs_step(tabs, direction, nk_false)) {
        return nk_true;
    }
    if (nk_console_windows_step(widget, direction)) {
        return nk_true;
    }
    if (tabs != NULL) {
        nk_console_tabs_step(tabs, direction, nk_true);
        return nk_true;
    }
    return nk_false;
}

/**
 * Remove the window from the main console before it's freed.
 *
 * @internal
 */
static void nk_console_window_detach(nk_console* window) {
    nk_console_window_data* window_data = (nk_console_window_data*)window->data;
    nk_console* main_console = window_data->console;
    if (main_console == NULL) {
        return;
    }

    nk_console_top_data* data = (nk_console_top_data*)main_console->data;
    for (size_t i = 0; i < cvector_size(data->windows); i++) {
        if (data->windows[i] == window) {
            cvector_erase(data->windows, i);
            break;
        }
    }
    for (size_t i = 0; i < cvector_size(data->windows); i++) {
        nk_console_window_data* other = (nk_console_window_data*)data->windows[i]->data;
        if (other->opener == window) {
            other->opener = window_data->opener;
        }
    }

    struct nk_window* win = nk_console_window_find(window);
    if (win != NULL && window->ctx->current != win) {
        nk_window_close(window->ctx, win->name_string);
    }

    // Return to where the window was opened from, unless another modal window is open.
    if (data->focused_window == window) {
        nk_console* next = window_data->opener != NULL ? window_data->opener : main_console;
        nk_console* modal = nk_console_window_blocked_by(next);
        nk_console_window_focus(modal != NULL ? modal : next);
    }

    // Restore the focus after the next frame, as Nuklear has the other windows read-only until the closed one is gone.
    data->focus_changed = nk_true;
}

/**
 * Free all windows of the given main console.
 *
 * @internal
 */
static void nk_console_windows_free(nk_console* main_console) {
    nk_console_top_data* data = (nk_console_top_data*)main_console->data;
    while (cvector_size(data->windows) > 0) {
        nk_console_free(data->windows[cvector_size(data->windows) - 1]);
    }
    cvector_free(data->windows);
    data->windows = NULL;
}

NK_API nk_console* nk_console_window(nk_console* console, const char* title, struct nk_rect bounds, nk_flags flags) {
    NK_ASSERT(console != NULL);
    nk_console* main_console = nk_console_window_main(console);
    nk_console_top_data* main_data = (nk_console_top_data*)main_console->data;

    nk_console* window = nk_console_init_top(main_console->ctx, NK_CONSOLE_WINDOW, sizeof(nk_console_window_data));
    nk_console_set_label(window, title, 0);

    nk_console_window_data* data = (nk_console_window_data*)window->data;
    data->console = main_console;
    data->opener = main_data->focused_window;
    data->bounds = bounds;
    data->flags = flags;

    // Build a unique name from the address and a counter, as the address may be reused once a window is freed.
    nk_size parts[2];
    parts[0] = (nk_size)window;
    parts[1] = (nk_size)++main_data->window_count;
    int length = 0;
    for (const char* prefix = "nk_console_window"; *prefix != '\0'; prefix++) {
        data->name[length++] = *prefix;
    }
    for (int i = 0; i < 2; i++) {
        data->name[length++] = '_';
        do {
            data->name[length++] = (char)('a' + (int)(parts[i] & 15));
            parts[i] >>= 4;
        } while (parts[i] != 0);
    }
    data->name[length] = '\0';

    cvector_push_back(main_data->windows, window);
    nk_console_window_focus(window);
    return window;
}

NK_API void nk_console_window_close(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    nk_console* window = nk_console_get_top(widget);
    if (window->type == NK_CONSOLE_WINDOW) {
        ((nk_console_window_data*)window->data)->closing = nk_true;
    }
}

NK_API void nk_console_window_set_modal(nk_console* window, nk_bool modal) {
    NK_ASSERT(window != NULL);
    NK_ASSERT(window->type == NK_CONSOLE_WINDOW);
    ((nk_console_window_data*)window->data)->modal = modal;

    // Take the focus, unless it's already on the window or one opened from it.
    if (modal && nk_console_window_blocked_by(nk_console_focused_window(window)) == window) {
        nk_console_window_focus(window);
    }
}

NK_API void nk_console_window_focus(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    nk_console* top = nk_console_get_top(widget);
    if (nk_console_window_blocked_by(top) != NULL) {
        return;
    }
    nk_console_top_data* data = nk_console_window_main_data(top);
    nk_console* window = top->type == NK_CONSOLE_WINDOW ? top : NULL;
    if (data->focused_window != window) {
        data->focused_window = window;
        data->focus_changed = nk_true;
    }
}

NK_API nk_console* nk_console_focused_window(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    nk_console* main_console = nk_console_window_main(widget);
    nk_console* focused = ((nk_console_top_data*)main_console->data)->focused_window;
    return focused != NULL ? focused : main_console;
}

NK_API void nk_console_window_set_bounds(nk_console* window, struct nk_rect bounds) {
    NK_ASSERT(window != NULL);
    NK_ASSERT(window->type == NK_CONSOLE_WINDOW);
    nk_console_window_data* data = (nk_console_window_data*)window->data;
    data->bounds = bounds;

    // Nuklear keeps its own bounds for windows that the user can move or scale.
    struct nk_window* win = nk_console_window_find(window);
    if (win != NULL) {
        win->bounds = bounds;
    }
}

NK_API void nk_console_render_windows(nk_console* console) {
    NK_ASSERT(console != NULL);
    nk_console* main_console = nk_console_window_main(console);
    nk_console_top_data* data = (nk_console_top_data*)main_console->data;
    NK_ASSERT(main_console->ctx->current == NULL && "Call nk_console_render_windows() after nk_end()");
    nk_console_windows_begin(main_console);

    // Event handlers may create more windows while rendering, so check the size each time.
    for (size_t i = 0; i < cvector_size(data->windows); i++) {
        nk_console* window = data->windows[i];
        nk_console_window_data* window_data = (nk_console_window_data*)window->data;
        if (window_data->closing || !nk_console_is_visible(window)) {
            continue;
        }

        nk_console_window_apply_focus(window);
        nk_console_render_nk_window(window, window_data->name, window->label != NULL ? window->label : "", window_data->bounds, window_data->flags);

        // Nuklear hides the window when its close button is clicked.
        struct nk_window* win = nk_console_window_find(window);
        if (win != NULL && (win->flags & NK_WINDOW_HIDDEN) != 0 && (window_data->flags & NK_WINDOW_HIDDEN) == 0) {
            window_data->closing = nk_true;
        }
    }

    // Free the closed windows. Start over after each, as its event handlers may change the windows.
    for (size_t i = 0; i < cvector_size(data->windows);) {
        if (((nk_console_window_data*)data->windows[i]->data)->closing) {
            nk_console_free(data->windows[i]);
            i = 0;
        }
        else {
            i++;
        }
    }

    if (data->focus_changed || cvector_size(data->windows) > 0) {
        nk_console_windows_apply_focus(main_console);
    }
    data->focus_changed = nk_false;
    data->windows_begun = nk_false;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_WINDOW_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
