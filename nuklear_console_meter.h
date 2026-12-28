#ifndef NK_CONSOLE_METER_H__
#define NK_CONSOLE_METER_H__

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add a segmented meter widget, like a volume bar, stepped one segment at a time with left/right.
 *
 * This is a progress bar split into @p segments. Clicking a segment sets the value to it, and dragging left past the
 * first segment sets it to 0. Set the widget's `selectable` to nk_false for a read-only meter, like a health bar.
 *
 * @param parent The parent widget.
 * @param label The label displayed next to the meter, or NULL for none.
 * @param current Pointer to the value, from 0 to @p segments. Clamped to that range.
 * @param segments The number of segments.
 * @return The new widget.
 *
 * @see nk_console_progress()
 */
NK_API nk_console* nk_console_meter(nk_console* parent, const char* label, nk_size* current, nk_size segments);

/**
 * Draw a segmented bar, in place of nk_progress().
 *
 * @return nk_true when the mouse changed the value.
 */
NK_API nk_bool nk_console_meter_bar(struct nk_context* ctx, nk_size* current, nk_size segments, nk_bool modifiable);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_METER_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_METER_IMPLEMENTATION_ONCE
#define NK_CONSOLE_METER_IMPLEMENTATION_ONCE

#ifndef NK_CONSOLE_METER_GAP
/**
 * The gap in pixels between each segment of a meter widget.
 */
#define NK_CONSOLE_METER_GAP 2.0f
#endif

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Get the color of a style item, or the fallback when the style item isn't a plain color.
 */
static struct nk_color nk_console_meter_color(const struct nk_style_item* item, struct nk_color fallback) {
    return item->type == NK_STYLE_ITEM_COLOR ? item->data.color : fallback;
}

NK_API nk_bool nk_console_meter_bar(struct nk_context* ctx, nk_size* current, nk_size segments, nk_bool modifiable) {
    struct nk_rect bounds;
    enum nk_widget_layout_states state = nk_widget(&bounds, ctx);
    if (state == NK_WIDGET_INVALID) {
        return nk_false;
    }

    // Clicking a segment, or dragging from one, sets the value to the segment under the mouse.
    nk_size value = NK_MIN(*current, segments);
    const struct nk_input* in = &ctx->input;
    if (modifiable && state != NK_WIDGET_DISABLED && (ctx->current->layout->flags & NK_WINDOW_ROM) == 0 && nk_input_has_mouse_click_down_in_rect(in, NK_BUTTON_LEFT, bounds, nk_true)) {
        float offset = in->mouse.pos.x - bounds.x;
        value = offset < 0 ? 0 : (nk_size)(offset * (float)segments / bounds.w) + 1;
        value = NK_MIN(value, segments);
    }
    nk_bool changed = value != *current;
    *current = value;

    // Pick the segment colors from the progress style, so themes apply.
    const struct nk_style_progress* style = &ctx->style.progress;
    struct nk_color filled = nk_rgb_factor(nk_console_meter_color(&style->cursor_normal, ctx->style.slider.bar_filled), style->color_factor);

    // The empty segments aren't dimmed when disabled, as they could end up standing out more than the filled ones.
    struct nk_color empty = nk_console_meter_color(&style->normal, ctx->style.slider.bar_normal);

    // Fit the segments with a small gap between each of them, dropping the gap when they get too thin.
    float gap = bounds.w / (float)segments > NK_CONSOLE_METER_GAP + 1.0f ? NK_CONSOLE_METER_GAP : 0.0f;
    float width = (bounds.w + gap) / (float)segments;
    float padding = bounds.h > style->padding.y * 2.0f ? style->padding.y : 0.0f;
    struct nk_command_buffer* canvas = nk_window_get_canvas(ctx);
    for (nk_size i = 0; i < segments; i++) {
        struct nk_rect segment = nk_rect(bounds.x + width * (float)i, bounds.y + padding, width - gap, bounds.h - padding * 2.0f);
        nk_fill_rect(canvas, segment, style->cursor_rounding, i < value ? filled : empty);
    }

    return changed;
}

NK_API nk_console* nk_console_meter(nk_console* parent, const char* label, nk_size* current, nk_size segments) {
    nk_console* meter = nk_console_progress(parent, label, current, segments);
    if (meter != NULL) {
        meter->type = NK_CONSOLE_METER;
    }
    return meter;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_METER_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
