#ifndef NK_CONSOLE_CARD_H__
#define NK_CONSOLE_CARD_H__

/**
 * Data associated with a Card widget.
 */
typedef struct nk_console_card_data {
    nk_console_button_data button; /** The button data. Kept first, so that the button functions work on cards. */
    const char* subtitle; /** The line of text displayed below the title. */
} nk_console_card_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add a card widget to @p parent: a tall, selectable tile with a title and a subtitle line below it.
 *
 * A card is a button, so clicking it triggers NK_CONSOLE_EVENT_CLICKED, and widgets added to it make up a menu
 * that is shown when it is clicked. The button functions, like nk_console_button_set_image(), work on cards.
 * Use nk_console_set_height() to change how tall the card is.
 *
 * @param parent Where the card should be placed.
 * @param title The title of the card.
 * @param subtitle The line of text displayed below the title, or NULL for none. The string must outlive the card.
 *
 * @return The new card widget.
 */
NK_API nk_console* nk_console_card(nk_console* parent, const char* title, const char* subtitle);

/**
 * Add a card widget with an image displayed on its left side.
 *
 * @param parent Where the card should be placed.
 * @param title The title of the card.
 * @param subtitle The line of text displayed below the title, or NULL for none. The string must outlive the card.
 * @param image The image to display, scaled to a square as tall as the card's content.
 *
 * @return The new card widget.
 *
 * @see nk_console_card()
 */
NK_API nk_console* nk_console_card_image(nk_console* parent, const char* title, const char* subtitle, struct nk_image image);

/**
 * Set the line of text displayed below the card's title.
 *
 * @param card The card widget.
 * @param subtitle The new subtitle, or NULL for none. The string must outlive the card.
 */
NK_API void nk_console_card_set_subtitle(nk_console* card, const char* subtitle);

/**
 * Get the line of text displayed below the card's title.
 *
 * @param card The card widget.
 *
 * @return The subtitle, or NULL when there is none.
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
        content.x += size + style->padding.x;
        content.w -= size + style->padding.x;
        if (content.w <= 0.0f) {
            return;
        }
    }

    // The button applies its focus highlight and disabled fade to its text color, so follow it.
    struct nk_color title_color = nk_rgb_factor(style->text_normal, style->color_factor_text);
    struct nk_color subtitle_color = title_color;
    subtitle_color.a = (nk_byte)(title_color.a * 3 / 4);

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
}

NK_API nk_console* nk_console_card(nk_console* parent, const char* title, const char* subtitle) {
    nk_console_card_data* data = (nk_console_card_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_card_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_card_data));
    data->button.draw = nk_console_card_draw;
    data->subtitle = subtitle;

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

NK_API nk_console* nk_console_card_image(nk_console* parent, const char* title, const char* subtitle, struct nk_image image) {
    nk_console* card = nk_console_card(parent, title, subtitle);
    if (card == NULL) return NULL;
    nk_console_button_set_image(card, image);
    return card;
}

NK_API void nk_console_card_set_subtitle(nk_console* card, const char* subtitle) {
    NK_ASSERT(card != NULL);
    NK_ASSERT(card->type == NK_CONSOLE_CARD);
    NK_ASSERT(card->data != NULL);
    nk_console_card_data* data = (nk_console_card_data*)card->data;
    data->subtitle = subtitle;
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
