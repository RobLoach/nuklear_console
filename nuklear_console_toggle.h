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
 * Render the toggle switch widget.
 *
 * @return The bounding rect.
 */
NK_API struct nk_rect nk_console_toggle_render(nk_console* widget);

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

NK_API struct nk_rect nk_console_toggle_render(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    nk_console_checkbox_data* data = (nk_console_checkbox_data*)widget->data;
    NK_ASSERT(data != NULL);

    nk_console_layout_widget(widget);

    struct nk_context* ctx = widget->ctx;
    struct nk_rect widget_bounds = nk_layout_widget_bounds(ctx);
    nk_console* top = nk_console_get_top(widget);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    nk_bool focused = nk_console_is_active_widget(widget);

    // Allow changing the value with the same input as the checkbox.
    nk_bool active = nk_console_checkbox_handle_input(widget);

    if (widget->disabled || !focused) {
        nk_widget_disable_begin(ctx);
    }

    struct nk_rect bounds;
    enum nk_widget_layout_states state = nk_widget(&bounds, ctx);
    if (state != NK_WIDGET_INVALID) {
        const struct nk_style_toggle* style = &ctx->style.checkbox;
        const struct nk_user_font* font = ctx->style.font;

        // Toggle the value when the switch row is clicked.
        if (state == NK_WIDGET_VALID && data->value_bool != NULL) {
#ifdef NK_BUTTON_TRIGGER_ON_RELEASE
            nk_bool clicked = nk_input_is_mouse_released(&ctx->input, NK_BUTTON_LEFT);
#else
            nk_bool clicked = nk_input_is_mouse_pressed(&ctx->input, NK_BUTTON_LEFT);
#endif
            if (clicked && nk_input_is_mouse_hovering_rect(&ctx->input, bounds) && nk_input_has_mouse_click_in_rect(&ctx->input, NK_BUTTON_LEFT, bounds)) {
                *data->value_bool = !*data->value_bool;
                nk_console_trigger_event(widget, NK_CONSOLE_EVENT_CHANGED);
                active = nk_true;
                top_data->input_processed = nk_true;
            }
        }
        nk_bool on = data->value_bool != NULL && *data->value_bool;

        // Pick the colours from the checkbox style, so themes apply.
        const struct nk_style_item* background = &style->normal;
        const struct nk_style_item* cursor = &style->cursor_normal;
        struct nk_color text_color = style->text_normal;
        if (focused) {
            background = active ? &style->active : &style->hover;
            cursor = &style->cursor_hover;
            text_color = style->text_hover;
        }
        struct nk_color background_color = nk_rgb_factor(nk_console_toggle_item_color(background, style->border_color), style->color_factor);
        struct nk_color cursor_color = nk_rgb_factor(nk_console_toggle_item_color(cursor, style->border_color), style->color_factor);
        struct nk_color border_color = nk_rgb_factor(style->border_color, style->color_factor);
        text_color = nk_rgb_factor(text_color, style->color_factor);

        // The switch is twice as wide as it is tall, aligned to the right.
        float height = NK_MIN(font->height, bounds.h);
        float width = NK_MIN(height * 2.0f, bounds.w);
        struct nk_rect track = nk_rect(bounds.x + bounds.w - width, bounds.y + (bounds.h - height) / 2.0f, width, height);

        // Label on the left.
        struct nk_command_buffer* canvas = nk_window_get_canvas(ctx);
        if (widget->label != NULL) {
            int label_length = widget->label_length > 0 ? widget->label_length : nk_strlen(widget->label);
            struct nk_rect label_bounds = nk_rect(bounds.x, bounds.y + (bounds.h - font->height) / 2.0f, NK_MAX(0.0f, track.x - bounds.x - style->spacing * 2), font->height);
            nk_draw_text(canvas, label_bounds, widget->label, label_length, font, style->text_background, text_color);
        }

        // Track: a bordered pill, filled with the cursor colour when on.
        nk_fill_rect(canvas, track, track.h / 2.0f, border_color);
        struct nk_rect inner = nk_rect(track.x + style->border, track.y + style->border, track.w - style->border * 2, track.h - style->border * 2);
        nk_fill_rect(canvas, inner, inner.h / 2.0f, on ? cursor_color : background_color);

        // Knob: a circle that slides to the right when on.
        float inset = style->padding.y;
        float knob_size = NK_MAX(0.0f, inner.h - inset * 2);
        float knob_x = on ? inner.x + inner.w - inset - knob_size : inner.x + inset;
        nk_fill_circle(canvas, nk_rect(knob_x, inner.y + inset, knob_size, knob_size), on ? background_color : cursor_color);
    }

    if (widget->disabled || !focused) {
        nk_widget_disable_end(ctx);
    }

    // Allow switching up/down in widgets
    if (focused) {
        nk_console_check_up_down(widget);
        nk_console_check_tooltip(widget);
    }

    return widget_bounds;
}

NK_API nk_console* nk_console_toggle(nk_console* parent, const char* label, nk_bool* active) {
    NK_ASSERT(parent != NULL);
    NK_ASSERT(active != NULL);
    nk_console_checkbox_data* data = (nk_console_checkbox_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_checkbox_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_checkbox_data));
    data->value_bool = active;

    nk_console* toggle = nk_console_label(parent, label);
    toggle->render = nk_console_toggle_render;
    toggle->type = NK_CONSOLE_TOGGLE;
    toggle->selectable = nk_true;
    toggle->columns = 1;
    toggle->data = (void*)data;
    return toggle;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_TOGGLE_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
