#ifndef NK_CONSOLE_RANGE_H__
#define NK_CONSOLE_RANGE_H__

/**
 * Data for Range widgets: a slider with a low and a high handle.
 */
typedef struct nk_console_range_data {
    double min; /** The minimum value. Bounds are doubles, so that every integer and float is represented exactly. */
    double max; /** The maximum value. */
    double step; /** How much each step should move a handle. */
    int* low_int; /** Pointer to the low value, for integer ranges. */
    int* high_int; /** Pointer to the high value, for integer ranges. */
    float* low_float; /** Pointer to the low value, for float ranges. */
    float* high_float; /** Pointer to the high value, for float ranges. */
    nk_bool high_active; /** Whether the high handle is the one being adjusted, rather than the low handle. */
    nk_bool dragging; /** Whether a handle is being dragged with the mouse. */
} nk_console_range_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add an integer range slider, with a low and a high handle that cannot cross.
 *
 * A toggles which handle is adjusted, and left/right move it by @p step. Dragging with the mouse moves the nearer handle.
 *
 * @param parent The parent widget.
 * @param label The label to display, or NULL for none.
 * @param min The minimum value.
 * @param low Pointer to the low value, clamped between @p min and @p high.
 * @param high Pointer to the high value, clamped between @p low and @p max.
 * @param max The maximum value.
 * @param step How much each step moves a handle.
 *
 * @return The new widget.
 */
NK_API nk_console* nk_console_range_int(nk_console* parent, const char* label, int min, int* low, int* high, int max, int step);

/**
 * Add a float range slider, with a low and a high handle that cannot cross.
 *
 * A toggles which handle is adjusted, and left/right move it by @p step. Dragging with the mouse moves the nearer handle.
 *
 * @param parent The parent widget.
 * @param label The label to display, or NULL for none.
 * @param min The minimum value.
 * @param low Pointer to the low value, clamped between @p min and @p high.
 * @param high Pointer to the high value, clamped between @p low and @p max.
 * @param max The maximum value.
 * @param step How much each step moves a handle.
 *
 * @return The new widget.
 */
NK_API nk_console* nk_console_range_float(nk_console* parent, const char* label, float min, float* low, float* high, float max, float step);

/**
 * Render the range widget.
 *
 * @param console The range widget.
 *
 * @return The bounding rect.
 */
NK_API struct nk_rect nk_console_range_render(nk_console* console);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_RANGE_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_RANGE_IMPLEMENTATION_ONCE
#define NK_CONSOLE_RANGE_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Get the given handle's value.
 */
static double nk_console_range_get(nk_console_range_data* data, nk_bool high) {
    if (data->low_int != NULL) {
        return (double)(high ? *data->high_int : *data->low_int);
    }
    return (double)(high ? *data->high_float : *data->low_float);
}

/**
 * Set the active handle's value, keeping it within the bounds and from crossing the other handle.
 */
static void nk_console_range_set(nk_console* console, double value) {
    nk_console_range_data* data = (nk_console_range_data*)console->data;
    nk_bool high = data->high_active;
    double previous = nk_console_range_get(data, high);
    double lower = high ? nk_console_range_get(data, nk_false) : data->min;
    double upper = high ? data->max : nk_console_range_get(data, nk_true);
    value = NK_CLAMP(lower, value, upper);
    if (data->low_int != NULL) {
        *(high ? data->high_int : data->low_int) = (int)(value < 0 ? value - 0.5 : value + 0.5);
    }
    else {
        *(high ? data->high_float : data->low_float) = (float)value;
    }
    if (nk_console_range_get(data, high) != previous) {
        nk_console_trigger_event(console, NK_CONSOLE_EVENT_CHANGED);
    }
}

/**
 * Keep both values within the bounds and in order, as the user may change them at any time.
 */
static void nk_console_range_clamp(nk_console_range_data* data) {
    if (data->low_int != NULL) {
        *data->low_int = NK_CLAMP((int)data->min, *data->low_int, (int)data->max);
        *data->high_int = NK_CLAMP(*data->low_int, *data->high_int, (int)data->max);
    }
    else {
        *data->low_float = NK_CLAMP((float)data->min, *data->low_float, (float)data->max);
        *data->high_float = NK_CLAMP(*data->low_float, *data->high_float, (float)data->max);
    }
}

/**
 * Get where the given handle sits along the bar.
 */
static float nk_console_range_handle_x(nk_console_range_data* data, struct nk_rect bar, nk_bool high) {
    double range = data->max - data->min;
    return range > 0 ? bar.x + (float)((nk_console_range_get(data, high) - data->min) / range) * bar.w : bar.x;
}

/**
 * Draw a range handle, centered on the given point.
 */
static void nk_console_range_draw_handle(struct nk_command_buffer* out, const struct nk_style_slider* style, const struct nk_style_item* cursor, struct nk_vec2 center, float scale) {
    struct nk_rect handle;
    handle.w = style->cursor_size.x * scale;
    handle.h = style->cursor_size.y * scale;
    handle.x = center.x - handle.w * 0.5f;
    handle.y = center.y - handle.h * 0.5f;
    if (cursor->type == NK_STYLE_ITEM_IMAGE) {
        nk_draw_image(out, handle, &cursor->data.image, nk_rgb_factor(nk_white, style->color_factor));
    }
    else if (cursor->type == NK_STYLE_ITEM_NINE_SLICE) {
        nk_draw_nine_slice(out, handle, &cursor->data.slice, nk_rgb_factor(nk_white, style->color_factor));
    }
    else {
        nk_fill_circle(out, handle, nk_rgb_factor(cursor->data.color, style->color_factor));
    }
}

NK_API struct nk_rect nk_console_range_render(nk_console* console) {
    nk_console_range_data* data = (nk_console_range_data*)console->data;
    NK_ASSERT(data != NULL);

    if (data->low_int == NULL && data->low_float == NULL) {
        return nk_rect(0, 0, 0, 0);
    }
    nk_console_range_clamp(data);

    nk_console_layout_widget(console);

    nk_console* top = nk_console_get_top(console);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    nk_bool active = nk_console_is_active_widget(console);

    // A toggles the handle, and left/right move it.
    if (!console->disabled && active && !top_data->input_processed) {
        if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_A)) {
            data->high_active = !data->high_active;
            top_data->input_processed = nk_true;
        }
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LEFT)) {
            nk_console_range_set(console, nk_console_range_get(data, data->high_active) - data->step);
            top_data->input_processed = nk_true;
        }
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RIGHT)) {
            nk_console_range_set(console, nk_console_range_get(data, data->high_active) + data->step);
            top_data->input_processed = nk_true;
        }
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

    struct nk_rect bounds;
    enum nk_widget_layout_states state = nk_widget(&bounds, console->ctx);
    if (state != NK_WIDGET_INVALID) {
        const struct nk_style_slider* style = &console->ctx->style.slider;
        struct nk_input* in = &console->ctx->input;

        // The bar runs within the padding, with the handles centered on its values.
        struct nk_rect bar;
        bar.x = bounds.x + style->padding.x;
        bar.w = NK_MAX(bounds.w - 2 * style->padding.x, 1.0f);
        bar.h = style->bar_height;
        bar.y = bounds.y + bounds.h * 0.5f - bar.h * 0.5f;

        // Dragging with the mouse moves the nearer handle. Unfocused windows are read-only.
        if (state != NK_WIDGET_DISABLED && !console->disabled && (console->ctx->current->layout->flags & NK_WINDOW_ROM) == 0) {
            // Start dragging when pressed on the widget, then keep dragging even when the mouse leaves it.
            if (state == NK_WIDGET_VALID && nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT) && nk_input_has_mouse_click_down_in_rect(in, NK_BUTTON_LEFT, bounds, nk_true)) {
                float low_distance = NK_ABS(in->mouse.pos.x - nk_console_range_handle_x(data, bar, nk_false));
                float high_x = nk_console_range_handle_x(data, bar, nk_true);
                float high_distance = NK_ABS(in->mouse.pos.x - high_x);
                if (low_distance == high_distance) {
                    // The handles overlap, so pick the one in the direction of the click.
                    data->high_active = in->mouse.pos.x > high_x;
                }
                else {
                    data->high_active = high_distance < low_distance;
                }
                data->dragging = nk_true;

                // Keep the window from drag scrolling while a handle is dragged.
                top_data->drag_scroll_initiated = nk_false;
                if (nk_console_selectable(console)) {
                    nk_console_set_active_widget(console);
                }
            }
            if (data->dragging && nk_input_is_mouse_down(in, NK_BUTTON_LEFT)) {
                double value = (double)NK_CLAMP(0.0f, (in->mouse.pos.x - bar.x) / bar.w, 1.0f) * (data->max - data->min);
                if (data->step > 0 && value / data->step < 1e15) {
                    value = (double)(long long)(value / data->step + 0.5) * data->step;
                }
                nk_console_range_set(console, data->min + value);
                top_data->input_processed = nk_true;
            }
        }
        if (!nk_input_is_mouse_down(in, NK_BUTTON_LEFT)) {
            data->dragging = nk_false;
        }

        // Find where the handles sit, after any changes.
        active = nk_console_is_active_widget(console);
        float low_x = nk_console_range_handle_x(data, bar, nk_false);
        float high_x = nk_console_range_handle_x(data, bar, nk_true);

        // Draw with the slider style, so themes apply.
        struct nk_command_buffer* out = nk_window_get_canvas(console->ctx);
        if (style->draw_begin) {
            style->draw_begin(out, style->userdata);
        }

        const struct nk_style_item* background = active ? &style->hover : &style->normal;
        if (background->type == NK_STYLE_ITEM_IMAGE) {
            nk_draw_image(out, bounds, &background->data.image, nk_rgb_factor(nk_white, style->color_factor));
        }
        else if (background->type == NK_STYLE_ITEM_NINE_SLICE) {
            nk_draw_nine_slice(out, bounds, &background->data.slice, nk_rgb_factor(nk_white, style->color_factor));
        }
        else {
            nk_fill_rect(out, bounds, style->rounding, nk_rgb_factor(background->data.color, style->color_factor));
            nk_stroke_rect(out, bounds, style->rounding, style->border, nk_rgb_factor(style->border_color, style->color_factor));
        }

        // The bar, filled between the two handles.
        struct nk_rect fill = nk_rect(low_x, bar.y, high_x - low_x, bar.h);
        nk_fill_rect(out, bar, style->rounding, nk_rgb_factor(active ? style->bar_hover : style->bar_normal, style->color_factor));
        nk_fill_rect(out, fill, style->rounding, nk_rgb_factor(style->bar_filled, style->color_factor));

        // The handles, with the one being adjusted drawn last, larger and in the active cursor style.
        float center_y = bar.y + bar.h * 0.5f;
        const struct nk_style_item* idle_cursor = active ? &style->cursor_hover : &style->cursor_normal;
        const struct nk_style_item* active_cursor = active ? &style->cursor_active : &style->cursor_normal;
        float active_scale = active ? 1.25f : 1.0f;
        if (data->high_active) {
            nk_console_range_draw_handle(out, style, idle_cursor, nk_vec2(low_x, center_y), 1.0f);
            nk_console_range_draw_handle(out, style, active_cursor, nk_vec2(high_x, center_y), active_scale);
        }
        else {
            nk_console_range_draw_handle(out, style, idle_cursor, nk_vec2(high_x, center_y), 1.0f);
            nk_console_range_draw_handle(out, style, active_cursor, nk_vec2(low_x, center_y), active_scale);
        }

        if (style->draw_end) {
            style->draw_end(out, style->userdata);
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

/**
 * Create a range widget, without any values to adjust yet.
 */
static nk_console* nk_console_range(nk_console* parent, const char* label, nk_console_widget_type type, double min, double max, double step) {
    nk_console_range_data* data = (nk_console_range_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_range_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_range_data));
    data->min = min;
    data->max = NK_MAX(min, max);
    data->step = step;

    nk_console* widget = nk_console_label(parent, label);
    widget->render = &nk_console_range_render;
    widget->type = type;
    widget->selectable = nk_true;
    widget->data = (void*)data;
    widget->columns = label != NULL ? 2 : 1;
    return widget;
}

NK_API nk_console* nk_console_range_int(nk_console* parent, const char* label, int min, int* low, int* high, int max, int step) {
    nk_console* widget = nk_console_range(parent, label, NK_CONSOLE_RANGE_INT, min, max, step);
    if (widget != NULL && low != NULL && high != NULL) {
        nk_console_range_data* data = (nk_console_range_data*)widget->data;
        data->low_int = low;
        data->high_int = high;
        nk_console_range_clamp(data);
    }
    return widget;
}

NK_API nk_console* nk_console_range_float(nk_console* parent, const char* label, float min, float* low, float* high, float max, float step) {
    nk_console* widget = nk_console_range(parent, label, NK_CONSOLE_RANGE_FLOAT, (double)min, (double)max, (double)step);
    if (widget != NULL && low != NULL && high != NULL) {
        nk_console_range_data* data = (nk_console_range_data*)widget->data;
        data->low_float = low;
        data->high_float = high;
        nk_console_range_clamp(data);
    }
    return widget;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_RANGE_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
