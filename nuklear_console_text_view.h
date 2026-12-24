#ifndef NK_CONSOLE_TEXT_VIEW_H__
#define NK_CONSOLE_TEXT_VIEW_H__

/**
 * Data associated with a Text View Widget.
 */
typedef struct nk_console_text_view_data {
    const char* text; /** The text to display. Not copied, so it must outlive the widget. */
    nk_uint rows_visible; /** The number of lines to display at once. 0 fills the remaining window height. */
    nk_uint scroll_x; /** Horizontal scroll offset of the group. Unused, as the text is wrapped. */
    nk_uint scroll_y; /** Vertical scroll offset, in pixels. */
    nk_uint max_scroll; /** The largest vertical scroll offset, as of the last render. */
} nk_console_text_view_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Creates a fixed-height, scrollable view of a long block of word-wrapped text, like credits, licenses, or changelogs.
 *
 * Newlines in the text start a new line. When focused, Up/Down scroll the text a line at a time, LB/RB (Shift+Up/Down,
 * Page Up/Down) scroll a page at a time, and Home/End jump to the top and bottom. Once the text is scrolled to its top or
 * bottom edge, Up/Down move focus to the previous or next widget, while Left/Right always do. The mouse wheel scrolls
 * the text too.
 *
 * @param parent Where the element should be placed.
 * @param text The text to display. It is not copied, so it must remain valid while the widget uses it.
 * @param rows_visible The number of lines to show at any given time. Pass 0 to fill the remaining window height.
 * @return The new text view widget.
 *
 * @see nk_console_text_view_set_text()
 */
NK_API nk_console* nk_console_text_view(nk_console* parent, const char* text, int rows_visible);

/**
 * Replace the text that is displayed in the Text View, scrolling back to the top.
 *
 * @param text_view The Text View widget.
 * @param text The new text to display. It is not copied, so it must remain valid while the widget uses it.
 */
NK_API void nk_console_text_view_set_text(nk_console* text_view, const char* text);

/**
 * Get the text that is displayed in the Text View.
 *
 * @param text_view The Text View widget.
 * @return The text that is being displayed.
 */
NK_API const char* nk_console_text_view_text(nk_console* text_view);

/**
 * Render a Text View widget.
 *
 * @param widget The Text View widget to render.
 * @return The bounding rectangle used for layout.
 */
NK_API struct nk_rect nk_console_text_view_render(nk_console* widget);

#if defined(__cplusplus)
}
#endif

#endif /* NK_CONSOLE_TEXT_VIEW_H__ */

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_TEXT_VIEW_IMPLEMENTATION_ONCE
#define NK_CONSOLE_TEXT_VIEW_IMPLEMENTATION_ONCE

/**
 * Find where the next wrapped line of a paragraph ends.
 *
 * Breaks at the last space that fits within the width, or mid-word when a single word is wider than the line.
 * At least one glyph is always taken, so the caller always makes progress.
 *
 * @param font The font used to measure the text.
 * @param text The start of the remaining paragraph.
 * @param len The length of the remaining paragraph, in bytes.
 * @param width The available width for the line.
 * @param consumed Receives how many bytes to advance past, including the space that the line was broken at.
 * @return The number of bytes to display on this line.
 */
static int nk_console_text_view_wrap(const struct nk_user_font* font, const char* text, int len, float width, int* consumed) {
    float line_width = 0.0f;
    int last_space = -1;
    int i = 0;
    while (i < len) {
        nk_rune unicode = 0;
        int glyph_len = nk_utf_decode(text + i, &unicode, len - i);
        if (glyph_len <= 0) {
            glyph_len = 1;
        }
        float glyph_width = font->width(font->userdata, font->height, text + i, glyph_len);
        if (i > 0 && line_width + glyph_width > width) {
            // Break at the last space, dropping it, or mid-word when there isn't one.
            if (last_space > 0) {
                *consumed = last_space + 1;
                return last_space;
            }
            break;
        }
        if (text[i] == ' ') {
            last_space = i;
        }
        line_width += glyph_width;
        i += glyph_len;
    }
    *consumed = i;
    return i;
}

/**
 * Move focus to the nearest selectable sibling in the given direction.
 *
 * dir == -1 for the previous sibling, dir == +1 for the next
 */
static void nk_console_text_view_focus_sibling(nk_console* widget, nk_console_top_data* top_data, int dir) {
    if (widget->parent == NULL) {
        return;
    }
    int count = (int)cvector_size(widget->parent->children);
    int idx = nk_console_get_widget_index(widget);
    for (idx += dir; idx >= 0 && idx < count; idx += dir) {
        nk_console* t = widget->parent->children[idx];
        if (nk_console_selectable(t)) {
            nk_console_set_active_widget(t);
            top_data->scroll_to_widget = t;
            break;
        }
    }
}

NK_API const char* nk_console_text_view_text(nk_console* text_view) {
    NK_ASSERT(text_view != NULL);
    NK_ASSERT(text_view->data != NULL);
    NK_ASSERT(text_view->type == NK_CONSOLE_TEXT_VIEW);
    nk_console_text_view_data* data = (nk_console_text_view_data*)text_view->data;
    return data->text;
}

NK_API void nk_console_text_view_set_text(nk_console* text_view, const char* text) {
    NK_ASSERT(text_view != NULL);
    NK_ASSERT(text_view->data != NULL);
    NK_ASSERT(text_view->type == NK_CONSOLE_TEXT_VIEW);
    nk_console_text_view_data* data = (nk_console_text_view_data*)text_view->data;
    data->text = text;
    data->scroll_y = 0;
    data->max_scroll = 0;
}

NK_API struct nk_rect nk_console_text_view_render(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(widget->data != NULL);
    NK_ASSERT(widget->type == NK_CONSOLE_TEXT_VIEW);
    nk_console_text_view_data* data = (nk_console_text_view_data*)widget->data;

    nk_console* top = nk_console_get_top(widget);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    struct nk_context* ctx = top->ctx;
    const struct nk_user_font* font = ctx->style.font;

    // Each line is a row of the font's height, rounded up to a whole pixel so the scroll offsets stay integral.
    float line_height = (float)(int)(font->height + ctx->style.text.padding.y * 2.0f + 0.9999f);
    float line_stride = line_height + (float)(int)ctx->style.window.spacing.y;
    nk_uint line_step = (nk_uint)line_stride;

    // The group's border, top padding and the room for its horizontal scrollbar surround the lines.
    float frame_height = ctx->style.window.group_border * 2.0f + ctx->style.window.group_padding.y + ctx->style.window.scrollbar_size.y;

    // Determine how many lines to show and the overall box height.
    nk_uint rows_visible = data->rows_visible;
    if (rows_visible == 0) {
        // Calling nk_layout_widget_bounds() before this widget lays out its own row reports the previous row, so this
        // widget's real top is peek.y + peek.h. See nk_console_list_view_render().
        struct nk_rect peek = nk_layout_widget_bounds(ctx);
        struct nk_rect content = nk_window_get_content_region(ctx);
        float remaining = (content.y + content.h) - (peek.y + peek.h) - ctx->style.window.padding.y - frame_height;
        int fit = (int)(remaining / line_stride);
        rows_visible = fit < 1 ? (nk_uint)1 : (nk_uint)fit;
    }
    float box_height = line_stride * (float)rows_visible + frame_height;

    // Selectable text is dimmed while it isn't focused, like a selectable label.
    nk_bool is_active = nk_console_is_active_widget(widget);
    nk_bool dimmed = widget->disabled || !is_active;
    if (dimmed) {
        nk_widget_disable_begin(ctx);
    }

    nk_layout_row_dynamic(ctx, box_height, 1);
    struct nk_rect widget_bounds = nk_layout_widget_bounds(ctx);

    if (nk_group_scrolled_offset_begin(ctx, &data->scroll_x, &data->scroll_y, "", NK_WINDOW_BORDER)) {
        nk_layout_row_dynamic(ctx, line_height, 1);

        // nk_text() pads the text on both sides.
        float wrap_width = nk_layout_widget_bounds(ctx).w - ctx->style.text.padding.x * 2.0f;

        const char* text = data->text != NULL ? data->text : "";
        while (*text != '\0') {
            // Each newline starts a new paragraph, ignoring the carriage return of a CRLF.
            int paragraph_len = 0;
            while (text[paragraph_len] != '\0' && text[paragraph_len] != '\n') {
                paragraph_len++;
            }
            const char* next = text[paragraph_len] == '\n' ? text + paragraph_len + 1 : text + paragraph_len;
            if (paragraph_len > 0 && text[paragraph_len - 1] == '\r') {
                paragraph_len--;
            }

            if (paragraph_len == 0) {
                nk_spacing(ctx, 1);
            }
            while (paragraph_len > 0) {
                int consumed = 0;
                int line_len = nk_console_text_view_wrap(font, text, paragraph_len, wrap_width, &consumed);
                nk_text(ctx, text, line_len, NK_TEXT_LEFT);
                text += consumed;
                paragraph_len -= consumed;
            }
            text = next;
        }

        // Mirror nk_panel_end()'s scroll target to know how far the text can scroll.
        struct nk_panel* layout = ctx->current->layout;
        float content_height = (float)(int)(layout->at_y + layout->row.height - layout->bounds.y);
        float max_scroll = content_height - layout->bounds.h;
        data->max_scroll = max_scroll > 0.0f ? (nk_uint)max_scroll : 0;

        nk_group_scrolled_end(ctx);
    }

    if (dimmed) {
        nk_widget_disable_end(ctx);
    }

    if (data->scroll_y > data->max_scroll) {
        data->scroll_y = data->max_scroll;
    }

    // Handle keyboard/gamepad navigation.
    if (is_active && !top_data->input_processed) {
        // Hold-to-accelerate timers - mirrors nk_console_check_up_down.
        nk_bool up_held = nk_console_button_down(top, NK_GAMEPAD_BUTTON_UP);
        nk_bool down_held = nk_console_button_down(top, NK_GAMEPAD_BUTTON_DOWN);
        nk_bool repeat_fire = nk_false;
        if (up_held || down_held) {
            if (ctx->delta_time_seconds > 0) {
                top_data->up_down_hold_timer += ctx->delta_time_seconds;
                top_data->up_down_repeat_timer += ctx->delta_time_seconds;
                float interval = NK_MAX(0.045f, 0.5f - top_data->up_down_hold_timer * 0.125f);
                if (top_data->up_down_repeat_timer >= interval) {
                    repeat_fire = nk_true;
                    top_data->up_down_repeat_timer -= interval;
                }
            }
        }
        else {
            top_data->up_down_hold_timer = 0;
            top_data->up_down_repeat_timer = 0;
        }

        // A page keeps one line of the previous page in view.
        nk_uint page_step = rows_visible > 1 ? (rows_visible - 1) * line_step : line_step;
        nk_bool up_pushed = nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_UP) || (up_held && repeat_fire);
        nk_bool down_pushed = nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_DOWN) || (down_held && repeat_fire);
        nk_bool page_up = nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LB) || nk_input_is_key_pressed(&ctx->input, NK_KEY_SCROLL_UP);
        nk_bool page_down = nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RB) || nk_input_is_key_pressed(&ctx->input, NK_KEY_SCROLL_DOWN);

        // LB/RB page through the text, so only Ctrl+Tab/Ctrl+Shift+Tab switch tabs or windows.
        if (nk_console_switch(widget, nk_console_tab_key_direction(top))) {
            top_data->input_processed = nk_true;
        }
        else if (page_up && data->scroll_y > 0) {
            data->scroll_y = data->scroll_y > page_step ? data->scroll_y - page_step : 0;
            top_data->input_processed = nk_true;
        }
        else if (page_down && data->scroll_y < data->max_scroll) {
            data->scroll_y = NK_MIN(data->max_scroll, data->scroll_y + page_step);
            top_data->input_processed = nk_true;
        }
        else if (nk_input_is_key_pressed(&ctx->input, NK_KEY_TEXT_START)) {
            data->scroll_y = 0;
            top_data->input_processed = nk_true;
        }
        else if (nk_input_is_key_pressed(&ctx->input, NK_KEY_TEXT_END)) {
            data->scroll_y = data->max_scroll;
            top_data->input_processed = nk_true;
        }
        else if (up_pushed && !page_up) {
            if (data->scroll_y > 0) {
                data->scroll_y = data->scroll_y > line_step ? data->scroll_y - line_step : 0;
            }
            else {
                // At the top: move focus to the previous sibling widget.
                nk_console_text_view_focus_sibling(widget, top_data, -1);
            }
            top_data->input_processed = nk_true;
        }
        else if (down_pushed && !page_down) {
            if (data->scroll_y < data->max_scroll) {
                data->scroll_y = NK_MIN(data->max_scroll, data->scroll_y + line_step);
            }
            else {
                // At the bottom: move focus to the next sibling widget.
                nk_console_text_view_focus_sibling(widget, top_data, +1);
            }
            top_data->input_processed = nk_true;
        }
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LEFT)) {
            // Move focus to the previous sibling widget.
            nk_console_text_view_focus_sibling(widget, top_data, -1);
            top_data->input_processed = nk_true;
        }
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RIGHT)) {
            // Move focus to the next sibling widget.
            nk_console_text_view_focus_sibling(widget, top_data, +1);
            top_data->input_processed = nk_true;
        }
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_A) && !widget->disabled) {
            nk_console_trigger_event(widget, NK_CONSOLE_EVENT_CLICKED);
            top_data->input_processed = nk_true;
        }
        else if (!up_held && !down_held) {
            // Back, and paging past the edges, behave like any other widget.
            nk_console_check_up_down(widget);
        }
    }

    if (is_active) {
        nk_console_check_tooltip(widget);
    }

    return widget_bounds;
}

NK_API nk_console* nk_console_text_view(nk_console* parent, const char* text, int rows_visible) {
    NK_ASSERT(parent != NULL);

    nk_console_text_view_data* data = (nk_console_text_view_data*)nk_console_malloc(nk_handle_ptr(NULL), NULL, sizeof(nk_console_text_view_data));
    if (data == NULL) {
        return NULL;
    }
    nk_zero(data, sizeof(nk_console_text_view_data));
    data->text = text;
    data->rows_visible = rows_visible < 0 ? (nk_uint)10 : (nk_uint)rows_visible;

    nk_console* widget = nk_console_label(parent, NULL);
    if (widget == NULL) {
        NK_CONSOLE_FREE(nk_handle_id(0), data);
        return NULL;
    }

    widget->selectable = nk_true;
    widget->type = NK_CONSOLE_TEXT_VIEW;
    widget->render = &nk_console_text_view_render;
    widget->data = data;

    return widget;
}

#endif /* NK_CONSOLE_TEXT_VIEW_IMPLEMENTATION_ONCE */
#endif /* NK_CONSOLE_IMPLEMENTATION && !NK_CONSOLE_HEADER_ONLY */
