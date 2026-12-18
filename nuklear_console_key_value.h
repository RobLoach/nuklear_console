#ifndef NK_CONSOLE_KEY_VALUE_H__
#define NK_CONSOLE_KEY_VALUE_H__

typedef struct nk_console_key_value_data {
    const char* value; /** The value text. Referenced, not copied. */
    float ratio[2]; /** The width ratios of the key and value columns. */
} nk_console_key_value_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add a non-interactive key/value row to @p parent, like "Version    1.2.0".
 *
 * The key is left-aligned in the first column, and the value is right-aligned in the second. Set the widget's
 * `alignment` to NK_TEXT_LEFT to left-align the value instead. Like nk_console_label(), both strings are referenced
 * rather than copied, so they must outlive the widget.
 *
 * @param parent The parent widget.
 * @param key The key text, displayed in the first column.
 * @param value The value text, displayed in the second column.
 *
 * @return The new key/value widget.
 */
NK_API nk_console* nk_console_key_value(nk_console* parent, const char* key, const char* value);
/** Replace the value text of the key/value @p widget. The string is referenced, not copied. */
NK_API void nk_console_key_value_set_value(nk_console* widget, const char* value);
/** Get the value text of the key/value @p widget. */
NK_API const char* nk_console_key_value_get_value(nk_console* widget);
/** Set the share of the width used by the key column, from 0.0f to 1.0f. Defaults to 0.5f. */
NK_API void nk_console_key_value_set_ratio(nk_console* widget, float key_ratio);
/** Render the key/value widget. @return The bounding rect. */
NK_API struct nk_rect nk_console_key_value_render(nk_console* widget);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_KEY_VALUE_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_KEY_VALUE_IMPLEMENTATION_ONCE
#define NK_CONSOLE_KEY_VALUE_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

NK_API struct nk_rect nk_console_key_value_render(nk_console* widget) {
    nk_console_key_value_data* data = (nk_console_key_value_data*)widget->data;
    NK_ASSERT(data != NULL);

    // Lay out the two columns, splitting the widget's width by the ratio. Within a row, each column is pushed.
    nk_bool in_row = widget->parent != NULL && widget->parent->type == NK_CONSOLE_ROW;
    float row_width = 0.0f;
    if (in_row) {
        if (widget->parent->columns <= 0) { // Avoid division by 0
            return nk_rect(0, 0, 0, 0);
        }
        row_width = (float)widget->columns / (float)widget->parent->columns;
        nk_layout_row_push(widget->ctx, row_width * data->ratio[0]);
    }
    else {
        nk_layout_row(widget->ctx, NK_DYNAMIC, nk_console_layout_height(widget), 2, data->ratio);
    }

    nk_bool selected = nk_false;
    if (!widget->disabled && widget->selectable) {
        selected = nk_console_is_active_widget(widget);
    }

    // Toggle it as disabled if needed.
    if (widget->disabled || (widget->selectable && !selected)) {
        nk_widget_disable_begin(widget->ctx);
    }

    // Key
    struct nk_rect widget_bounds = nk_layout_widget_bounds(widget->ctx);
    nk_label(widget->ctx, widget->label != NULL ? widget->label : "", NK_TEXT_LEFT);

    // Value
    if (in_row) {
        nk_layout_row_push(widget->ctx, row_width * data->ratio[1]);
    }
    struct nk_rect value_bounds = nk_layout_widget_bounds(widget->ctx);
    nk_label(widget->ctx, data->value != NULL ? data->value : "", widget->alignment);

    // Release the disabled state if needed.
    if (widget->disabled || (widget->selectable && !selected)) {
        nk_widget_disable_end(widget->ctx);
    }

    // The bounds span both columns.
    widget_bounds.w = value_bounds.x + value_bounds.w - widget_bounds.x;

    // Allow switching up/down in widgets
    if (selected) {
        if (nk_console_button_pushed(widget, NK_GAMEPAD_BUTTON_A) || nk_input_mouse_clicked(&widget->ctx->input, NK_BUTTON_LEFT, widget_bounds)) {
            nk_console_trigger_event(widget, NK_CONSOLE_EVENT_CLICKED);
        }
        else {
            nk_console_check_up_down(widget);
        }
        nk_console_check_tooltip(widget);
    }

    return widget_bounds;
}

NK_API nk_console* nk_console_key_value(nk_console* parent, const char* key, const char* value) {
    NK_ASSERT(parent != NULL);

    // Create the widget data.
    nk_console_key_value_data* data = (nk_console_key_value_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_key_value_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_key_value_data));
    data->value = value;
    data->ratio[0] = 0.5f;
    data->ratio[1] = 0.5f;

    nk_console* widget = nk_console_label(parent, key);
    widget->type = NK_CONSOLE_KEY_VALUE;
    widget->render = nk_console_key_value_render;
    widget->alignment = NK_TEXT_RIGHT;
    widget->columns = 2;
    widget->data = (void*)data;
    return widget;
}

NK_API void nk_console_key_value_set_value(nk_console* widget, const char* value) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(widget->data != NULL);
    nk_console_key_value_data* data = (nk_console_key_value_data*)widget->data;
    data->value = value;
}

NK_API const char* nk_console_key_value_get_value(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(widget->data != NULL);
    nk_console_key_value_data* data = (nk_console_key_value_data*)widget->data;
    return data->value;
}

NK_API void nk_console_key_value_set_ratio(nk_console* widget, float key_ratio) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(widget->data != NULL);
    nk_console_key_value_data* data = (nk_console_key_value_data*)widget->data;
    data->ratio[0] = NK_CLAMP(0.0f, key_ratio, 1.0f);
    data->ratio[1] = 1.0f - data->ratio[0];
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_KEY_VALUE_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
