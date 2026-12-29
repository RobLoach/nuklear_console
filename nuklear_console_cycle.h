#ifndef NK_CONSOLE_CYCLE_H__
#define NK_CONSOLE_CYCLE_H__

/**
 * Data for Cycle widgets.
 */
typedef struct nk_console_cycle_data {
    char* items; /** A copy of the items, separated by the separator. */
    int separator; /** The character separating each item. */
    int* selected; /** Pointer to the selected item index. */
    int selected_internal; /** Fallback storage when no selected pointer is given. */
    int count; /** The number of items. */
} nk_console_cycle_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add an option cycle widget, which steps through separator-delimited items inline with left/right, without opening a menu.
 *
 * Stepping past the last item goes back to the first, and vice versa.
 *
 * @param parent The parent widget.
 * @param label The label displayed next to the value, or NULL to show only the value.
 * @param items_separated_by_separator The items, separated by @p separator. For example: "Low;Medium;High". The string is copied.
 * @param separator The character separating each item.
 * @param selected Pointer to the index of the selected item. Clamped to the available items. May be NULL.
 *
 * @return The new cycle widget.
 */
NK_API nk_console* nk_console_cycle(nk_console* parent, const char* label, const char* items_separated_by_separator, int separator, int* selected);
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
    if (data->items == NULL || index < 0 || index >= data->count) {
        return NULL;
    }

    // Skip to the start of the item.
    const char* item = data->items;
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
 * Step the selected item forwards or backwards, wrapping around at the ends.
 */
static void nk_console_cycle_step(nk_console* cycle, int direction) {
    nk_console_cycle_data* data = (nk_console_cycle_data*)cycle->data;
    if (data->count <= 1) {
        return;
    }

    // The selected item may have been changed to be out of range since the last step.
    *data->selected = (NK_CLAMP(0, *data->selected, data->count - 1) + direction + data->count) % data->count;
    nk_console_trigger_event(cycle, NK_CONSOLE_EVENT_CHANGED);
}

/**
 * Free the copy of the items.
 */
static void nk_console_cycle_event_destroyed(nk_console* cycle, void* user_data) {
    NK_UNUSED(user_data);
    nk_console_string_set(&((nk_console_cycle_data*)cycle->data)->items, NULL, 0);
}

/**
 * Draw a triangle arrow around the given center, pointing right, or left when the size is negative.
 */
static void nk_console_cycle_draw_arrow(struct nk_command_buffer* canvas, float x, float y, float size, struct nk_color color) {
    nk_fill_triangle(canvas, x - size, y - size, x - size, y + size, x + size, y, color);
}

NK_API nk_console* nk_console_cycle(nk_console* parent, const char* label, const char* items_separated_by_separator, int separator, int* selected) {
    // Create the widget data.
    nk_console_cycle_data* data = (nk_console_cycle_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_cycle_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_cycle_data));

    nk_console_string_set(&data->items, items_separated_by_separator, 0);
    data->separator = separator;
    data->selected = selected != NULL ? selected : &data->selected_internal;

    // Count the items.
    if (data->items != NULL) {
        data->count = 1;
        for (int i = 0; data->items[i] != 0; i++) {
            if (data->items[i] == (char)separator) {
                data->count++;
            }
        }
    }

    // Keep the selected item within range.
    *data->selected = NK_CLAMP(0, *data->selected, NK_MAX(0, data->count - 1));

    // Set up the cycle
    nk_console* cycle = nk_console_label(parent, label);
    cycle->type = NK_CONSOLE_CYCLE;
    cycle->selectable = nk_true;
    cycle->columns = label != NULL ? 2 : 1;
    cycle->render = nk_console_cycle_render;
    cycle->data = data;
    nk_console_add_event(cycle, NK_CONSOLE_EVENT_DESTROYED, &nk_console_cycle_event_destroyed);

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
    int direction = 0;
    if (!console->disabled && active && !top_data->input_processed) {
        if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LEFT)) {
            direction = -1;
        }
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RIGHT) || nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_A)) {
            direction = 1;
        }
    }

    // Display the label
    if (console->label != NULL) {
        if (!active) {
            nk_widget_disable_begin(console->ctx);
        }
        nk_label(console->ctx, console->label, NK_TEXT_LEFT);
        if (!active) {
            nk_widget_disable_end(console->ctx);
        }
    }

    if (console->disabled) {
        nk_widget_disable_begin(console->ctx);
    }

    // Apply the style, leaving room for the arrows on both sides.
    struct nk_rect bounds = nk_widget_bounds(console->ctx);
    struct nk_style_button* style = &console->ctx->style.button;
    struct nk_style_button saved_style = *style;
    if (active) {
        style->normal = style->hover;
        style->text_normal = style->text_hover;
    }
    style->padding.x = NK_MAX(style->padding.x, bounds.h * 0.7f);

    // Display the selected item.
    int length = 0;
    const char* item = nk_console_cycle_item(data, *data->selected, &length);
    nk_bool clicked = nk_button_text(console->ctx, item != NULL ? item : "", length);

    // Display the arrows
    if (active) {
        struct nk_command_buffer* canvas = nk_window_get_canvas(console->ctx);
        float center = bounds.h / 2.0f;
        struct nk_color color = nk_rgb_factor(style->text_normal, style->color_factor_text);
        nk_console_cycle_draw_arrow(canvas, bounds.x + center, bounds.y + center, bounds.h * -0.2f, color);
        nk_console_cycle_draw_arrow(canvas, bounds.x + bounds.w - center, bounds.y + center, bounds.h * 0.2f, color);
    }

    // Restore the styles
    *style = saved_style;

    if (console->disabled) {
        nk_widget_disable_end(console->ctx);
    }

    // Clicking the left arrow steps backwards, anywhere else steps forwards.
    if (clicked) {
        direction = console->ctx->input.mouse.pos.x < bounds.x + bounds.h ? -1 : 1;
    }

    if (direction != 0) {
        nk_console_cycle_step(console, direction);
        top_data->input_processed = nk_true;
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
