#ifndef NK_CONSOLE_CARD_H__
#define NK_CONSOLE_CARD_H__

/**
 * Data associated with a Card widget.
 */
typedef struct nk_console_card_data {
    nk_console_button_data button; /** The button data. Kept first, so that the button functions work on cards. */
    char* subtitle; /** A copy of the line of text displayed below the title. */
} nk_console_card_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add a card widget to @p parent: a tall, selectable tile with a title and a subtitle line below it.
 *
 * A card is a button, so clicking it triggers NK_CONSOLE_EVENT_CLICKED, and widgets added to it make up a menu
 * that is shown when it is clicked. nk_console_button_set_image() displays an image on the left side, scaled to a
 * square as tall as the card's content. Symbols set with nk_console_button_set_symbol() aren't displayed.
 * Use nk_console_set_height() to change how tall the card is.
 *
 * @param parent Where the card should be placed.
 * @param title The title of the card.
 * @param subtitle The line of text displayed below the title, or NULL for none. The string is copied.
 *
 * @return The new card widget.
 */
NK_API nk_console* nk_console_card(nk_console* parent, const char* title, const char* subtitle);

/**
 * Set the line of text displayed below the card's title.
 *
 * @param card The card widget.
 * @param subtitle The new subtitle, or NULL for none. The string is copied.
 */
NK_API void nk_console_card_set_subtitle(nk_console* card, const char* subtitle);

/**
 * Get the line of text displayed below the card's title.
 *
 * @param card The card widget.
 *
 * @return The subtitle, or NULL when there is none. Only valid until the subtitle changes, or the card is freed.
 */
NK_API const char* nk_console_card_get_subtitle(nk_console* card);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_CARD_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_CARD_IMPLEMENTATION_ONCE
#define NK_CONSOLE_CARD_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Draw one line of the card's text, aligned within the given bounds.
 */
static void nk_console_card_draw_text(struct nk_command_buffer* canvas, struct nk_rect bounds, const char* text, int length, const struct nk_user_font* font, struct nk_color color, nk_flags alignment) {
    if (text == NULL || length <= 0) {
        return;
    }

    // Align the text when it fits. Otherwise, nk_draw_text() clamps it to the bounds.
    float width = font->width(font->userdata, font->height, text, length);
    if (width < bounds.w) {
        if (alignment & NK_TEXT_ALIGN_CENTERED) {
            bounds.x += (bounds.w - width) / 2.0f;
        }
        else if (alignment & NK_TEXT_ALIGN_RIGHT) {
            bounds.x += bounds.w - width;
        }
    }

    nk_draw_text(canvas, bounds, text, length, font, nk_rgba(0, 0, 0, 0), color);
}

/**
 * Draw the card's image, title and subtitle over its button frame.
 *
 * @see nk_console_button_data::draw
 */
static void nk_console_card_draw(nk_console* card, struct nk_rect bounds) {
    nk_console_card_data* data = (nk_console_card_data*)card->data;
    NK_ASSERT(data != NULL);

    struct nk_context* ctx = card->ctx;
    const struct nk_style_button* style = &ctx->style.button;
    const struct nk_user_font* font = ctx->style.font;
    struct nk_command_buffer* canvas = nk_window_get_canvas(ctx);
    if (font == NULL || canvas == NULL) {
        return;
    }

    // Keep within the button's border and padding.
    struct nk_rect content = nk_rect(
        bounds.x + style->border + style->padding.x,
        bounds.y + style->border + style->padding.y,
        bounds.w - (style->border + style->padding.x) * 2.0f,
        bounds.h - (style->border + style->padding.y) * 2.0f);
    if (content.w <= 0.0f || content.h <= 0.0f) {
        return;
    }

    // The image is a square on the left side.
    if (data->button.has_image) {
        float size = NK_MIN(content.w, content.h);
        nk_draw_image(canvas, nk_rect(content.x, content.y, size, size), &data->button.image, nk_rgb_factor(nk_rgb(255, 255, 255), style->color_factor_background));
        content.x += size;
        content.w -= size;
    }

    // Leave half a line of space beside the text, like above and below it.
    content.x += font->height / 2.0f;
    content.w -= font->height;
    if (content.w <= 0.0f) {
        return;
    }

    // The button applies its focus highlight and disabled fade to its text color, so follow it.
    struct nk_color title_color = nk_rgb_factor(style->text_normal, style->color_factor_text);
    struct nk_color subtitle_color = title_color;
    subtitle_color.a = (nk_byte)(title_color.a * 3 / 4);

    // Nuklear lets the last glyph of a clamped text overflow, so clip the text to the visible part of the card.
    struct nk_rect clip = canvas->clip;
    float left = NK_MAX(content.x, clip.x);
    float top = NK_MAX(content.y, clip.y);
    float right = NK_MIN(content.x + content.w, clip.x + clip.w);
    float bottom = NK_MIN(content.y + content.h, clip.y + clip.h);
    nk_push_scissor(canvas, nk_rect(left, top, NK_MAX(right - left, 0.0f), NK_MAX(bottom - top, 0.0f)));

    // Center the title and the subtitle vertically.
    nk_bool has_subtitle = data->subtitle != NULL && data->subtitle[0] != '\0';
    float text_height = has_subtitle ? font->height * 2.0f + style->padding.y : font->height;
    float y = content.y + (content.h - text_height) / 2.0f;

    int title_length = card->label_length > 0 ? card->label_length : (card->label != NULL ? nk_strlen(card->label) : 0);
    nk_console_card_draw_text(canvas, nk_rect(content.x, y, content.w, font->height), card->label, title_length, font, title_color, card->alignment);

    if (has_subtitle) {
        y += font->height + style->padding.y;
        nk_console_card_draw_text(canvas, nk_rect(content.x, y, content.w, font->height), data->subtitle, nk_strlen(data->subtitle), font, subtitle_color, card->alignment);
    }

    nk_push_scissor(canvas, clip);
}

/**
 * Free the copy of the subtitle.
 */
static void nk_console_card_event_destroyed(nk_console* card, void* user_data) {
    NK_UNUSED(user_data);
    nk_console_card_set_subtitle(card, NULL);
}

NK_API nk_console* nk_console_card(nk_console* parent, const char* title, const char* subtitle) {
    nk_console_card_data* data = (nk_console_card_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_card_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_card_data));
    data->button.draw = nk_console_card_draw;

    // Build on the button, replacing its data with the card's, which starts with the button data.
    nk_console* card = nk_console_button(parent, title);
    if (card == NULL) {
        NK_CONSOLE_FREE(nk_handle_id(0), data);
        return NULL;
    }
    NK_CONSOLE_FREE(nk_handle_id(0), card->data);
    card->data = (void*)data;
    card->type = NK_CONSOLE_CARD;
    card->alignment = NK_TEXT_LEFT;
    nk_console_card_set_subtitle(card, subtitle);
    nk_console_add_event(card, NK_CONSOLE_EVENT_DESTROYED, &nk_console_card_event_destroyed);

    // Make room for the title and the subtitle, with half a line of space above and below them.
    const struct nk_style* style = nk_console_get_style(card);
    if (style == NULL) {
        style = &card->ctx->style;
    }
    if (style->font != NULL) {
        card->height = (int)(style->font->height * 3.0f + (style->button.border + style->button.padding.y) * 2.0f);
    }

    return card;
}

NK_API void nk_console_card_set_subtitle(nk_console* card, const char* subtitle) {
    NK_ASSERT(card != NULL);
    NK_ASSERT(card->type == NK_CONSOLE_CARD);
    NK_ASSERT(card->data != NULL);
    nk_console_card_data* data = (nk_console_card_data*)card->data;
    nk_console_string_set(&data->subtitle, subtitle, 0);
}

NK_API const char* nk_console_card_get_subtitle(nk_console* card) {
    NK_ASSERT(card != NULL);
    NK_ASSERT(card->type == NK_CONSOLE_CARD);
    NK_ASSERT(card->data != NULL);
    nk_console_card_data* data = (nk_console_card_data*)card->data;
    return data->subtitle;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_CARD_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
