#ifndef NK_CONSOLE_RADIAL_H__
#define NK_CONSOLE_RADIAL_H__

/**
 * Data for Radial widgets.
 */
typedef struct nk_console_radial_data {
    nk_console_button_data button; /* Inherited from button */
    int selected; /** The highlighted item while open, or the chosen item once closed. -1 when there is none. */
    nk_bool open; /** Internal: whether the wheel was displayed, so that it resets its highlight when reopened. */
    int held; /** Internal: the d-pad buttons or arrow keys that were held in the last frame, as a bitmask. */
    float release_timer; /** Internal: seconds until the buttons that are still held apply, after releasing another. */
} nk_console_radial_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add a radial quick-select menu to @p parent: a button that opens a wheel of up to NK_CONSOLE_RADIAL_MAX_ITEMS items.
 *
 * Add buttons or checkboxes to the returned widget as its items. Hidden items are left off of the wheel. While it is
 * open, either analog stick, the d-pad or arrow keys (combine two for diagonals), or the mouse highlight an item.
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
 * Render the button that opens the radial's wheel. @return The bounding rect.
 */
NK_API struct nk_rect nk_console_radial_render(nk_console* radial);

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
 * Get the index of the item shown in the given sector, skipping hidden items, or -1 when there is none.
 *
 * @internal
 */
static int nk_console_radial_item(nk_console* radial, int sector) {
    for (int i = 0; sector >= 0 && i < (int)cvector_size(radial->children); i++) {
        if (nk_console_is_visible(radial->children[i]) && sector-- == 0) {
            return i;
        }
    }
    return -1;
}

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
 *
 * @internal
 */
static int nk_console_radial_sector(float x, float y, int count) {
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
 * Get the direction to highlight, from the analog sticks, or the d-pad or arrow keys.
 *
 * @return nk_true when a direction is given, nk_false otherwise.
 *
 * @internal
 */
static nk_bool nk_console_radial_direction(nk_console* radial, float* x, float* y) {
    nk_console_radial_data* data = (nk_console_radial_data*)radial->data;

    // Analog sticks
    struct nk_gamepads* gamepads = nk_console_get_gamepads(radial);
    int gamepad_num = nk_console_get_gamepad_num(radial);
    for (int axis = NK_GAMEPAD_AXIS_LEFT_X; axis <= NK_GAMEPAD_AXIS_RIGHT_X; axis += 2) {
        *x = nk_gamepad_get_axis(gamepads, gamepad_num, (enum nk_gamepad_axis)axis);
        *y = nk_gamepad_get_axis(gamepads, gamepad_num, (enum nk_gamepad_axis)(axis + 1));
        if (*x * *x + *y * *y > NK_CONSOLE_AXIS_DEADZONE * NK_CONSOLE_AXIS_DEADZONE) {
            return nk_true;
        }
    }

    // D-pad buttons or arrow keys, including those tapped within the frame.
    int held = 0;
    int tapped = 0;
    for (int button = NK_GAMEPAD_BUTTON_UP; button <= NK_GAMEPAD_BUTTON_RIGHT; button++) {
        if (nk_console_button_down(radial, button)) {
            held |= 1 << button;
        }
        else if (nk_console_button_pushed(radial, button)) {
            tapped |= 1 << button;
        }
    }
    tapped &= ~data->held;

    // Pressing applies right away. Releasing waits, as the two buttons of a diagonal are rarely released together.
    nk_bool changed = ((held & ~data->held) | tapped) != 0;
    if (changed) {
        data->release_timer = 0.0f;
    }
    else if (held != data->held) {
        data->release_timer = 0.1f;
    }
    else if (data->release_timer > 0.0f) {
        data->release_timer -= radial->ctx->delta_time_seconds;
        changed = data->release_timer <= 0.0f;
    }
    data->held = held;
    held |= tapped;
    *x = (float)(((held >> NK_GAMEPAD_BUTTON_RIGHT) & 1) - ((held >> NK_GAMEPAD_BUTTON_LEFT) & 1));
    *y = (float)(((held >> NK_GAMEPAD_BUTTON_DOWN) & 1) - ((held >> NK_GAMEPAD_BUTTON_UP) & 1));
    return changed && (*x != 0.0f || *y != 0.0f);
}

/**
 * Highlight the given item on the wheel, focusing it, or nothing when @p index is -1.
 *
 * @internal
 */
static void nk_console_radial_highlight(nk_console* radial, int index) {
    nk_console_radial_data* data = (nk_console_radial_data*)radial->data;
    data->selected = index;
    if (index >= 0) {
        nk_console_set_active_widget(radial->children[index]);
    }
    else {
        nk_console_trigger_event(radial->activeWidget, NK_CONSOLE_EVENT_BLUR);
        radial->activeWidget = NULL;
    }
}

/**
 * Highlight the focused item, whose index changes as items are freed or hidden, and count the items on the wheel.
 *
 * @internal
 */
static int nk_console_radial_update(nk_console* radial) {
    nk_console* item = radial->activeWidget;
    nk_console_radial_highlight(radial, item != NULL && nk_console_is_visible(item) ? nk_console_get_widget_index(item) : -1);

    int count = 0;
    while (count < NK_CONSOLE_RADIAL_MAX_ITEMS && nk_console_radial_item(radial, count) >= 0) {
        count++;
    }
    return count;
}

/**
 * Close the wheel, choosing the given item, or nothing when @p index is -1.
 *
 * @internal
 */
static void nk_console_radial_close(nk_console* radial, int index) {
    nk_console_radial_data* data = (nk_console_radial_data*)radial->data;
    nk_console* item = index >= 0 ? radial->children[index] : NULL;
    data->selected = index;
    nk_console_navigate_back(radial);

    // Leaving may have freed the item.
    for (index = (int)cvector_size(radial->children) - 1; index >= 0 && radial->children[index] != item; index--) {
    }
    if (index < 0) {
        return;
    }

    // Act on the item: toggle a checkbox, trigger its click event, or open it when it has children of its own.
    if (item->type == NK_CONSOLE_CHECKBOX) {
        nk_bool* value = ((nk_console_checkbox_data*)item->data)->value_bool;
        *value = !*value;
        nk_console_trigger_event(item, NK_CONSOLE_EVENT_CHANGED);
    }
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
 * Draw the given text centred on a point, cutting it off when it's wider than @p max_width.
 *
 * @internal
 */
static void nk_console_radial_draw_text(struct nk_context* ctx, const char* text, int length, float x, float y, float max_width, struct nk_color bg, struct nk_color fg) {
    const struct nk_user_font* font = ctx->style.font;
    if (text == NULL || font == NULL) {
        return;
    }
    if (length <= 0) {
        length = nk_strlen(text);
    }
    float width = font->width(font->userdata, font->height, text, length);
    if (width > max_width) {
        // Nuklear includes the character that the width cuts through.
        width = NK_MAX(max_width - font->height, 0.0f);
    }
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
        nk_fill_arc(canvas, cx, cy, radius, angle - step * 0.5f, angle + step * 0.5f, nk_console_radial_item(radial, i) == data->selected ? hover : normal);
    }

    // Segment dividers, in the highlight's colour as the border's is often the same as the segment's, and the outer edge.
    for (int i = 0; count > 1 && i < count; i++) {
        float angle = nk_console_radial_sector_angle(i, count) - step * 0.5f;
        float dx = nk_console_radial_cos(angle);
        float dy = nk_console_radial_sin(angle);
        nk_stroke_line(canvas, cx + dx * inner, cy + dy * inner, cx + dx * radius, cy + dy * radius, border, hover);
    }
    nk_stroke_circle(canvas, nk_rect(cx - radius, cy - radius, radius * 2.0f + 1.0f, radius * 2.0f + 1.0f), border, style->border_color);

    // Labels, placed midway along each segment.
    float label_radius = (radius + inner) * 0.5f;
    for (int i = 0; i < count; i++) {
        int index = nk_console_radial_item(radial, i);
        nk_console* item = radial->children[index];
        float angle = nk_console_radial_sector_angle(i, count);
        struct nk_color text = index == data->selected ? style->text_hover : style->text_normal;
        if (!nk_console_selectable(item)) {
            text.a = (nk_byte)(text.a / 2);
        }
        float dy = nk_console_radial_sin(angle);
        float x = cx + nk_console_radial_cos(angle) * label_radius;
        float y = cy + dy * label_radius;

        // Beside the centre, there's only the width of the ring. There's more room above and below it.
        nk_console_radial_draw_text(ctx, item->label, item->label_length, x, y, (radius - inner) * (1.0f + dy * dy), index == data->selected ? hover : normal, text);

        // Checkboxes show their state above the label.
        if (item->type == NK_CONSOLE_CHECKBOX) {
            float box = ctx->style.font->height;
            struct nk_rect rect = nk_rect(x - box * 0.5f, y - box * 1.75f, box, box);
            nk_stroke_rect(canvas, rect, 0.0f, 1.0f, text);
            if (*((nk_console_checkbox_data*)item->data)->value_bool) {
                nk_fill_rect(canvas, nk_rect(rect.x + box * 0.25f, rect.y + box * 0.25f, box * 0.5f, box * 0.5f), 0.0f, text);
            }
        }
    }

    // The centre shows the highlighted item's label, or the radial's own.
    struct nk_rect bounds = nk_rect(cx - inner, cy - inner, inner * 2.0f + 1.0f, inner * 2.0f + 1.0f);
    nk_fill_circle(canvas, bounds, background);
    nk_stroke_circle(canvas, bounds, border, style->border_color);
    nk_console* centre = data->selected >= 0 ? radial->children[data->selected] : radial;
    nk_console_radial_draw_text(ctx, centre->label, centre->label_length, cx, cy, inner * 2.0f, background, ctx->style.text.color);
}

/**
 * Render the radial's open wheel and handle its input. Called by the console while the radial is the active parent.
 *
 * @internal
 */
static void nk_console_radial_render_wheel(nk_console* radial) {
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
        data->held = 0;
        data->release_timer = 0.0f;
        nk_console_radial_highlight(radial, -1);
    }

    // Lay out a square wheel, as large as the window allows.
    struct nk_rect content = nk_window_get_content_region(ctx);
    float size = NK_MAX(NK_MIN(content.w, content.h) - ctx->style.window.spacing.y * 2.0f, 32.0f);
    nk_layout_row_dynamic(ctx, size, 1);
    struct nk_rect bounds;
    enum nk_widget_layout_states state = nk_widget(&bounds, ctx);

    // Use whole pixels, as rounding separates the outlines from what they surround.
    float cx = (float)(int)(bounds.x + bounds.w * 0.5f);
    float cy = (float)(int)(bounds.y + bounds.h * 0.5f);
    float radius = (float)(int)(NK_MIN(bounds.w, bounds.h) * 0.5f - 1.0f);
    float inner = (float)(int)(radius * NK_CONSOLE_RADIAL_INNER_RADIUS);
    int count = nk_console_radial_update(radial);
    nk_bool input = !top_data->input_processed;
    nk_bool clicked = nk_false;

    if (input) {
        // Find the item under the mouse. The centre has none.
        struct nk_input* in = &ctx->input;
        float x = in->mouse.pos.x - cx;
        float y = in->mouse.pos.y - cy;
        float distance = x * x + y * y;
        nk_bool hovered = distance <= radius * radius && !nk_console_window_is_covered(top);
        clicked = hovered && nk_input_is_mouse_released(in, NK_BUTTON_LEFT) && nk_input_is_mouse_click_in_rect(in, NK_BUTTON_LEFT, bounds);
        int target = distance <= inner * inner ? -1 : nk_console_radial_item(radial, nk_console_radial_sector(x, y, count));

        // The wheel reads the sticks itself, and the triggers aren't directions on it.
        top_data->axis_up_fired = top_data->axis_down_fired = top_data->axis_left_fired = top_data->axis_right_fired = nk_false;

        // Highlight with the analog sticks, d-pad, arrow keys or mouse.
        if (nk_console_radial_direction(radial, &x, &y)) {
            nk_console_radial_highlight(radial, nk_console_radial_item(radial, nk_console_radial_sector(x, y, count)));
            top_data->input_processed = nk_true;
        }
        else if (((hovered && nk_input_is_mouse_moved(in)) || clicked) && target != data->selected) {
            nk_console_radial_highlight(radial, target);
        }

        // The focus events may have changed the items.
        count = nk_console_radial_update(radial);
    }

    if (state != NK_WIDGET_INVALID) {
        nk_console_radial_draw(radial, count, cx, cy, radius, inner);
    }

    // Show the highlighted item's tooltip.
    if (data->selected >= 0) {
        nk_console_check_tooltip(radial->children[data->selected]);
    }

    nk_console_style_end(radial, &saved_style, style_pushed);

    // Back cancels, as does clicking the centre. A, Enter or a click chooses. This comes last, as it may change the items.
    if (input) {
        if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_B) || (clicked && data->selected < 0)) {
            nk_console_radial_close(radial, -1);
        }
        else if (clicked || nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_A)) {
            if (data->selected >= 0 && nk_console_selectable(radial->children[data->selected])) {
                nk_console_radial_close(radial, data->selected);
            }
            top_data->input_processed = nk_true;
        }
    }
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
