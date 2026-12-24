#ifndef NK_CONSOLE_GAMEPAD_TESTER_H__
#define NK_CONSOLE_GAMEPAD_TESTER_H__

/**
 * Data for the Gamepad Tester widget.
 *
 * @see nk_console_gamepad_tester()
 */
typedef struct nk_console_gamepad_tester_data {
    int gamepad_number; /** The gamepad number to display. -1 displays any gamepad. */
} nk_console_gamepad_tester_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Create a Gamepad Tester widget, which draws a controller diagram that lights up each button while it is held, and shows where the analog sticks and triggers are.
 *
 * The widget is display-only and doesn't capture input, so navigation still works as normal: the B and Back buttons go back to the previous menu as usual. This means that B and Back only light up while held when there's nowhere to go back to, or when testing a gamepad other than the one driving navigation.
 *
 * When built without nuklear_gamepad, displays "No gamepad support" instead.
 *
 * @param parent The parent widget.
 * @param gamepad_number The gamepad number to display. Provide -1 to display any gamepad.
 * @param height The height of the widget, in pixels. Provide 0 to use NK_CONSOLE_GAMEPAD_TESTER_HEIGHT.
 *
 * @return The new widget.
 */
NK_API nk_console* nk_console_gamepad_tester(nk_console* parent, int gamepad_number, int height);

/**
 * Render the Gamepad Tester widget.
 *
 * @return The bounding rect.
 */
NK_API struct nk_rect nk_console_gamepad_tester_render(nk_console* widget);

/**
 * Set which gamepad the Gamepad Tester displays.
 *
 * @param widget The Gamepad Tester widget.
 * @param gamepad_number The gamepad number to display. Provide -1 to display any gamepad.
 */
NK_API void nk_console_gamepad_tester_set_gamepad(nk_console* widget, int gamepad_number);

/**
 * Get which gamepad the Gamepad Tester displays.
 *
 * @return The gamepad number, or -1 when displaying any gamepad.
 */
NK_API int nk_console_gamepad_tester_get_gamepad(nk_console* widget);

/**
 * Check whether the Gamepad Tester shows the given button as held down.
 *
 * @param widget The Gamepad Tester widget.
 * @param button The button to check.
 *
 * @return nk_true when the button is held on the widget's gamepad, nk_false otherwise, or when there is no gamepad support.
 */
NK_API nk_bool nk_console_gamepad_tester_button_down(nk_console* widget, enum nk_gamepad_button button);

/**
 * Get the value the Gamepad Tester shows for the given axis.
 *
 * @param widget The Gamepad Tester widget.
 * @param axis The axis to get.
 *
 * @return The axis value, clamped to -1.0 to 1.0 for sticks, and 0.0 to 1.0 for triggers. 0.0 when there is no gamepad support.
 */
NK_API float nk_console_gamepad_tester_axis(nk_console* widget, enum nk_gamepad_axis axis);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_GAMEPAD_TESTER_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_GAMEPAD_TESTER_IMPLEMENTATION_ONCE
#define NK_CONSOLE_GAMEPAD_TESTER_IMPLEMENTATION_ONCE

#ifndef NK_CONSOLE_GAMEPAD_TESTER_HEIGHT
/**
 * The default height of the Gamepad Tester widget, in pixels.
 */
#define NK_CONSOLE_GAMEPAD_TESTER_HEIGHT 120
#endif

/**
 * The width of the controller diagram, in design units. The diagram is scaled to fit the widget.
 */
#define NK_CONSOLE_GAMEPAD_TESTER_DESIGN_WIDTH 160.0f

/**
 * The height of the controller diagram, in design units.
 */
#define NK_CONSOLE_GAMEPAD_TESTER_DESIGN_HEIGHT 90.0f

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Colors used to draw the controller diagram, taken from the active style so that themes apply.
 */
typedef struct nk_console_gamepad_tester_colors {
    struct nk_color outline; /** Body and button outlines. */
    struct nk_color off; /** Released buttons. */
    struct nk_color on; /** Held buttons, the stick position, and the trigger amount. */
    const struct nk_user_font* font; /** Font for the button labels. */
} nk_console_gamepad_tester_colors;

/**
 * Get the color of a style item, or the fallback when the style item isn't a color.
 */
static struct nk_color nk_console_gamepad_tester_item_color(const struct nk_style_item* item, struct nk_color fallback) {
    if (item->type == NK_STYLE_ITEM_COLOR) {
        return item->data.color;
    }
    return fallback;
}

/**
 * Map a rect from design units into the widget's bounds.
 */
static struct nk_rect nk_console_gamepad_tester_map(struct nk_rect area, float scale, float x, float y, float w, float h) {
    return nk_rect(area.x + x * scale, area.y + y * scale, w * scale, h * scale);
}

/**
 * Draw a button of the diagram, filled when it's held, with its label centered when it fits.
 */
static void nk_console_gamepad_tester_draw_button(struct nk_command_buffer* canvas, struct nk_rect rect, float rounding, nk_bool circle, nk_bool down, const char* label, const nk_console_gamepad_tester_colors* colors) {
    struct nk_color fill = down ? colors->on : colors->off;
    if (circle) {
        nk_fill_circle(canvas, rect, fill);
        nk_stroke_circle(canvas, rect, 1.0f, colors->outline);
    }
    else {
        nk_fill_rect(canvas, rect, rounding, fill);
        nk_stroke_rect(canvas, rect, rounding, 1.0f, colors->outline);
    }

    // Only draw the label when it fits inside the button.
    if (label == NULL || colors->font == NULL || colors->font->width == NULL) {
        return;
    }
    int len = nk_strlen(label);
    float text_width = colors->font->width(colors->font->userdata, colors->font->height, label, len);
    if (text_width > rect.w || colors->font->height > rect.h) {
        return;
    }
    struct nk_rect text_rect = nk_rect(rect.x + (rect.w - text_width) / 2.0f, rect.y + (rect.h - colors->font->height) / 2.0f, text_width, colors->font->height);

    // Invert the label color while held so it stays readable.
    nk_draw_text(canvas, text_rect, label, len, colors->font, fill, down ? colors->off : colors->on);
}

/**
 * Draw an analog stick as a ring, filled while the stick is held down, with a dot showing its position.
 */
static void nk_console_gamepad_tester_draw_stick(nk_console* widget, struct nk_command_buffer* canvas, struct nk_rect area, float scale, float cx, float cy, enum nk_gamepad_axis axis_x, enum nk_gamepad_axis axis_y, enum nk_gamepad_button button, const nk_console_gamepad_tester_colors* colors) {
    float radius = 10.0f;
    float dot = 3.0f;
    nk_bool down = nk_console_gamepad_tester_button_down(widget, button);
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, cx - radius, cy - radius, radius * 2.0f, radius * 2.0f), 0.0f, nk_true, down, NULL, colors);

    // Keep the dot inside the ring.
    float x = cx + nk_console_gamepad_tester_axis(widget, axis_x) * (radius - dot);
    float y = cy + nk_console_gamepad_tester_axis(widget, axis_y) * (radius - dot);
    nk_fill_circle(canvas, nk_console_gamepad_tester_map(area, scale, x - dot, y - dot, dot * 2.0f, dot * 2.0f), down ? colors->off : colors->on);
}

/**
 * Draw an analog trigger as a bar, filled by how far it's pressed.
 */
static void nk_console_gamepad_tester_draw_trigger(nk_console* widget, struct nk_command_buffer* canvas, struct nk_rect area, float scale, float x, float y, enum nk_gamepad_axis axis, enum nk_gamepad_button button, const nk_console_gamepad_tester_colors* colors) {
    struct nk_rect bar = nk_console_gamepad_tester_map(area, scale, x, y, 26.0f, 6.0f);
    nk_fill_rect(canvas, bar, 0.0f, colors->off);
    struct nk_rect amount = bar;
    float value = nk_console_gamepad_tester_axis(widget, axis);

    // Some gamepads only report the trigger as a button.
    if (value <= 0.0f && nk_console_gamepad_tester_button_down(widget, button)) {
        value = 1.0f;
    }
    amount.w *= value;
    if (amount.w > 0.0f) {
        nk_fill_rect(canvas, amount, 0.0f, colors->on);
    }
    nk_stroke_rect(canvas, bar, 0.0f, 1.0f, colors->outline);
}

NK_API nk_bool nk_console_gamepad_tester_button_down(nk_console* widget, enum nk_gamepad_button button) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(widget->data != NULL);
#ifdef NK_CONSOLE_GAMEPAD
    nk_console_gamepad_tester_data* data = (nk_console_gamepad_tester_data*)widget->data;
    struct nk_gamepads* gamepads = nk_console_get_gamepads(widget);
    if (gamepads == NULL || button < NK_GAMEPAD_BUTTON_FIRST || button >= NK_GAMEPAD_BUTTON_LAST) {
        return nk_false;
    }
    return nk_gamepad_is_button_down(gamepads, data->gamepad_number, button);
#else
    NK_UNUSED(button);
    return nk_false;
#endif
}

NK_API float nk_console_gamepad_tester_axis(nk_console* widget, enum nk_gamepad_axis axis) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(widget->data != NULL);
#ifdef NK_CONSOLE_GAMEPAD
    nk_console_gamepad_tester_data* data = (nk_console_gamepad_tester_data*)widget->data;
    struct nk_gamepads* gamepads = nk_console_get_gamepads(widget);
    if (gamepads == NULL || axis < NK_GAMEPAD_AXIS_FIRST || axis >= NK_GAMEPAD_AXIS_LAST) {
        return 0.0f;
    }
    float value = nk_gamepad_get_axis(gamepads, data->gamepad_number, axis);

    // Triggers range from 0 to 1, while sticks range from -1 to 1.
    float min = (axis == NK_GAMEPAD_AXIS_LEFT_TRIGGER || axis == NK_GAMEPAD_AXIS_RIGHT_TRIGGER) ? 0.0f : -1.0f;
    return NK_CLAMP(min, value, 1.0f);
#else
    NK_UNUSED(axis);
    return 0.0f;
#endif
}

/**
 * Draw the controller diagram, scaled to fit within the given bounds.
 */
static void nk_console_gamepad_tester_draw(nk_console* widget, struct nk_rect widget_bounds) {
    // Take the colors from the style so that themes apply.
    const struct nk_style* style = &widget->ctx->style;
    nk_console_gamepad_tester_colors colors;
    colors.outline = nk_rgb_factor(style->button.border_color, style->button.color_factor_background);
    colors.off = nk_rgb_factor(nk_console_gamepad_tester_item_color(&style->button.normal, style->window.background), style->button.color_factor_background);
    colors.on = nk_rgb_factor(style->text.color, style->text.color_factor);
    colors.font = style->font;

    // Scale the diagram to fit, and center it.
    float scale = NK_MIN(widget_bounds.w / NK_CONSOLE_GAMEPAD_TESTER_DESIGN_WIDTH, widget_bounds.h / NK_CONSOLE_GAMEPAD_TESTER_DESIGN_HEIGHT);
    if (scale <= 0.0f) {
        return;
    }
    struct nk_rect area = widget_bounds;
    area.x += (widget_bounds.w - NK_CONSOLE_GAMEPAD_TESTER_DESIGN_WIDTH * scale) / 2.0f;
    area.y += (widget_bounds.h - NK_CONSOLE_GAMEPAD_TESTER_DESIGN_HEIGHT * scale) / 2.0f;

    struct nk_command_buffer* canvas = nk_window_get_canvas(widget->ctx);

    // Triggers
    nk_console_gamepad_tester_draw_trigger(widget, canvas, area, scale, 20.0f, 0.0f, NK_GAMEPAD_AXIS_LEFT_TRIGGER, NK_GAMEPAD_BUTTON_L2, &colors);
    nk_console_gamepad_tester_draw_trigger(widget, canvas, area, scale, 114.0f, 0.0f, NK_GAMEPAD_AXIS_RIGHT_TRIGGER, NK_GAMEPAD_BUTTON_R2, &colors);

    // Shoulders
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, 20.0f, 8.0f, 26.0f, 8.0f), 2.0f * scale, nk_false, nk_console_gamepad_tester_button_down(widget, NK_GAMEPAD_BUTTON_LB), "LB", &colors);
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, 114.0f, 8.0f, 26.0f, 8.0f), 2.0f * scale, nk_false, nk_console_gamepad_tester_button_down(widget, NK_GAMEPAD_BUTTON_RB), "RB", &colors);

    // Body
    nk_stroke_rect(canvas, nk_console_gamepad_tester_map(area, scale, 0.0f, 18.0f, 160.0f, 72.0f), 24.0f * scale, 1.0f, colors.outline);

    // D-Pad
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, 29.5f, 28.5f, 9.0f, 9.0f), 0.0f, nk_false, nk_console_gamepad_tester_button_down(widget, NK_GAMEPAD_BUTTON_UP), NULL, &colors);
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, 29.5f, 46.5f, 9.0f, 9.0f), 0.0f, nk_false, nk_console_gamepad_tester_button_down(widget, NK_GAMEPAD_BUTTON_DOWN), NULL, &colors);
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, 20.5f, 37.5f, 9.0f, 9.0f), 0.0f, nk_false, nk_console_gamepad_tester_button_down(widget, NK_GAMEPAD_BUTTON_LEFT), NULL, &colors);
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, 38.5f, 37.5f, 9.0f, 9.0f), 0.0f, nk_false, nk_console_gamepad_tester_button_down(widget, NK_GAMEPAD_BUTTON_RIGHT), NULL, &colors);

    // Face buttons
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, 120.0f, 46.0f, 12.0f, 12.0f), 0.0f, nk_true, nk_console_gamepad_tester_button_down(widget, NK_GAMEPAD_BUTTON_A), "A", &colors);
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, 130.0f, 36.0f, 12.0f, 12.0f), 0.0f, nk_true, nk_console_gamepad_tester_button_down(widget, NK_GAMEPAD_BUTTON_B), "B", &colors);
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, 110.0f, 36.0f, 12.0f, 12.0f), 0.0f, nk_true, nk_console_gamepad_tester_button_down(widget, NK_GAMEPAD_BUTTON_X), "X", &colors);
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, 120.0f, 26.0f, 12.0f, 12.0f), 0.0f, nk_true, nk_console_gamepad_tester_button_down(widget, NK_GAMEPAD_BUTTON_Y), "Y", &colors);

    // Back, Guide and Start
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, 62.0f, 38.0f, 12.0f, 6.0f), 3.0f * scale, nk_false, nk_console_gamepad_tester_button_down(widget, NK_GAMEPAD_BUTTON_BACK), NULL, &colors);
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, 75.0f, 26.0f, 10.0f, 10.0f), 0.0f, nk_true, nk_console_gamepad_tester_button_down(widget, NK_GAMEPAD_BUTTON_GUIDE), NULL, &colors);
    nk_console_gamepad_tester_draw_button(canvas, nk_console_gamepad_tester_map(area, scale, 86.0f, 38.0f, 12.0f, 6.0f), 3.0f * scale, nk_false, nk_console_gamepad_tester_button_down(widget, NK_GAMEPAD_BUTTON_START), NULL, &colors);

    // Analog sticks
    nk_console_gamepad_tester_draw_stick(widget, canvas, area, scale, 58.0f, 66.0f, NK_GAMEPAD_AXIS_LEFT_X, NK_GAMEPAD_AXIS_LEFT_Y, NK_GAMEPAD_BUTTON_L3, &colors);
    nk_console_gamepad_tester_draw_stick(widget, canvas, area, scale, 102.0f, 66.0f, NK_GAMEPAD_AXIS_RIGHT_X, NK_GAMEPAD_AXIS_RIGHT_Y, NK_GAMEPAD_BUTTON_R3, &colors);
}

NK_API struct nk_rect nk_console_gamepad_tester_render(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(widget->data != NULL);

    nk_console_layout_widget(widget);

#ifdef NK_CONSOLE_GAMEPAD
    nk_bool supported = nk_console_get_gamepads(widget) != NULL;
#else
    nk_bool supported = nk_false;
#endif

    if (widget->disabled) {
        nk_widget_disable_begin(widget->ctx);
    }

    struct nk_rect widget_bounds;
    if (!supported) {
        // Without gamepads, there's nothing to test.
        widget_bounds = nk_widget_bounds(widget->ctx);
        nk_label(widget->ctx, "No gamepad support", NK_TEXT_CENTERED);
    }
    else if (nk_widget(&widget_bounds, widget->ctx) != NK_WIDGET_INVALID) {
        nk_console_gamepad_tester_draw(widget, widget_bounds);
    }

    if (widget->disabled) {
        nk_widget_disable_end(widget->ctx);
    }

    if (nk_console_is_active_widget(widget)) {
        nk_console_check_up_down(widget);
        nk_console_check_tooltip(widget);
    }

    return widget_bounds;
}

NK_API void nk_console_gamepad_tester_set_gamepad(nk_console* widget, int gamepad_number) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(widget->data != NULL);
    nk_console_gamepad_tester_data* data = (nk_console_gamepad_tester_data*)widget->data;
    data->gamepad_number = gamepad_number < 0 ? -1 : gamepad_number;
}

NK_API int nk_console_gamepad_tester_get_gamepad(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(widget->data != NULL);
    nk_console_gamepad_tester_data* data = (nk_console_gamepad_tester_data*)widget->data;
    return data->gamepad_number;
}

NK_API nk_console* nk_console_gamepad_tester(nk_console* parent, int gamepad_number, int height) {
    NK_ASSERT(parent != NULL);

    nk_console_gamepad_tester_data* data = (nk_console_gamepad_tester_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_gamepad_tester_data));
    if (data == NULL) {
        return NULL;
    }
    nk_zero(data, sizeof(nk_console_gamepad_tester_data));
    data->gamepad_number = gamepad_number < 0 ? -1 : gamepad_number;

    nk_console* widget = nk_console_label(parent, NULL);
    if (widget == NULL) {
        NK_CONSOLE_FREE(nk_handle_id(0), data);
        return NULL;
    }
    widget->type = NK_CONSOLE_GAMEPAD_TESTER;
    widget->render = nk_console_gamepad_tester_render;
    widget->selectable = nk_false;
    widget->data = (void*)data;
    nk_console_set_height(widget, height > 0 ? height : NK_CONSOLE_GAMEPAD_TESTER_HEIGHT);
    return widget;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_GAMEPAD_TESTER_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
