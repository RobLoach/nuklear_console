#ifndef NK_CONSOLE_RADIAL_H__
#define NK_CONSOLE_RADIAL_H__

/**
 * Data for Radial widgets.
 */
typedef struct nk_console_radial_data {
    nk_console_button_data button; /* Inherited from button */
    int selected; /** The highlighted item while open, or the chosen item once closed. -1 when there is none. */
    nk_bool open; /** Internal: whether the wheel was displayed, so that it resets its highlight when reopened. */
} nk_console_radial_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add a radial quick-select menu to @p parent: a button that opens a wheel of up to NK_CONSOLE_RADIAL_MAX_ITEMS items.
 *
 * Add items to the returned widget with the existing functions, like nk_console_button_onclick(). While the wheel is
 * open, the left analog stick, the d-pad or arrow keys (combine two for diagonals), or the mouse highlight an item.
 * A, Enter or a click chooses it, triggering its NK_CONSOLE_EVENT_CLICKED and the radial's NK_CONSOLE_EVENT_CHANGED,
 * and returns to the previous menu. Back, or clicking the centre, closes the wheel without choosing anything.
 * NK_CONSOLE_EVENT_BACK is triggered on the radial whenever the wheel closes.
 *
 * @param parent The parent widget.
 * @param label The label of the button that opens the wheel.
 *
 * @return The new radial widget.
 */
NK_API nk_console* nk_console_radial(nk_console* parent, const char* label);

/**
 * Get the index of the radial's highlighted item while the wheel is open, or of the chosen item once it closes.
 *
 * @param radial The radial widget.
 *
 * @return The item index, or -1 when nothing is highlighted, or the wheel was closed without choosing an item.
 */
NK_API int nk_console_radial_selected_index(nk_console* radial);

/**
 * Get the wheel sector that the given direction points at.
 *
 * Sector 0 is centred straight up, and the sectors continue clockwise.
 *
 * @param x The horizontal direction, positive to the right.
 * @param y The vertical direction, positive downwards.
 * @param count The number of sectors in the wheel.
 *
 * @return The sector index, or -1 when there is no direction or no sectors.
 */
NK_API int nk_console_radial_sector(float x, float y, int count);

/**
 * Render the button that opens the radial's wheel. @return The bounding rect.
 */
NK_API struct nk_rect nk_console_radial_render(nk_console* radial);

/**
 * Render the radial's open wheel and handle its input. Called by the console while the radial is the active parent.
 *
 * @param radial The radial widget.
 *
 * @return The bounds of the wheel.
 */
NK_API struct nk_rect nk_console_radial_render_wheel(nk_console* radial);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_RADIAL_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_RADIAL_IMPLEMENTATION_ONCE
#define NK_CONSOLE_RADIAL_IMPLEMENTATION_ONCE

#ifndef NK_CONSOLE_RADIAL_MAX_ITEMS
/**
 * The maximum number of items shown on a radial menu's wheel. Any further items are ignored.
 */
#define NK_CONSOLE_RADIAL_MAX_ITEMS 8
#endif

#ifndef NK_CONSOLE_RADIAL_INNER_RADIUS
/**
 * The radius of a radial menu's centre, as a fraction of the wheel's radius. Pointing within it highlights nothing.
 */
#define NK_CONSOLE_RADIAL_INNER_RADIUS 0.35f
#endif

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Sine of @p x in radians, using Nuklear's implementation when it is available.
 *
 * @internal
 */
static float nk_console_radial_sin(float x) {
#ifdef NK_SIN
    return (float)NK_SIN(x);
#else
    // Nuklear's implementation isn't in this unit, so wrap to [-pi, pi] and use a parabolic approximation.
    while (x > NK_PI) {
        x -= 2.0f * NK_PI;
    }
    while (x < -NK_PI) {
        x += 2.0f * NK_PI;
    }
    float y = (4.0f / NK_PI) * x - (4.0f / (NK_PI * NK_PI)) * x * (x < 0 ? -x : x);
    return 0.225f * (y * (y < 0 ? -y : y) - y) + y;
#endif
}

/**
 * Cosine of @p x in radians.
 *
 * @internal
 */
static float nk_console_radial_cos(float x) {
#ifdef NK_COS
    return (float)NK_COS(x);
#else
    return nk_console_radial_sin(x + NK_PI_HALF);
#endif
}

/**
 * The angle at the centre of the given sector, in Nuklear's arc angles: radians clockwise from the right.
 *
 * @internal
 */
static float nk_console_radial_sector_angle(int sector, int count) {
    return -NK_PI_HALF + (float)sector * 2.0f * NK_PI / (float)count;
}

/**
 * The number of items shown on the wheel.
 *
 * @internal
 */
static int nk_console_radial_count(nk_console* radial) {
    return NK_MIN((int)cvector_size(radial->children), NK_CONSOLE_RADIAL_MAX_ITEMS);
}

NK_API int nk_console_radial_sector(float x, float y, int count) {
    if (count <= 0 || (x == 0.0f && y == 0.0f)) {
        return -1;
    }

    // The sectors are all the same size, so the direction is in the sector whose centre is closest to it.
    int sector = 0;
    float best = 0.0f;
    for (int i = 0; i < count; i++) {
        float angle = nk_console_radial_sector_angle(i, count);
        float dot = x * nk_console_radial_cos(angle) + y * nk_console_radial_sin(angle);
        if (i == 0 || dot > best) {
            best = dot;
            sector = i;
        }
    }
    return sector;
}

NK_API int nk_console_radial_selected_index(nk_console* radial) {
    NK_ASSERT(radial != NULL);
    NK_ASSERT(radial->data != NULL);
    nk_console_radial_data* data = (nk_console_radial_data*)radial->data;
    return data->selected;
}

/**
 * Get the direction the left analog stick or the d-pad/arrow keys point in.
 *
 * @return nk_true when a direction is given, nk_false otherwise.
 *
 * @internal
 */
static nk_bool nk_console_radial_direction(nk_console* top, float* x, float* y) {
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;

    // Left analog stick
    if (top_data->gamepads != NULL) {
        *x = nk_gamepad_get_axis(top_data->gamepads, top_data->gamepad_num, NK_GAMEPAD_AXIS_LEFT_X);
        *y = nk_gamepad_get_axis(top_data->gamepads, top_data->gamepad_num, NK_GAMEPAD_AXIS_LEFT_Y);
        if (*x * *x + *y * *y > NK_CONSOLE_AXIS_DEADZONE * NK_CONSOLE_AXIS_DEADZONE) {
            return nk_true;
        }
    }

    // Held d-pad buttons or arrow keys, combining them for the diagonals.
    *x = (float)(nk_console_button_down(top, NK_GAMEPAD_BUTTON_RIGHT) - nk_console_button_down(top, NK_GAMEPAD_BUTTON_LEFT));
    *y = (float)(nk_console_button_down(top, NK_GAMEPAD_BUTTON_DOWN) - nk_console_button_down(top, NK_GAMEPAD_BUTTON_UP));
    if (*x != 0.0f || *y != 0.0f) {
        return nk_true;
    }

    // Tapped d-pad buttons or arrow keys, which were released within the frame.
    *x = (float)(nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RIGHT) - nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LEFT));
    *y = (float)(nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_DOWN) - nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_UP));
    return *x != 0.0f || *y != 0.0f;
}

/**
 * Highlight the given item on the wheel, focusing it.
 *
 * @internal
 */
static void nk_console_radial_highlight(nk_console* radial, int index) {
    nk_console_radial_data* data = (nk_console_radial_data*)radial->data;
    data->selected = index;
    if (index >= 0) {
        nk_console_set_active_widget(radial->children[index]);
    }
}

/**
 * Close the wheel, choosing the given item, or nothing when @p index is -1.
 *
 * @internal
 */
static void nk_console_radial_close(nk_console* radial, int index) {
    nk_console_radial_data* data = (nk_console_radial_data*)radial->data;
    data->selected = index;
    nk_console_navigate_back(radial);
    if (index < 0) {
        return;
    }

    // Act on the item like a button: trigger its click event, or open it when it has children of its own.
    nk_console* item = radial->children[index];
    if (nk_console_trigger_event(item, NK_CONSOLE_EVENT_CLICKED) == nk_false && item->children != NULL) {
        nk_console_set_active_parent(item);
    }
    nk_console_trigger_event(radial, NK_CONSOLE_EVENT_CHANGED);
}

/**
 * Get the colour of the given style item, falling back to @p fallback when it isn't a colour.
 *
 * @internal
 */
static struct nk_color nk_console_radial_color(struct nk_style_item item, struct nk_color fallback) {
    return item.type == NK_STYLE_ITEM_COLOR ? item.data.color : fallback;
}

/**
 * Draw the given text centred on a point.
 *
 * @internal
 */
static void nk_console_radial_draw_text(struct nk_context* ctx, const char* text, int length, float x, float y, struct nk_color bg, struct nk_color fg) {
    const struct nk_user_font* font = ctx->style.font;
    if (text == NULL || font == NULL) {
        return;
    }
    if (length <= 0) {
        length = nk_strlen(text);
    }
    float width = font->width(font->userdata, font->height, text, length);
    nk_draw_text(nk_window_get_canvas(ctx), nk_rect(x - width * 0.5f, y - font->height * 0.5f, width, font->height), text, length, font, bg, fg);
}

/**
 * Draw the wheel.
 *
 * @internal
 */
static void nk_console_radial_draw(nk_console* radial, int count, float cx, float cy, float radius, float inner) {
    nk_console_radial_data* data = (nk_console_radial_data*)radial->data;
    struct nk_context* ctx = radial->ctx;
    struct nk_command_buffer* canvas = nk_window_get_canvas(ctx);
    const struct nk_style_button* style = &ctx->style.button;
    struct nk_color background = nk_console_radial_color(ctx->style.window.fixed_background, ctx->style.window.background);
    struct nk_color normal = nk_console_radial_color(style->normal, background);
    struct nk_color hover = nk_console_radial_color(style->hover, normal);
    float border = NK_MAX(style->border, 1.0f);
    float step = 2.0f * NK_PI / (float)NK_MAX(count, 1);

    // Segments
    for (int i = 0; i < count; i++) {
        float angle = nk_console_radial_sector_angle(i, count);
        nk_fill_arc(canvas, cx, cy, radius, angle - step * 0.5f, angle + step * 0.5f, i == data->selected ? hover : normal);
    }

    // Segment dividers, and the outer edge.
    for (int i = 0; count > 1 && i < count; i++) {
        float angle = nk_console_radial_sector_angle(i, count) - step * 0.5f;
        float dx = nk_console_radial_cos(angle);
        float dy = nk_console_radial_sin(angle);
        nk_stroke_line(canvas, cx + dx * inner, cy + dy * inner, cx + dx * radius, cy + dy * radius, border, style->border_color);
    }
    nk_stroke_circle(canvas, nk_rect(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f), border, style->border_color);

    // Labels, placed midway along each segment.
    float label_radius = (radius + inner) * 0.5f;
    for (int i = 0; i < count; i++) {
        nk_console* item = radial->children[i];
        float angle = nk_console_radial_sector_angle(i, count);
        struct nk_color text = i == data->selected ? style->text_hover : style->text_normal;
        if (!nk_console_selectable(item)) {
            text.a = (nk_byte)(text.a / 2);
        }
        nk_console_radial_draw_text(ctx, item->label, item->label_length, cx + nk_console_radial_cos(angle) * label_radius, cy + nk_console_radial_sin(angle) * label_radius, i == data->selected ? hover : normal, text);
    }

    // The centre shows the highlighted item's label, or the radial's own.
    nk_fill_circle(canvas, nk_rect(cx - inner, cy - inner, inner * 2.0f, inner * 2.0f), background);
    nk_stroke_circle(canvas, nk_rect(cx - inner, cy - inner, inner * 2.0f, inner * 2.0f), border, style->border_color);
    nk_console* centre = data->selected >= 0 ? radial->children[data->selected] : radial;
    nk_console_radial_draw_text(ctx, centre->label, centre->label_length, cx, cy, background, ctx->style.text.color);
}

NK_API struct nk_rect nk_console_radial_render_wheel(nk_console* radial) {
    NK_ASSERT(radial != NULL);
    NK_ASSERT(radial->data != NULL);
    nk_console_radial_data* data = (nk_console_radial_data*)radial->data;
    struct nk_context* ctx = radial->ctx;
    nk_console* top = nk_console_get_top(radial);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;

    // Apply the radial's own style, as the console renders the wheel in its place.
    struct nk_style saved_style;
    nk_bool style_pushed = nk_console_style_begin(radial, &saved_style);

    // Start with nothing highlighted whenever the wheel opens.
    if (!data->open) {
        data->open = nk_true;
        data->selected = -1;
    }

    // Lay out a square wheel, as large as the window allows.
    struct nk_rect content = nk_window_get_content_region(ctx);
    float size = NK_MAX(NK_MIN(content.w, content.h) - ctx->style.window.spacing.y * 2.0f, 32.0f);
    nk_layout_row_dynamic(ctx, size, 1);
    struct nk_rect bounds;
    enum nk_widget_layout_states state = nk_widget(&bounds, ctx);
    float cx = bounds.x + bounds.w * 0.5f;
    float cy = bounds.y + bounds.h * 0.5f;
    float radius = NK_MIN(bounds.w, bounds.h) * 0.5f - 1.0f;
    float inner = radius * NK_CONSOLE_RADIAL_INNER_RADIUS;
    int count = nk_console_radial_count(radial);

    // The highlighted item may have been freed since the last frame.
    if (data->selected >= count) {
        data->selected = -1;
    }

    if (!top_data->input_processed) {
        struct nk_input* in = &ctx->input;
        float x, y;

        // Highlight with the analog stick, d-pad or arrow keys.
        if (nk_console_radial_direction(top, &x, &y)) {
            nk_console_radial_highlight(radial, nk_console_radial_sector(x, y, count));
            top_data->input_processed = nk_true;
        }
        // Highlight with the mouse, relative to the centre. The centre highlights nothing.
        else if (nk_input_is_mouse_moved(in) && nk_input_is_mouse_hovering_rect(in, bounds)) {
            x = in->mouse.pos.x - cx;
            y = in->mouse.pos.y - cy;
            float distance = x * x + y * y;
            if (distance <= radius * radius) {
                nk_console_radial_highlight(radial, distance > inner * inner ? nk_console_radial_sector(x, y, count) : -1);
            }
        }

        // Back cancels.
        if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_B)) {
            nk_console_radial_close(radial, -1);
        }
        // A or Enter chooses the highlighted item.
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_A)) {
            if (data->selected >= 0 && data->selected < count && nk_console_selectable(radial->children[data->selected])) {
                nk_console_radial_close(radial, data->selected);
            }
            top_data->input_processed = nk_true;
        }
        // Clicking chooses the item under the mouse, while clicking the centre cancels.
        else if (nk_input_is_mouse_released(in, NK_BUTTON_LEFT) && nk_input_is_mouse_click_in_rect(in, NK_BUTTON_LEFT, bounds)) {
            x = in->mouse.pos.x - cx;
            y = in->mouse.pos.y - cy;
            float distance = x * x + y * y;
            if (distance <= inner * inner) {
                nk_console_radial_close(radial, -1);
            }
            else if (distance <= radius * radius) {
                int index = nk_console_radial_sector(x, y, count);
                if (index >= 0 && nk_console_selectable(radial->children[index])) {
                    nk_console_radial_close(radial, index);
                }
            }
            top_data->input_processed = nk_true;
        }
    }

    if (state != NK_WIDGET_INVALID) {
        nk_console_radial_draw(radial, count, cx, cy, radius, inner);
    }

    // Show the highlighted item's tooltip while the wheel stays open.
    if (top_data->active_parent == radial && data->selected >= 0 && data->selected < count) {
        nk_console_check_tooltip(radial->children[data->selected]);
    }

    nk_console_style_end(radial, &saved_style, style_pushed);
    return bounds;
}

NK_API struct nk_rect nk_console_radial_render(nk_console* radial) {
    // The button is only displayed while the wheel is closed.
    nk_console_radial_data* data = (nk_console_radial_data*)radial->data;
    NK_ASSERT(data != NULL);
    data->open = nk_false;
    return nk_console_button_render(radial);
}

NK_API nk_console* nk_console_radial(nk_console* parent, const char* label) {
    // Create the widget data.
    nk_console_radial_data* data = (nk_console_radial_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_radial_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_radial_data));
    data->selected = -1;

    nk_console* radial = nk_console_label(parent, label);
    radial->type = NK_CONSOLE_RADIAL;
    radial->data = (void*)data;
    radial->selectable = nk_true;
    radial->columns = 1;
    radial->render = nk_console_radial_render;
    return radial;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_RADIAL_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
