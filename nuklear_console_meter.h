#ifndef NK_CONSOLE_METER_H__
#define NK_CONSOLE_METER_H__

/**
 * Data for Meter widgets.
 */
typedef struct nk_console_meter_data {
    int* value; /** Pointer to the value, from 0 to segments. */
    int segments; /** The number of segments in the meter. */
    nk_bool readonly; /** When true, the meter only displays the value and can't be focused or changed. */
    nk_bool dragging; /** True while the mouse is held down after being pressed on the segments. */
} nk_console_meter_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add a segmented meter widget, like a volume bar, stepped one segment at a time with left/right.
 *
 * Clicking a segment sets the value to it, and dragging left past the first segment sets it to 0.
 *
 * @param parent The parent widget.
 * @param label The label displayed next to the meter, or NULL for none.
 * @param value Pointer to the value, from 0 to @p segments. Clamped to that range.
 * @param segments The number of segments. Values below 1 are treated as 1.
 * @return The new widget.
 */
NK_API nk_console* nk_console_meter(nk_console* parent, const char* label, int* value, int segments);

/**
 * Set whether the meter is read-only, only displaying its value, like a health bar.
 *
 * A read-only meter can't be focused or changed by the user.
 *
 * @param meter The meter widget.
 * @param readonly nk_true to make the meter read-only, nk_false to make it editable.
 */
NK_API void nk_console_meter_set_readonly(nk_console* meter, nk_bool readonly);

/**
 * Render the meter widget.
 *
 * @return The bounding rect.
 */
NK_API struct nk_rect nk_console_meter_render(nk_console* console);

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

/**
 * Set the meter's value, triggering the change event only when it actually changes.
 */
static void nk_console_meter_set_value(nk_console* console, nk_console_meter_data* data, int value) {
    value = NK_CLAMP(0, value, data->segments);
    if (*data->value != value) {
        *data->value = value;
        nk_console_trigger_event(console, NK_CONSOLE_EVENT_CHANGED);
    }
}

NK_API struct nk_rect nk_console_meter_render(nk_console* console) {
    nk_console_meter_data* data = (nk_console_meter_data*)console->data;
    NK_ASSERT(data != NULL);
    if (data->value == NULL) {
        return nk_rect(0, 0, 0, 0);
    }

    nk_console_layout_widget(console);

    nk_console* top = nk_console_get_top(console);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    nk_bool editable = !console->disabled && !data->readonly;

    // Allow changing the value one segment at a time with left/right.
    nk_bool active = nk_false;
    if (editable && nk_console_is_active_widget(console) && !top_data->input_processed) {
        if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LEFT)) {
            nk_console_meter_set_value(console, data, *data->value - 1);
            active = nk_true;
            top_data->input_processed = nk_true;
        }
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RIGHT)) {
            nk_console_meter_set_value(console, data, *data->value + 1);
            active = nk_true;
            top_data->input_processed = nk_true;
        }
    }

    // Display the label
    if (console->label != NULL && nk_strlen(console->label) > 0) {
        if (!nk_console_is_active_widget(console)) {
            nk_widget_disable_begin(console->ctx);
        }
        nk_label(console->ctx, console->label, NK_TEXT_LEFT);
        if (!nk_console_is_active_widget(console)) {
            nk_widget_disable_end(console->ctx);
        }
    }

    struct nk_rect widget_bounds = nk_layout_widget_bounds(console->ctx);

    if (console->disabled) {
        nk_widget_disable_begin(console->ctx);
    }

    struct nk_rect bounds;
    enum nk_widget_layout_states state = nk_widget(&bounds, console->ctx);
    if (state != NK_WIDGET_INVALID) {
        // Clicking or dragging across the segments sets the value to the segment under the mouse.
        struct nk_input* in = &console->ctx->input;
        if (!editable || !nk_input_is_mouse_down(in, NK_BUTTON_LEFT)) {
            data->dragging = nk_false;
        }
        else if (nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT)) {
            // Only start dragging when the press lands on the segments, so the drag can then leave them.
            data->dragging = state == NK_WIDGET_VALID && nk_input_has_mouse_click_down_in_rect(in, NK_BUTTON_LEFT, bounds, nk_true);
        }
        if (data->dragging) {
            // Keep the window from drag scrolling while adjusting the meter.
            top_data->drag_scroll_initiated = nk_false;
            if (!nk_console_is_active_widget(console)) {
                nk_console_set_active_widget(console);
            }
            float offset = in->mouse.pos.x - bounds.x;
            int value = offset < 0 ? 0 : (int)(offset * (float)data->segments / bounds.w) + 1;
            nk_console_meter_set_value(console, data, value);
            active = nk_true;
            top_data->input_processed = nk_true;
        }

        // Pick the segment colors from the progress style, so themes apply.
        const struct nk_style_progress* style = &console->ctx->style.progress;
        struct nk_color filled;
        struct nk_color empty;
        if (active) {
            filled = nk_console_meter_color(&style->cursor_active, console->ctx->style.slider.bar_filled);
            empty = nk_console_meter_color(&style->active, console->ctx->style.slider.bar_active);
        }
        else if (nk_console_is_active_widget(console)) {
            filled = nk_console_meter_color(&style->cursor_hover, console->ctx->style.slider.bar_filled);
            empty = nk_console_meter_color(&style->hover, console->ctx->style.slider.bar_hover);
        }
        else {
            filled = nk_console_meter_color(&style->cursor_normal, console->ctx->style.slider.bar_filled);
            empty = nk_console_meter_color(&style->normal, console->ctx->style.slider.bar_normal);
        }
        filled = nk_rgb_factor(filled, style->color_factor);
        empty = nk_rgb_factor(empty, style->color_factor);

        // Fit the segments with a small gap between each of them, dropping the gap when they get too thin.
        struct nk_rect segment = nk_rect(bounds.x, bounds.y + style->padding.y, 0, bounds.h - style->padding.y * 2.0f);
        if (segment.h < 1.0f) {
            segment.y = bounds.y;
            segment.h = bounds.h;
        }
        float gap = NK_CONSOLE_METER_GAP;
        segment.w = (bounds.w - gap * (float)(data->segments - 1)) / (float)data->segments;
        if (segment.w < 1.0f) {
            gap = 0.0f;
            segment.w = bounds.w / (float)data->segments;
        }

        // Draw the segments.
        struct nk_command_buffer* canvas = nk_window_get_canvas(console->ctx);
        for (int i = 0; i < data->segments; i++) {
            nk_fill_rect(canvas, segment, style->cursor_rounding, i < *data->value ? filled : empty);
            segment.x += segment.w + gap;
        }
    }

    if (console->disabled) {
        nk_widget_disable_end(console->ctx);
    }

    // Allow switching up/down in widgets
    if (nk_console_is_active_widget(console)) {
        nk_console_check_up_down(console);
        nk_console_check_tooltip(console);
    }

    return widget_bounds;
}

NK_API nk_console* nk_console_meter(nk_console* parent, const char* label, int* value, int segments) {
    // Create the meter data.
    nk_console_meter_data* data = (nk_console_meter_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_meter_data));
    if (data == NULL) {
        return NULL;
    }
    nk_zero(data, sizeof(nk_console_meter_data));
    data->value = value;
    data->segments = segments < 1 ? 1 : segments;

    nk_console* meter = nk_console_label(parent, label);
    if (meter == NULL) {
        NK_CONSOLE_FREE(nk_handle_id(0), data);
        return NULL;
    }
    meter->render = &nk_console_meter_render;
    meter->type = NK_CONSOLE_METER;
    meter->selectable = nk_true;
    meter->data = (void*)data;
    meter->columns = label != NULL ? 2 : 1;

    if (value != NULL) {
        *value = NK_CLAMP(0, *value, data->segments);
    }

    return meter;
}

NK_API void nk_console_meter_set_readonly(nk_console* meter, nk_bool readonly) {
    NK_ASSERT(meter != NULL);
    NK_ASSERT(meter->data != NULL);
    nk_console_meter_data* data = (nk_console_meter_data*)meter->data;
    data->readonly = readonly;
    meter->selectable = !readonly;

    // A row only knows about the children that were selectable when it ended.
    if (meter->selectable && meter->parent != NULL && meter->parent->type == NK_CONSOLE_ROW) {
        meter->parent->selectable = nk_true;
    }
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_METER_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
