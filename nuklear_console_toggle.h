#ifndef NK_CONSOLE_TOGGLE_H__
#define NK_CONSOLE_TOGGLE_H__

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add an on/off toggle switch bound to @p active.
 *
 * Behaves like nk_console_checkbox(), but is drawn as a pill-shaped switch with a sliding knob to the
 * right of the label. A toggles the value, left turns it off, and right turns it on.
 *
 * @param parent The parent widget.
 * @param label The text shown to the left of the switch.
 * @param active The value to toggle.
 * @return The new toggle widget, or NULL on allocation failure.
 */
NK_API nk_console* nk_console_toggle(nk_console* parent, const char* label, nk_bool* active);

/**
 * Draw a pill-shaped switch with a sliding knob, in place of nk_checkbox_label().
 *
 * @param focused Whether to draw the switch as focused.
 * @return nk_true when the switch was clicked, changing @p active.
 */
NK_API nk_bool nk_console_toggle_switch(struct nk_context* ctx, const char* label, nk_bool* active, nk_bool focused);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_TOGGLE_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_TOGGLE_IMPLEMENTATION_ONCE
#define NK_CONSOLE_TOGGLE_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Get the colour of a style item, or @p fallback when the item is an image.
 */
static struct nk_color nk_console_toggle_item_color(const struct nk_style_item* item, struct nk_color fallback) {
    return item->type == NK_STYLE_ITEM_COLOR ? item->data.color : fallback;
}

/**
 * Get how much two colours differ.
 */
static int nk_console_toggle_contrast(struct nk_color a, struct nk_color b) {
    return NK_ABS((int)a.r - (int)b.r) + NK_ABS((int)a.g - (int)b.g) + NK_ABS((int)a.b - (int)b.b);
}

NK_API nk_bool nk_console_toggle_switch(struct nk_context* ctx, const char* label, nk_bool* active, nk_bool focused) {
    struct nk_rect bounds;
    enum nk_widget_layout_states state = nk_widget(&bounds, ctx);
    if (state == NK_WIDGET_INVALID) {
        return nk_false;
    }

    // Like nk_checkbox_label(), the click must also start on the switch, so that dragging to scroll leaves it alone.
    nk_bool clicked = state == NK_WIDGET_VALID && nk_input_is_mouse_released(&ctx->input, NK_BUTTON_LEFT) && nk_input_has_mouse_click_in_button_rect(&ctx->input, NK_BUTTON_LEFT, bounds);
    if (clicked) {
        *active = !*active;
    }

    // Pick the colours from the checkbox style, so themes apply. The normal background is already the focused one.
    const struct nk_style_toggle* style = &ctx->style.checkbox;
    const struct nk_user_font* font = ctx->style.font;
    struct nk_color background_color = nk_rgb_factor(nk_console_toggle_item_color(&style->normal, style->border_color), style->color_factor);
    struct nk_color cursor_color = nk_rgb_factor(nk_console_toggle_item_color(focused ? &style->cursor_hover : &style->cursor_normal, style->border_color), style->color_factor);
    struct nk_color border_color = nk_rgb_factor(style->border_color, style->color_factor);

    // Fill the switch with whichever colour stands out the most when it's on, as the cursor may be darker than its background.
    struct nk_color window_color = nk_console_toggle_item_color(&ctx->style.window.fixed_background, ctx->style.window.background);
    if (nk_console_toggle_contrast(background_color, window_color) > nk_console_toggle_contrast(cursor_color, window_color)) {
        struct nk_color swap = background_color;
        background_color = cursor_color;
        cursor_color = swap;
    }
    struct nk_color text_color = nk_rgb_factor(focused ? style->text_hover : style->text_normal, style->color_factor);

    // The switch is twice as wide as it is tall, aligned to the right.
    float height = NK_MIN(font->height, bounds.h);
    float width = NK_MIN(height * 2.0f, bounds.w);
    struct nk_rect track = nk_rect(bounds.x + bounds.w - width, bounds.y + (bounds.h - height) / 2.0f, width, height);

    // Label on the left.
    struct nk_command_buffer* canvas = nk_window_get_canvas(ctx);
    if (label != NULL) {
        struct nk_rect label_bounds = nk_rect(bounds.x, bounds.y + (bounds.h - font->height) / 2.0f, NK_MAX(0.0f, track.x - bounds.x - style->spacing * 2), font->height);
        nk_draw_text(canvas, label_bounds, label, nk_strlen(label), font, style->text_background, text_color);
    }

    // Track: a bordered pill, filled when on, or only outlined when off.
    nk_fill_rect(canvas, track, track.h / 2.0f, border_color);
    struct nk_rect inner = nk_rect(track.x + style->border, track.y + style->border, track.w - style->border * 2, track.h - style->border * 2);
    nk_fill_rect(canvas, inner, inner.h / 2.0f, cursor_color);
    if (!*active) {
        nk_fill_rect(canvas, nk_rect(inner.x + 1, inner.y + 1, inner.w - 2, inner.h - 2), inner.h / 2.0f - 1, background_color);
    }

    // Knob: a circle that slides to the right when on.
    float inset = style->padding.y;
    float knob_size = NK_MAX(0.0f, inner.h - inset * 2);
    float knob_x = *active ? inner.x + inner.w - inset - knob_size : inner.x + inset;
    nk_fill_circle(canvas, nk_rect(knob_x, inner.y + inset, knob_size, knob_size), *active ? background_color : cursor_color);

    return clicked;
}

NK_API nk_console* nk_console_toggle(nk_console* parent, const char* label, nk_bool* active) {
    nk_console* toggle = nk_console_checkbox(parent, label, active);
    if (toggle != NULL) {
        toggle->type = NK_CONSOLE_TOGGLE;
    }
    return toggle;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_TOGGLE_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
