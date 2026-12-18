#ifndef NK_CONSOLE_DATETIME_H__
#define NK_CONSOLE_DATETIME_H__

#ifndef NK_CONSOLE_DATE_YEAR_MIN
/**
 * The lowest year a Date widget can be set to. Define this before including nuklear_console.h to override it.
 */
#define NK_CONSOLE_DATE_YEAR_MIN 1
#endif

#ifndef NK_CONSOLE_DATE_YEAR_MAX
/**
 * The highest year a Date widget can be set to. Define this before including nuklear_console.h to override it.
 */
#define NK_CONSOLE_DATE_YEAR_MAX 9999
#endif

/**
 * Data for Date and Time widgets.
 */
typedef struct nk_console_datetime_data {
    int* values[3]; /** The fields: year, month and day for dates, or hour, minute and second for times. */
    int count; /** How many fields are shown, either 2 or 3. */
    int selected; /** The index of the field being edited. */
    nk_bool editing; /** Whether up/down change the selected field, rather than moving focus. */
} nk_console_datetime_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add a date picker widget, displayed as YYYY-MM-DD.
 *
 * Press A to edit it, left/right to select the year, month or day, up/down to change it, and A or Back when done.
 *
 * @param parent The parent widget.
 * @param label The label displayed next to the date, or NULL.
 * @param year Pointer to the year, clamped to NK_CONSOLE_DATE_YEAR_MIN and NK_CONSOLE_DATE_YEAR_MAX.
 * @param month Pointer to the month, from 1 to 12.
 * @param day Pointer to the day of the month, from 1 to the number of days in the month.
 *
 * @return The new date widget.
 */
NK_API nk_console* nk_console_date(nk_console* parent, const char* label, int* year, int* month, int* day);

/**
 * Add a time picker widget, displayed as HH:MM or HH:MM:SS.
 *
 * Press A to edit it, left/right to select the hour, minute or second, up/down to change it, and A or Back when done.
 *
 * @param parent The parent widget.
 * @param label The label displayed next to the time, or NULL.
 * @param hour Pointer to the hour, from 0 to 23.
 * @param minute Pointer to the minute, from 0 to 59.
 * @param second Pointer to the second, from 0 to 59, or NULL to hide the seconds.
 *
 * @return The new time widget.
 */
NK_API nk_console* nk_console_time(nk_console* parent, const char* label, int* hour, int* minute, int* second);

/** Render the date or time widget. @return The bounding rect. */
NK_API struct nk_rect nk_console_datetime_render(nk_console* console);

/** Return nk_true if @p year is a leap year in the Gregorian calendar. */
NK_API nk_bool nk_console_date_is_leap_year(int year);

/** Return the number of days in @p month (1 to 12) of @p year, or 0 for an invalid month. */
NK_API int nk_console_date_days_in_month(int year, int month);

/** Clamp the given date to a valid one, limiting the day to the length of the month. NULL pointers are ignored. */
NK_API void nk_console_date_clamp(int* year, int* month, int* day);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_DATETIME_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_DATETIME_IMPLEMENTATION_ONCE
#define NK_CONSOLE_DATETIME_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

NK_API nk_bool nk_console_date_is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

NK_API int nk_console_date_days_in_month(int year, int month) {
    switch (month) {
        case 2:
            return nk_console_date_is_leap_year(year) ? 29 : 28;
        case 4:
        case 6:
        case 9:
        case 11:
            return 30;
        case 1:
        case 3:
        case 5:
        case 7:
        case 8:
        case 10:
        case 12:
            return 31;
        default:
            return 0;
    }
}

NK_API void nk_console_date_clamp(int* year, int* month, int* day) {
    if (year != NULL) {
        *year = NK_CLAMP(NK_CONSOLE_DATE_YEAR_MIN, *year, NK_CONSOLE_DATE_YEAR_MAX);
    }
    if (month != NULL) {
        *month = NK_CLAMP(1, *month, 12);
    }
    if (day != NULL) {
        int days = (year != NULL && month != NULL) ? nk_console_date_days_in_month(*year, *month) : 31;
        *day = NK_CLAMP(1, *day, days);
    }
}

/**
 * Wrap @p value around to stay within @p min and @p max, inclusive.
 */
static int nk_console_datetime_wrap(int value, int min, int max) {
    int range = max - min + 1;
    value = (value - min) % range;
    if (value < 0) {
        value += range;
    }
    return value + min;
}

/**
 * Get the range of values the given field of the widget can have.
 */
static void nk_console_datetime_range(nk_console* console, int field, int* min, int* max) {
    nk_console_datetime_data* data = (nk_console_datetime_data*)console->data;
    if (console->type == NK_CONSOLE_DATE) {
        switch (field) {
            case 0:
                *min = NK_CONSOLE_DATE_YEAR_MIN;
                *max = NK_CONSOLE_DATE_YEAR_MAX;
                break;
            case 1:
                *min = 1;
                *max = 12;
                break;
            default:
                *min = 1;
                *max = nk_console_date_days_in_month(*data->values[0], *data->values[1]);
                break;
        }
    }
    else {
        *min = 0;
        *max = field == 0 ? 23 : 59;
    }
}

/**
 * Change the selected field by @p delta, wrapping around, and keep the day within the month.
 */
static void nk_console_datetime_step(nk_console* console, int delta) {
    nk_console_datetime_data* data = (nk_console_datetime_data*)console->data;

    // Start from a valid date, in case the values were changed elsewhere.
    if (console->type == NK_CONSOLE_DATE) {
        nk_console_date_clamp(data->values[0], data->values[1], data->values[2]);
    }

    int min = 0;
    int max = 0;
    nk_console_datetime_range(console, data->selected, &min, &max);
    int* value = data->values[data->selected];
    *value = nk_console_datetime_wrap(*value + delta, min, max);

    // Changing the year or month may leave the day past the end of the month.
    if (console->type == NK_CONSOLE_DATE) {
        nk_console_date_clamp(data->values[0], data->values[1], data->values[2]);
    }

    nk_console_trigger_event(console, NK_CONSOLE_EVENT_CHANGED);
}

/**
 * Write @p value into @p buffer, zero-padded to @p width digits.
 *
 * @return The number of characters written.
 */
static int nk_console_datetime_format_int(char* buffer, int value, int width) {
    char digits[12];
    int count = 0;
    unsigned int magnitude = value < 0 ? 0u - (unsigned int)value : (unsigned int)value;
    do {
        digits[count++] = (char)('0' + magnitude % 10);
        magnitude /= 10;
    } while (magnitude > 0);
    while (count < width && count < (int)sizeof(digits)) {
        digits[count++] = '0';
    }

    int length = 0;
    if (value < 0) {
        buffer[length++] = '-';
    }
    while (count > 0) {
        buffer[length++] = digits[--count];
    }
    return length;
}

NK_API struct nk_rect nk_console_datetime_render(nk_console* console) {
    nk_console_datetime_data* data = (nk_console_datetime_data*)console->data;
    NK_ASSERT(data != NULL);

    nk_console* top = nk_console_get_top(console);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    struct nk_context* ctx = console->ctx;

    nk_console_layout_widget(console);

    // Leave edit mode when the widget loses focus or is disabled.
    nk_bool active = nk_console_is_active_widget(console);
    if (!active || console->disabled) {
        data->editing = nk_false;
    }

    // Handle the input.
    if (active && !console->disabled && !top_data->input_processed) {
        if (data->editing) {
            if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_A) || nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_B)) {
                data->editing = nk_false;
                top_data->input_processed = nk_true;
            }
            else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LEFT)) {
                data->selected = nk_console_datetime_wrap(data->selected - 1, 0, data->count - 1);
                top_data->input_processed = nk_true;
            }
            else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RIGHT)) {
                data->selected = nk_console_datetime_wrap(data->selected + 1, 0, data->count - 1);
                top_data->input_processed = nk_true;
            }
            else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_UP)) {
                nk_console_datetime_step(console, 1);
                top_data->input_processed = nk_true;
            }
            else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_DOWN)) {
                nk_console_datetime_step(console, -1);
                top_data->input_processed = nk_true;
            }
        }
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_A)) {
            data->editing = nk_true;
            top_data->input_processed = nk_true;
        }
    }

    // Display the label
    if (console->label != NULL && nk_strlen(console->label) > 0) {
        if (!active) {
            nk_widget_disable_begin(ctx);
        }
        nk_label(ctx, console->label, NK_TEXT_LEFT);
        if (!active) {
            nk_widget_disable_end(ctx);
        }
    }

    struct nk_rect widget_bounds = nk_layout_widget_bounds(ctx);

    // Build the text, remembering where each field is.
    char text[64];
    int starts[3];
    int lengths[3];
    int text_length = 0;
    char separator = console->type == NK_CONSOLE_DATE ? '-' : ':';
    for (int i = 0; i < data->count; i++) {
        if (i > 0) {
            text[text_length++] = separator;
        }
        starts[i] = text_length;
        lengths[i] = nk_console_datetime_format_int(text + text_length, *data->values[i], (console->type == NK_CONSOLE_DATE && i == 0) ? 4 : 2);
        text_length += lengths[i];
    }

    if (console->disabled) {
        nk_widget_disable_begin(ctx);
    }

    struct nk_rect bounds;
    enum nk_widget_layout_states state = nk_widget(&bounds, ctx);
    if (state != NK_WIDGET_INVALID) {
        struct nk_command_buffer* out = nk_window_get_canvas(ctx);
        const struct nk_style_button* style = &ctx->style.button;
        const struct nk_user_font* font = ctx->style.font;

        // Background
        const struct nk_style_item* background = active ? &style->hover : &style->normal;
        switch (background->type) {
            case NK_STYLE_ITEM_IMAGE:
                nk_draw_image(out, bounds, &background->data.image, nk_rgb_factor(nk_white, style->color_factor_background));
                break;
            case NK_STYLE_ITEM_NINE_SLICE:
                nk_draw_nine_slice(out, bounds, &background->data.slice, nk_rgb_factor(nk_white, style->color_factor_background));
                break;
            case NK_STYLE_ITEM_COLOR:
                nk_fill_rect(out, bounds, style->rounding, nk_rgb_factor(background->data.color, style->color_factor_background));
                nk_stroke_rect(out, bounds, style->rounding, style->border, nk_rgb_factor(style->border_color, style->color_factor_background));
                break;
        }

        // Centered text
        struct nk_color text_color = nk_rgb_factor(active ? style->text_hover : style->text_normal, style->color_factor_text);
        float text_width = font->width(font->userdata, font->height, text, text_length);
        struct nk_rect text_bounds = nk_rect(bounds.x + (bounds.w - text_width) / 2.0f, bounds.y + (bounds.h - font->height) / 2.0f, text_width, font->height);
        nk_draw_text(out, text_bounds, text, text_length, font, nk_rgba(0, 0, 0, 0), text_color);

        // Highlight the selected field while editing.
        if (data->editing) {
            int selected = data->selected;
            float field_x = text_bounds.x + font->width(font->userdata, font->height, text, starts[selected]);
            float field_width = font->width(font->userdata, font->height, text + starts[selected], lengths[selected]);
            struct nk_rect field_bounds = nk_rect(field_x, text_bounds.y, field_width, text_bounds.h);
            nk_fill_rect(out, nk_rect(field_x - 2, bounds.y + style->border, field_width + 4, bounds.h - style->border * 2), 0, ctx->style.edit.selected_normal);
            nk_draw_text(out, field_bounds, text + starts[selected], lengths[selected], font, ctx->style.edit.selected_normal, ctx->style.edit.selected_text_normal);
        }

        // Clicking a field focuses the widget and edits that field.
        if (state == NK_WIDGET_VALID && !console->disabled && !top_data->input_processed && nk_input_mouse_clicked(&ctx->input, NK_BUTTON_LEFT, bounds)) {
            nk_console_set_active_widget(console);
            data->editing = nk_true;
            data->selected = data->count - 1;
            for (int i = 0; i < data->count - 1; i++) {
                if (ctx->input.mouse.pos.x < text_bounds.x + font->width(font->userdata, font->height, text, starts[i] + lengths[i])) {
                    data->selected = i;
                    break;
                }
            }
            top_data->input_processed = nk_true;
        }
    }

    if (console->disabled) {
        nk_widget_disable_end(ctx);
    }

    // Allow switching up/down in widgets, except while editing.
    if (nk_console_is_active_widget(console)) {
        if (!data->editing) {
            nk_console_check_up_down(console);
        }
        nk_console_check_tooltip(console);
    }

    return widget_bounds;
}

/**
 * Create a Date or Time widget with the given fields.
 */
static nk_console* nk_console_datetime(nk_console* parent, const char* label, nk_console_widget_type type, int* first, int* second, int* third) {
    nk_console_datetime_data* data = (nk_console_datetime_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_datetime_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_datetime_data));
    data->values[0] = first;
    data->values[1] = second;
    data->values[2] = third;
    data->count = third != NULL ? 3 : 2;

    nk_console* widget = nk_console_label(parent, label);
    widget->render = &nk_console_datetime_render;
    widget->type = type;
    widget->selectable = nk_true;
    widget->data = (void*)data;
    widget->columns = label != NULL ? 2 : 1;
    return widget;
}

NK_API nk_console* nk_console_date(nk_console* parent, const char* label, int* year, int* month, int* day) {
    NK_ASSERT(year != NULL);
    NK_ASSERT(month != NULL);
    NK_ASSERT(day != NULL);
    nk_console_date_clamp(year, month, day);
    return nk_console_datetime(parent, label, NK_CONSOLE_DATE, year, month, day);
}

NK_API nk_console* nk_console_time(nk_console* parent, const char* label, int* hour, int* minute, int* second) {
    NK_ASSERT(hour != NULL);
    NK_ASSERT(minute != NULL);
    *hour = NK_CLAMP(0, *hour, 23);
    *minute = NK_CLAMP(0, *minute, 59);
    if (second != NULL) {
        *second = NK_CLAMP(0, *second, 59);
    }
    return nk_console_datetime(parent, label, NK_CONSOLE_TIME, hour, minute, second);
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_DATETIME_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
