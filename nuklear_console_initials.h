#ifndef NK_CONSOLE_INITIALS_H__
#define NK_CONSOLE_INITIALS_H__

#ifndef NK_CONSOLE_INITIALS_CHARSET
/**
 * The default set of characters each initials slot cycles through.
 *
 * @see nk_console_initials()
 */
#define NK_CONSOLE_INITIALS_CHARSET "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ."
#endif

/**
 * Data for the arcade-style Initials widget.
 */
typedef struct nk_console_initials_data {
    char* buffer; /** The caller-provided buffer, with room for length + 1 characters. */
    int length; /** The number of character slots. */
    char* charset; /** A copy of the characters each slot cycles through. */
    int charset_length; /** The number of characters in the charset. */
    int cursor; /** The slot currently being edited. */
    nk_bool editing; /** Whether or not the slots are being edited. */
    nk_bool typed; /** Whether or not characters were typed in the last frame. */
} nk_console_initials_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add an arcade-style initials entry widget, like on a high score screen.
 *
 * Press A to edit the slots. While editing, Left/Right move between the slots, Up/Down cycle the current slot's
 * character through the charset, and typing a character sets the slot and moves to the next one. A on the last slot,
 * or Back, stops editing. Fires NK_CONSOLE_EVENT_CHANGED whenever a character changes.
 *
 * Characters in the buffer that aren't in the charset are replaced with their other letter case when available, or the
 * first charset character otherwise, and the buffer is padded to the slot count.
 *
 * @param parent The parent widget.
 * @param label The label to display, or NULL for none.
 * @param buffer Where to store the initials. Must have room for @p length + 1 characters, and is always NUL-terminated.
 * @param length The number of character slots.
 * @param charset The single-byte characters to cycle through, or NULL for NK_CONSOLE_INITIALS_CHARSET. The string is copied.
 *
 * @return The new initials widget.
 */
NK_API nk_console* nk_console_initials(nk_console* parent, const char* label, char* buffer, int length, const char* charset);

/** Render the initials widget. @return The bounding rect. */
NK_API struct nk_rect nk_console_initials_render(nk_console* console);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_INITIALS_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_INITIALS_IMPLEMENTATION_ONCE
#define NK_CONSOLE_INITIALS_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Find the index of the given character within the initials charset.
 *
 * @return The index of the character, or -1 when it isn't in the charset.
 *
 * @internal
 */
static int nk_console_initials_charset_index(nk_console_initials_data* data, char character) {
    for (int i = 0; i < data->charset_length; i++) {
        if (data->charset[i] == character) {
            return i;
        }
    }
    return -1;
}

/**
 * Map the given character onto the charset, trying its other letter case when it isn't found.
 *
 * @return The character from the charset, or '\0' when it can't be entered.
 *
 * @internal
 */
static char nk_console_initials_charset_match(nk_console_initials_data* data, nk_rune character) {
    if (character == 0 || character > 255) {
        return '\0';
    }

    char c = (char)character;
    if (nk_console_initials_charset_index(data, c) >= 0) {
        return c;
    }

    // Allow typing lowercase letters into an uppercase charset, and vice versa.
    if (c >= 'a' && c <= 'z') {
        c = (char)(c - 'a' + 'A');
    }
    else if (c >= 'A' && c <= 'Z') {
        c = (char)(c - 'A' + 'a');
    }
    else {
        return '\0';
    }

    return nk_console_initials_charset_index(data, c) >= 0 ? c : '\0';
}

/**
 * Pad the buffer to the slot count, replacing characters that aren't in the charset.
 *
 * @internal
 */
static void nk_console_initials_normalize(nk_console_initials_data* data) {
    nk_bool ended = nk_false;
    for (int i = 0; i < data->length; i++) {
        if (data->buffer[i] == '\0') {
            ended = nk_true;
        }

        char c = ended ? '\0' : nk_console_initials_charset_match(data, (nk_rune)(unsigned char)data->buffer[i]);
        data->buffer[i] = c != '\0' ? c : data->charset[0];
    }
    data->buffer[data->length] = '\0';
}

/**
 * Set the character of the active slot, triggering the changed event when it's different.
 *
 * @internal
 */
static void nk_console_initials_set_slot(nk_console* console, nk_console_initials_data* data, char character) {
    if (data->buffer[data->cursor] == character) {
        return;
    }
    data->buffer[data->cursor] = character;
    nk_console_trigger_event(console, NK_CONSOLE_EVENT_CHANGED);
}

/**
 * Get the color of the given style item, falling back to the window background for images.
 *
 * @internal
 */
static struct nk_color nk_console_initials_style_color(struct nk_context* ctx, const struct nk_style_item* item) {
    if (item->type == NK_STYLE_ITEM_COLOR) {
        return item->data.color;
    }
    return ctx->style.window.background;
}

/**
 * Whether the given widget is an initials widget with its slots being edited.
 *
 * @internal
 */
static nk_bool nk_console_initials_editing(nk_console* widget) {
    return widget->type == NK_CONSOLE_INITIALS && widget->data != NULL && ((nk_console_initials_data*)widget->data)->editing && nk_console_selectable(widget);
}

/**
 * Handle the input while the slots are being edited.
 *
 * @internal
 */
static void nk_console_initials_edit(nk_console* console, nk_console_initials_data* data) {
    nk_console* top = nk_console_get_top(console);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    if (top_data->input_processed) {
        return;
    }

    // Typed characters set the slot and move to the next one.
    struct nk_keyboard* keyboard = &console->ctx->input.keyboard;
    if (keyboard->text_len > 0) {
        int offset = 0;
        while (offset < keyboard->text_len) {
            nk_rune unicode = 0;
            int glyph_len = nk_utf_decode(keyboard->text + offset, &unicode, keyboard->text_len - offset);
            if (glyph_len <= 0) {
                break;
            }
            offset += glyph_len;

            char c = nk_console_initials_charset_match(data, unicode);
            if (c != '\0') {
                nk_console_initials_set_slot(console, data, c);
                if (data->cursor < data->length - 1) {
                    data->cursor++;
                }
            }
        }

        // Consume the text so that a keyboard-backed gamepad doesn't act on it.
        data->typed = nk_true;
        top_data->input_processed = nk_true;
        return;
    }

    // Such a gamepad releases the buttons in the frame after the text.
    if (data->typed) {
        data->typed = nk_false;
        for (int button = 0; button < NK_GAMEPAD_BUTTON_LAST; button++) {
            if (nk_gamepad_is_button_released(nk_console_get_gamepads(top), nk_console_get_gamepad_num(top), (enum nk_gamepad_button)button)) {
                top_data->input_processed = nk_true;
                return;
            }
        }
    }

    int index = nk_console_initials_charset_index(data, data->buffer[data->cursor]);
    if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_UP)) {
        index = index < 0 ? 0 : (index + 1) % data->charset_length;
        nk_console_initials_set_slot(console, data, data->charset[index]);
        top_data->input_processed = nk_true;
    }
    else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_DOWN)) {
        index = index <= 0 ? data->charset_length - 1 : index - 1;
        nk_console_initials_set_slot(console, data, data->charset[index]);
        top_data->input_processed = nk_true;
    }
    else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LEFT) || nk_input_is_key_released(&console->ctx->input, NK_KEY_BACKSPACE)) {
        if (data->cursor > 0) {
            data->cursor--;
        }
        top_data->input_processed = nk_true;
    }
    else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RIGHT)) {
        if (data->cursor < data->length - 1) {
            data->cursor++;
        }
        top_data->input_processed = nk_true;
    }
    else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_A)) {
        // Confirm the slot, finishing on the last one.
        if (data->cursor < data->length - 1) {
            data->cursor++;
        }
        else {
            data->editing = nk_false;
        }
        top_data->input_processed = nk_true;
    }
    else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_B)) {
        data->editing = nk_false;
        top_data->input_processed = nk_true;
    }
}

NK_API struct nk_rect nk_console_initials_render(nk_console* console) {
    nk_console_initials_data* data = (nk_console_initials_data*)console->data;
    NK_ASSERT(data != NULL);

    nk_console_layout_widget(console);

    nk_console* top = nk_console_get_top(console);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    nk_bool active = nk_console_is_active_widget(console);

    // Stop editing when focus moves away.
    if (console->disabled || !active) {
        data->editing = nk_false;
    }

    // Handle the input.
    if (data->editing) {
        nk_console_initials_edit(console, data);
    }
    else if (!console->disabled && active && !top_data->input_processed && nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_A)) {
        data->editing = nk_true;
        data->cursor = 0;
        top_data->input_processed = nk_true;
    }

    // Display the label
    if (console->label != NULL && nk_strlen(console->label) > 0) {
        if (!active) {
            nk_widget_disable_begin(console->ctx);
        }
        nk_label(console->ctx, console->label, NK_TEXT_LEFT);
        if (!active) {
            nk_widget_disable_end(console->ctx);
        }
    }

    struct nk_rect widget_bounds = nk_layout_widget_bounds(console->ctx);

    if (console->disabled) {
        nk_widget_disable_begin(console->ctx);
    }

    // Display the slots, each as a square box.
    struct nk_rect bounds;
    enum nk_widget_layout_states state = nk_widget(&bounds, console->ctx);
    if (state != NK_WIDGET_INVALID) {
        struct nk_context* ctx = console->ctx;

        // Like Nuklear's own widgets, ignore the mouse when another window has focus, as it may cover this one.
        nk_bool clickable = state == NK_WIDGET_VALID && (ctx->current->layout->flags & NK_WINDOW_ROM) == 0;
        const struct nk_style_button* style = &ctx->style.button;
        const struct nk_user_font* font = ctx->style.font;
        struct nk_command_buffer* canvas = nk_window_get_canvas(ctx);
        float spacing = ctx->style.window.spacing.x;
        float size = NK_MIN(bounds.h, (bounds.w - spacing * (float)(data->length - 1)) / (float)data->length);
        for (int i = 0; i < data->length; i++) {
            struct nk_rect slot = nk_rect(bounds.x + (float)i * (size + spacing), bounds.y + (bounds.h - size) / 2.0f, size, size);

            // Allow the mouse to pick a slot to edit. The click must also start on it, so that dragging to scroll leaves it alone.
            if (clickable && nk_input_is_mouse_released(&ctx->input, NK_BUTTON_LEFT) && nk_input_has_mouse_click_in_button_rect(&ctx->input, NK_BUTTON_LEFT, slot)) {
                nk_console_set_active_widget(console);
                data->editing = nk_true;
                data->cursor = i;
                top_data->input_processed = nk_true;
            }

            // The slot being edited is shown as active, and the others as hovered while focused.
            struct nk_color background = nk_console_initials_style_color(ctx, &style->normal);
            struct nk_color text = style->text_normal;
            struct nk_color border_color = style->border_color;
            float border = style->border;
            if (data->editing && i == data->cursor) {
                background = nk_console_initials_style_color(ctx, &style->active);
                text = style->text_active;

                // Outline it too, as the active and hover colors may be nearly the same, like in Nuklear's default style.
                border_color = style->text_hover;
                border = NK_MAX(border, 2.0f);
            }
            else if (active) {
                background = nk_console_initials_style_color(ctx, &style->hover);
                text = style->text_hover;
            }
            background = nk_rgb_factor(background, style->color_factor_background);
            text = nk_rgb_factor(text, style->color_factor_text);

            nk_fill_rect(canvas, slot, style->rounding, background);
            if (border > 0) {
                nk_stroke_rect(canvas, slot, style->rounding, border, nk_rgb_factor(border_color, style->color_factor_background));
            }

            // Center the character within the slot.
            float text_width = font->width(font->userdata, font->height, data->buffer + i, 1);
            struct nk_rect text_bounds = nk_rect(slot.x + (slot.w - text_width) / 2.0f, slot.y + (slot.h - font->height) / 2.0f, text_width, font->height);
            nk_draw_text(canvas, text_bounds, data->buffer + i, 1, font, background, text);
        }
    }

    if (console->disabled) {
        nk_widget_disable_end(console->ctx);
    }

    // Allow switching up/down in widgets, unless the slots are capturing the input.
    if (active) {
        if (!data->editing) {
            nk_console_check_up_down(console);
        }
        nk_console_check_tooltip(console);
    }

    return widget_bounds;
}

/**
 * Free the copy of the charset.
 */
static void nk_console_initials_event_destroyed(nk_console* initials, void* user_data) {
    NK_UNUSED(user_data);
    nk_console_string_set(&((nk_console_initials_data*)initials->data)->charset, NULL, 0);
}

NK_API nk_console* nk_console_initials(nk_console* parent, const char* label, char* buffer, int length, const char* charset) {
    NK_ASSERT(buffer != NULL);
    NK_ASSERT(length > 0);
    if (charset == NULL || charset[0] == '\0') {
        charset = NK_CONSOLE_INITIALS_CHARSET;
    }

    nk_console_initials_data* data = (nk_console_initials_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_initials_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_initials_data));
    data->buffer = buffer;
    data->length = length;
    if (!nk_console_string_set(&data->charset, charset, 0)) {
        NK_CONSOLE_FREE(nk_handle_id(0), data);
        return NULL;
    }
    data->charset_length = nk_strlen(charset);
    nk_console_initials_normalize(data);

    nk_console* initials = nk_console_label(parent, label);
    if (initials == NULL) {
        nk_console_string_set(&data->charset, NULL, 0);
        NK_CONSOLE_FREE(nk_handle_id(0), data);
        return NULL;
    }
    initials->render = nk_console_initials_render;
    initials->type = NK_CONSOLE_INITIALS;
    initials->selectable = nk_true;
    initials->columns = label != NULL ? 2 : 1;
    initials->data = (void*)data;
    nk_console_add_event(initials, NK_CONSOLE_EVENT_DESTROYED, &nk_console_initials_event_destroyed);

    return initials;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_INITIALS_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
