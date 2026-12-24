#ifndef NK_CONSOLE_CYCLE_H__
#define NK_CONSOLE_CYCLE_H__

/**
 * Data for Cycle widgets.
 */
typedef struct nk_console_cycle_data {
    const char* items_separated_by_separator; /** The items, separated by the separator. */
    int separator; /** The character separating each item. */
    int* selected; /** Pointer to the selected item index. */
    int selected_internal; /** Fallback storage when no selected pointer is given. */
    int count; /** The number of items. */
    nk_bool wrap; /** Whether stepping past the last item goes back to the first, and vice versa. */
} nk_console_cycle_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add an option cycle widget, which steps through separator-delimited items inline with left/right, without opening a menu.
 *
 * @param parent The parent widget.
 * @param label The label displayed next to the value, or NULL to show only the value.
 * @param items_separated_by_separator The items, separated by @p separator. For example: "Low;Medium;High".
 * @param separator The character separating each item.
 * @param selected Pointer to the index of the selected item. Clamped to the available items. May be NULL.
 *
 * @return The new cycle widget.
 */
NK_API nk_console* nk_console_cycle(nk_console* parent, const char* label, const char* items_separated_by_separator, int separator, int* selected);
/** Set whether stepping past the last item goes back to the first, and vice versa. Defaults to nk_false. */
NK_API void nk_console_cycle_set_wrap(nk_console* cycle, nk_bool wrap);
/** Return whether the cycle widget wraps around. */
NK_API nk_bool nk_console_cycle_get_wrap(nk_console* cycle);
/** Render the cycle widget. @return The bounding rect. */
NK_API struct nk_rect nk_console_cycle_render(nk_console* console);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_CYCLE_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_CYCLE_IMPLEMENTATION_ONCE
#define NK_CONSOLE_CYCLE_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Find the item at the given index.
 *
 * @param data The cycle data.
 * @param index The item index.
 * @param length Where to store the item's length.
 *
 * @return The start of the item, or NULL if there is no such item.
 */
static const char* nk_console_cycle_item(nk_console_cycle_data* data, int index, int* length) {
    *length = 0;
    if (data->items_separated_by_separator == NULL || index < 0 || index >= data->count) {
        return NULL;
    }

    // Skip to the start of the item.
    const char* item = data->items_separated_by_separator;
    for (int i = 0; i < index; i++) {
        while (*item != (char)data->separator) {
            item++;
        }
        item++;
    }

    // Measure up to the next separator.
    while (item[*length] != 0 && item[*length] != (char)data->separator) {
        (*length)++;
    }
    return item;
}

/**
 * Step the selected item forwards or backwards, wrapping around if enabled.
 *
 * @return nk_true if the selected item changed.
 */
static nk_bool nk_console_cycle_step(nk_console* cycle, int direction) {
    nk_console_cycle_data* data = (nk_console_cycle_data*)cycle->data;
    if (data->count <= 0) {
        return nk_false;
    }

    // The selected item may have been changed to be out of range since the last step.
    int next = NK_CLAMP(0, *data->selected, data->count - 1) + direction;
    if (next < 0) {
        next = data->wrap ? data->count - 1 : 0;
    }
    else if (next >= data->count) {
        next = data->wrap ? 0 : data->count - 1;
    }

    if (next == *data->selected) {
        return nk_false;
    }

    *data->selected = next;
    nk_console_trigger_event(cycle, NK_CONSOLE_EVENT_CHANGED);
    return nk_true;
}

/**
 * Draw a triangle arrow centered within the given square.
 */
static void nk_console_cycle_draw_arrow(struct nk_command_buffer* canvas, struct nk_rect bounds, nk_bool left, struct nk_color color) {
    float inset = bounds.h * 0.3f;
    struct nk_rect r = nk_rect(bounds.x + inset, bounds.y + inset, bounds.w - inset * 2.0f, bounds.h - inset * 2.0f);
    if (left) {
        nk_fill_triangle(canvas, r.x + r.w, r.y, r.x + r.w, r.y + r.h, r.x, r.y + r.h / 2.0f, color);
    }
    else {
        nk_fill_triangle(canvas, r.x, r.y, r.x, r.y + r.h, r.x + r.w, r.y + r.h / 2.0f, color);
    }
}

NK_API void nk_console_cycle_set_wrap(nk_console* cycle, nk_bool wrap) {
    NK_ASSERT(cycle != NULL);
    NK_ASSERT(cycle->data != NULL);
    nk_console_cycle_data* data = (nk_console_cycle_data*)cycle->data;
    data->wrap = wrap;
}

NK_API nk_bool nk_console_cycle_get_wrap(nk_console* cycle) {
    NK_ASSERT(cycle != NULL);
    NK_ASSERT(cycle->data != NULL);
    nk_console_cycle_data* data = (nk_console_cycle_data*)cycle->data;
    return data->wrap;
}

NK_API nk_console* nk_console_cycle(nk_console* parent, const char* label, const char* items_separated_by_separator, int separator, int* selected) {
    // Create the widget data.
    nk_console_cycle_data* data = (nk_console_cycle_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_cycle_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_cycle_data));

    data->items_separated_by_separator = items_separated_by_separator;
    data->separator = separator;
    data->selected = selected != NULL ? selected : &data->selected_internal;

    // Count the items.
    if (items_separated_by_separator != NULL) {
        data->count = 1;
        for (int i = 0; items_separated_by_separator[i] != 0; i++) {
            if (items_separated_by_separator[i] == (char)separator) {
                data->count++;
            }
        }
    }

    // Keep the selected item within range.
    if (*data->selected >= data->count) {
        *data->selected = data->count - 1;
    }
    if (*data->selected < 0) {
        *data->selected = 0;
    }

    // Set up the cycle
    nk_console* cycle = nk_console_label(parent, label);
    cycle->type = NK_CONSOLE_CYCLE;
    cycle->selectable = nk_true;
    cycle->columns = label != NULL ? 2 : 1;
    cycle->render = nk_console_cycle_render;
    cycle->data = data;

    return cycle;
}

NK_API struct nk_rect nk_console_cycle_render(nk_console* console) {
    nk_console_cycle_data* data = (nk_console_cycle_data*)console->data;
    NK_ASSERT(data != NULL);

    nk_console* top = nk_console_get_top(console);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    nk_bool active = nk_console_is_active_widget(console);

    nk_console_layout_widget(console);

    struct nk_rect widget_bounds = nk_layout_widget_bounds(console->ctx);

    // Allow changing the value with left/right, or stepping forwards with A.
    if (!console->disabled && active && !top_data->input_processed) {
        if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LEFT)) {
            nk_console_cycle_step(console, -1);
            top_data->input_processed = nk_true;
        }
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RIGHT) || nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_A)) {
            nk_console_cycle_step(console, 1);
            top_data->input_processed = nk_true;
        }
    }

    // Display the label
    if (console->label != NULL) {
        if (console->disabled || !active) {
            nk_widget_disable_begin(console->ctx);
        }
        nk_label(console->ctx, console->label, NK_TEXT_LEFT);
        if (console->disabled || !active) {
            nk_widget_disable_end(console->ctx);
        }
    }

    if (console->disabled) {
        nk_widget_disable_begin(console->ctx);
    }

    // Apply the style, leaving room for the arrows on both sides.
    struct nk_style_button* style = &console->ctx->style.button;
    struct nk_style_item button_normal = style->normal;
    struct nk_color text_normal = style->text_normal;
    struct nk_vec2 padding = style->padding;
    if (active) {
        style->normal = style->hover;
        style->text_normal = style->text_hover;
    }
    struct nk_rect value_bounds = nk_widget_bounds(console->ctx);
    widget_bounds.w = value_bounds.x + value_bounds.w - widget_bounds.x;
    float arrow_size = value_bounds.h;
    style->padding.x += arrow_size;

    // Display the selected item.
    int length = 0;
    const char* item = nk_console_cycle_item(data, *data->selected, &length);
    struct nk_color arrow_color = style->text_normal;
    nk_bool clicked = nk_button_text(console->ctx, item != NULL ? item : "", length);

    // Restore the styles
    style->normal = button_normal;
    style->text_normal = text_normal;
    style->padding = padding;

    // Display the arrows, dimming those that can't step any further.
    if (active && data->count > 0) {
        struct nk_command_buffer* canvas = nk_window_get_canvas(console->ctx);
        struct nk_rect left = nk_rect(value_bounds.x, value_bounds.y, arrow_size, arrow_size);
        struct nk_rect right = nk_rect(value_bounds.x + value_bounds.w - arrow_size, value_bounds.y, arrow_size, arrow_size);
        struct nk_color dimmed = nk_rgb_factor(arrow_color, style->disabled_factor);
        nk_bool left_enabled = !console->disabled && (data->wrap || *data->selected > 0);
        nk_bool right_enabled = !console->disabled && (data->wrap || *data->selected < data->count - 1);
        nk_console_cycle_draw_arrow(canvas, left, nk_true, left_enabled ? arrow_color : dimmed);
        nk_console_cycle_draw_arrow(canvas, right, nk_false, right_enabled ? arrow_color : dimmed);
    }

    // Clicking the left arrow steps backwards, anywhere else steps forwards.
    if (clicked && !console->disabled) {
        struct nk_rect left = nk_rect(value_bounds.x, value_bounds.y, arrow_size, arrow_size);
        if (nk_input_is_mouse_hovering_rect(&console->ctx->input, left)) {
            nk_console_cycle_step(console, -1);
        }
        else {
            nk_console_cycle_step(console, 1);
        }
        top_data->input_processed = nk_true;
    }

    if (console->disabled) {
        nk_widget_disable_end(console->ctx);
    }

    // Allow switching up/down in widgets
    if (active) {
        nk_console_check_up_down(console);
        nk_console_check_tooltip(console);
    }

    return widget_bounds;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_CYCLE_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
