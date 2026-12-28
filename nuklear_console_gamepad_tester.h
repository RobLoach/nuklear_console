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
 * The widget is display-only and doesn't capture input, so navigation still works as normal. B lights up while it's held, and goes back to the previous menu once it's released.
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
 * What's needed to draw the controller diagram. The colors are taken from the active style so that themes apply.
 */
typedef struct nk_console_gamepad_tester_diagram {
    struct nk_command_buffer* canvas;
    struct nk_rect area; /** Where the diagram is drawn. */
    float scale; /** The size of a design unit, in pixels. */
    struct nk_gamepads* gamepads;
    int gamepad_number;
    struct nk_color outline; /** Body and button outlines. */
    struct nk_color off; /** Released buttons. */
    struct nk_color on; /** Held buttons, the stick position, and the trigger amount. */
    const struct nk_user_font* font; /** Font for the button labels. */
} nk_console_gamepad_tester_diagram;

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
 * Map a rect from design units into the diagram's area.
 */
static struct nk_rect nk_console_gamepad_tester_map(const nk_console_gamepad_tester_diagram* diagram, float x, float y, float w, float h) {
    return nk_rect(diagram->area.x + x * diagram->scale, diagram->area.y + y * diagram->scale, w * diagram->scale, h * diagram->scale);
}

/**
 * Draw a button, filled when it's held, with its label centered when it fits.
 *
 * @param rounding The corner radius, in design units, or -1 to draw a circle.
 */
static void nk_console_gamepad_tester_draw_button(const nk_console_gamepad_tester_diagram* diagram, enum nk_gamepad_button button, float x, float y, float w, float h, float rounding, const char* label) {
    struct nk_rect rect = nk_console_gamepad_tester_map(diagram, x, y, w, h);
    nk_bool down = nk_gamepad_is_button_down(diagram->gamepads, diagram->gamepad_number, button);
    struct nk_color fill = down ? diagram->on : diagram->off;
    if (rounding < 0.0f) {
        // Renderers don't always line up a circle's stroke with its fill, so fill both.
        nk_fill_circle(diagram->canvas, rect, diagram->outline);
        nk_fill_circle(diagram->canvas, nk_shrink_rect(rect, 1.0f), fill);
    }
    else {
        nk_fill_rect(diagram->canvas, rect, rounding * diagram->scale, fill);
        nk_stroke_rect(diagram->canvas, rect, rounding * diagram->scale, 1.0f, diagram->outline);
    }

    if (label == NULL) {
        return;
    }
    const struct nk_user_font* font = diagram->font;
    int len = nk_strlen(label);
    float text_width = font->width(font->userdata, font->height, label, len);
    if (text_width * 1.4f > rect.w || font->height > rect.h) {
        // It doesn't fit inside the button's round corners.
        return;
    }
    struct nk_rect text_rect = nk_rect(rect.x + (rect.w - text_width) / 2.0f, rect.y + (rect.h - font->height) / 2.0f, text_width, font->height);

    // Invert the label color while held so it stays readable.
    nk_draw_text(diagram->canvas, text_rect, label, len, font, fill, down ? diagram->off : diagram->on);
}

/**
 * Draw an analog stick as a ring, filled while the stick is held down, with a dot showing its position.
 */
static void nk_console_gamepad_tester_draw_stick(const nk_console_gamepad_tester_diagram* diagram, enum nk_gamepad_button button, enum nk_gamepad_axis axis_x, enum nk_gamepad_axis axis_y, float cx, float cy) {
    float radius = 10.0f;
    float dot = 3.0f;
    nk_console_gamepad_tester_draw_button(diagram, button, cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, -1.0f, NULL);

    // Keep the dot inside the ring.
    float x = cx + nk_gamepad_get_axis(diagram->gamepads, diagram->gamepad_number, axis_x) * (radius - dot);
    float y = cy + nk_gamepad_get_axis(diagram->gamepads, diagram->gamepad_number, axis_y) * (radius - dot);
    nk_bool down = nk_gamepad_is_button_down(diagram->gamepads, diagram->gamepad_number, button);
    nk_fill_circle(diagram->canvas, nk_console_gamepad_tester_map(diagram, x - dot, y - dot, dot * 2.0f, dot * 2.0f), down ? diagram->off : diagram->on);
}

/**
 * Draw an analog trigger as a bar, filled by how far it's pressed.
 */
static void nk_console_gamepad_tester_draw_trigger(const nk_console_gamepad_tester_diagram* diagram, enum nk_gamepad_button button, enum nk_gamepad_axis axis, float x, float y) {
    struct nk_rect bar = nk_console_gamepad_tester_map(diagram, x, y, 26.0f, 6.0f);
    nk_fill_rect(diagram->canvas, bar, 0.0f, diagram->off);

    // Some gamepads only report the trigger as a button.
    float value = nk_gamepad_get_axis(diagram->gamepads, diagram->gamepad_number, axis);
    if (value <= 0.0f && nk_gamepad_is_button_down(diagram->gamepads, diagram->gamepad_number, button)) {
        value = 1.0f;
    }
    if (value > 0.0f) {
        nk_fill_rect(diagram->canvas, nk_rect(bar.x, bar.y, bar.w * value, bar.h), 0.0f, diagram->on);
    }
    nk_stroke_rect(diagram->canvas, bar, 0.0f, 1.0f, diagram->outline);
}

/**
 * Draw the controller diagram, scaled to fit within the given bounds.
 */
static void nk_console_gamepad_tester_draw(nk_console* widget, struct nk_rect bounds) {
    const struct nk_style* style = &widget->ctx->style;
    nk_console_gamepad_tester_diagram diagram;
    diagram.canvas = nk_window_get_canvas(widget->ctx);
    diagram.gamepads = nk_console_get_gamepads(widget);
    diagram.gamepad_number = nk_console_gamepad_tester_get_gamepad(widget);
    diagram.outline = nk_rgb_factor(style->button.border_color, style->button.color_factor_background);
    diagram.off = nk_rgb_factor(nk_console_gamepad_tester_item_color(&style->button.normal, style->window.background), style->button.color_factor_background);
    diagram.on = nk_rgb_factor(style->text.color, style->text.color_factor);
    diagram.font = style->font;

    // Scale the diagram to fit, and center it.
    float scale = NK_MIN(bounds.w / NK_CONSOLE_GAMEPAD_TESTER_DESIGN_WIDTH, bounds.h / NK_CONSOLE_GAMEPAD_TESTER_DESIGN_HEIGHT);
    if (scale <= 0.0f) {
        return;
    }
    diagram.scale = scale;
    diagram.area = bounds;
    diagram.area.x += (bounds.w - NK_CONSOLE_GAMEPAD_TESTER_DESIGN_WIDTH * scale) / 2.0f;
    diagram.area.y += (bounds.h - NK_CONSOLE_GAMEPAD_TESTER_DESIGN_HEIGHT * scale) / 2.0f;

    // Triggers and shoulders
    nk_console_gamepad_tester_draw_trigger(&diagram, NK_GAMEPAD_BUTTON_L2, NK_GAMEPAD_AXIS_LEFT_TRIGGER, 20.0f, 0.0f);
    nk_console_gamepad_tester_draw_trigger(&diagram, NK_GAMEPAD_BUTTON_R2, NK_GAMEPAD_AXIS_RIGHT_TRIGGER, 114.0f, 0.0f);
    nk_console_gamepad_tester_draw_button(&diagram, NK_GAMEPAD_BUTTON_LB, 20.0f, 8.0f, 26.0f, 8.0f, 2.0f, "LB");
    nk_console_gamepad_tester_draw_button(&diagram, NK_GAMEPAD_BUTTON_RB, 114.0f, 8.0f, 26.0f, 8.0f, 2.0f, "RB");

    // Body
    nk_stroke_rect(diagram.canvas, nk_console_gamepad_tester_map(&diagram, 0.0f, 18.0f, 160.0f, 72.0f), 24.0f * scale, 1.0f, diagram.outline);

    // D-Pad
    nk_console_gamepad_tester_draw_button(&diagram, NK_GAMEPAD_BUTTON_UP, 29.5f, 28.5f, 9.0f, 9.0f, 0.0f, NULL);
    nk_console_gamepad_tester_draw_button(&diagram, NK_GAMEPAD_BUTTON_DOWN, 29.5f, 46.5f, 9.0f, 9.0f, 0.0f, NULL);
    nk_console_gamepad_tester_draw_button(&diagram, NK_GAMEPAD_BUTTON_LEFT, 20.5f, 37.5f, 9.0f, 9.0f, 0.0f, NULL);
    nk_console_gamepad_tester_draw_button(&diagram, NK_GAMEPAD_BUTTON_RIGHT, 38.5f, 37.5f, 9.0f, 9.0f, 0.0f, NULL);

    // Face buttons
    nk_console_gamepad_tester_draw_button(&diagram, NK_GAMEPAD_BUTTON_A, 120.0f, 46.0f, 12.0f, 12.0f, -1.0f, "A");
    nk_console_gamepad_tester_draw_button(&diagram, NK_GAMEPAD_BUTTON_B, 130.0f, 36.0f, 12.0f, 12.0f, -1.0f, "B");
    nk_console_gamepad_tester_draw_button(&diagram, NK_GAMEPAD_BUTTON_X, 110.0f, 36.0f, 12.0f, 12.0f, -1.0f, "X");
    nk_console_gamepad_tester_draw_button(&diagram, NK_GAMEPAD_BUTTON_Y, 120.0f, 26.0f, 12.0f, 12.0f, -1.0f, "Y");

    // Back, Guide and Start
    nk_console_gamepad_tester_draw_button(&diagram, NK_GAMEPAD_BUTTON_BACK, 62.0f, 38.0f, 12.0f, 6.0f, 3.0f, NULL);
    nk_console_gamepad_tester_draw_button(&diagram, NK_GAMEPAD_BUTTON_GUIDE, 75.0f, 26.0f, 10.0f, 10.0f, -1.0f, NULL);
    nk_console_gamepad_tester_draw_button(&diagram, NK_GAMEPAD_BUTTON_START, 86.0f, 38.0f, 12.0f, 6.0f, 3.0f, NULL);

    // Analog sticks
    nk_console_gamepad_tester_draw_stick(&diagram, NK_GAMEPAD_BUTTON_L3, NK_GAMEPAD_AXIS_LEFT_X, NK_GAMEPAD_AXIS_LEFT_Y, 58.0f, 66.0f);
    nk_console_gamepad_tester_draw_stick(&diagram, NK_GAMEPAD_BUTTON_R3, NK_GAMEPAD_AXIS_RIGHT_X, NK_GAMEPAD_AXIS_RIGHT_Y, 102.0f, 66.0f);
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
