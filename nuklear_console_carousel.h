#include "nuklear_console_row.h"

#ifndef NK_CONSOLE_CAROUSEL_H__
#define NK_CONSOLE_CAROUSEL_H__

#ifndef NK_CONSOLE_CAROUSEL_TILE_WIDTH
/**
 * The width of a carousel's tiles, in pixels, when nk_console_carousel() is given a width of 0 or less.
 */
#define NK_CONSOLE_CAROUSEL_TILE_WIDTH 160
#endif

/**
 * Data associated with a Carousel widget.
 */
typedef struct nk_console_carousel_data {
    nk_console_row_data row; /** The row data. Kept first, so that the row functions work on carousels. */
    int tile_width; /** The width of each tile, in pixels. */
    nk_uint scroll_x; /** How far the tiles are scrolled sideways, in pixels. */
    nk_uint scroll_y; /** Unused, as the tiles never scroll vertically. Required by the Nuklear group. */
    nk_bool scroll_to_selected; /** When set, the next render scrolls the focused tile into view. */
} nk_console_carousel_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add a carousel widget to @p parent: a single row of fixed-width tiles that scrolls sideways.
 *
 * Add the tiles to the returned carousel, like nk_console_card(carousel, "Game", "2h ago"). Shows as many tiles as
 * fit, with arrows on the sides when there are more. Left and right move between the tiles, scrolling to keep the focused one in view, while up and down leave the
 * carousel. The mouse wheel scrolls the tiles. Triggers NK_CONSOLE_EVENT_CHANGED when the focused tile changes.
 *
 * The tiles should be widgets that fill the space they're given, like cards, buttons or labels. Containers that lay
 * out rows of their own, like a row or a list view, aren't supported. The carousel is as tall as its tallest tile.
 *
 * @param parent Where the carousel should be placed.
 * @param label The heading displayed above the tiles, or NULL for none.
 * @param tile_width The width of each tile in pixels. 0 or less uses NK_CONSOLE_CAROUSEL_TILE_WIDTH.
 *
 * @return The new carousel widget.
 */
NK_API nk_console* nk_console_carousel(nk_console* parent, const char* label, int tile_width);

/**
 * Get the index of the carousel's focused tile.
 *
 * @param carousel The carousel widget.
 *
 * @return The index of the focused tile within the carousel's children, or -1 when it has no tiles.
 */
NK_API int nk_console_carousel_selected_index(nk_console* carousel);

/**
 * Focus the given tile of the carousel, and scroll it into view.
 *
 * @param carousel The carousel widget.
 * @param index The index of the tile within the carousel's children. Clamped to the available tiles.
 */
NK_API void nk_console_carousel_set_selected_index(nk_console* carousel, int index);

/**
 * Render a carousel widget.
 *
 * @param carousel The carousel widget to render.
 *
 * @return The bounds of the carousel, including its heading.
 */
NK_API struct nk_rect nk_console_carousel_render(nk_console* carousel);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_CAROUSEL_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_CAROUSEL_IMPLEMENTATION_ONCE
#define NK_CONSOLE_CAROUSEL_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Make sure the focused tile exists and can be selected, moving and scrolling to the nearest selectable tile otherwise.
 */
static void nk_console_carousel_validate_selected(nk_console* carousel) {
    nk_console* tile = nk_console_row_active_child(carousel);
    if (tile != NULL && !nk_console_selectable(tile) && nk_console_row_pick_nearest_selectable_child(carousel)) {
        ((nk_console_carousel_data*)carousel->data)->scroll_to_selected = nk_true;
    }
}

/**
 * Draw an arrow on the side of the carousel, pointing in the given direction (-1 for left, 1 for right).
 */
static void nk_console_carousel_draw_arrow(struct nk_context* ctx, struct nk_rect bounds, int direction) {
    struct nk_command_buffer* canvas = nk_window_get_canvas(ctx);
    if (canvas == NULL || ctx->style.font == NULL) {
        return;
    }

    // Draw the arrow over a backdrop, so it stands out from the tiles.
    float size = ctx->style.font->height;
    float x = direction < 0 ? bounds.x : bounds.x + bounds.w - size;
    float y = bounds.y + (bounds.h - size) / 2.0f;
    struct nk_color background = ctx->style.window.background;
    background.a = (nk_byte)(background.a * 3 / 4);
    nk_fill_rect(canvas, nk_rect(x, y, size, size), ctx->style.window.rounding, background);

    float inset = size / 4.0f;
    float tip = direction < 0 ? x + inset : x + size - inset;
    float base = direction < 0 ? x + size - inset : x + inset;
    nk_fill_triangle(canvas, tip, y + size / 2.0f, base, y + inset, base, y + size - inset, ctx->style.text.color);
}

NK_API struct nk_rect nk_console_carousel_render(nk_console* carousel) {
    NK_ASSERT(carousel != NULL);
    NK_ASSERT(carousel->data != NULL);

    nk_console_carousel_data* data = (nk_console_carousel_data*)carousel->data;
    struct nk_context* ctx = carousel->ctx;
    nk_console* top = nk_console_get_top(carousel);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    int count = (int)cvector_size(carousel->children);

    // Move off of a tile that is no longer selectable, such as one that was disabled.
    nk_console_carousel_validate_selected(carousel);
    int original_selected = data->row.activeChild;

    // Consume directional input before the tiles have a chance to.
    if (nk_console_is_active_widget(carousel) && !carousel->disabled) {
        if (!top_data->input_processed) {
            nk_console_row_check_left_right(carousel, top);
            if (top_data->input_processed) {
                data->scroll_to_selected = nk_true;
            }
        }

        // Up and down leave the carousel.
        nk_console_check_up_down(carousel);
    }

    // The heading above the tiles.
    struct nk_rect widget_bounds = nk_rect(0, 0, 0, 0);
    if (carousel->label != NULL) {
        nk_layout_row_dynamic(ctx, 0, 1);
        widget_bounds = nk_layout_widget_bounds(ctx);
        if (carousel->disabled) {
            nk_widget_disable_begin(ctx);
        }
        if (carousel->label_length > 0) {
            nk_text(ctx, carousel->label, carousel->label_length, carousel->alignment);
        }
        else {
            nk_label(ctx, carousel->label, carousel->alignment);
        }
        if (carousel->disabled) {
            nk_widget_disable_end(ctx);
        }
    }

    // The carousel is as tall as its tallest tile, taking each tile's style into account.
    float tile_height = 0.0f;
    int visible_count = 0;
    for (int i = 0; i < count; i++) {
        nk_console* child = carousel->children[i];
        if (child->render == NULL || !nk_console_is_visible(child)) {
            continue;
        }
        visible_count++;
        float child_height = nk_console_layout_height(child);
        if (child_height > tile_height) {
            tile_height = child_height;
        }
    }
    if (tile_height <= 0.0f && ctx->style.font != NULL) {
        tile_height = ctx->style.font->height + ctx->style.text.padding.y * 2.0f + ctx->style.window.min_row_height_padding * 2.0f;
    }

    // The tiles are placed within a group, which scrolls them sideways.
    struct nk_vec2 padding = ctx->style.window.group_padding;
    float tile_width = (float)data->tile_width;
    float step = tile_width + ctx->style.window.spacing.x;
    nk_layout_row_dynamic(ctx, tile_height + padding.y * 2.0f, 1);
    struct nk_rect group_bounds = nk_layout_widget_bounds(ctx);
    struct nk_rect screen_bounds = nk_widget_bounds(ctx);
    if (carousel->label == NULL) {
        widget_bounds = group_bounds;
    }
    else {
        widget_bounds.h = group_bounds.y + group_bounds.h - widget_bounds.y;
    }

    float max_scroll = 0.0f;
    if (nk_group_scrolled_offset_begin(ctx, &data->scroll_x, &data->scroll_y, carousel->label != NULL ? carousel->label : "", NK_WINDOW_NO_SCROLLBAR)) {
        struct nk_panel* layout = ctx->current->layout;
        struct nk_input* input = &ctx->input;
        float content_width = visible_count > 0 ? (float)visible_count * step - ctx->style.window.spacing.x : 0.0f;
        max_scroll = NK_MAX(0.0f, content_width - layout->bounds.w);
        float scroll = (float)data->scroll_x;

        // Only the part of the tiles within the carousel counts.
        nk_bool hovered = nk_input_is_mouse_hovering_rect(input, layout->clip) && !nk_console_window_is_covered(top);

        // The mouse wheel scrolls the tiles, until there are no more and it scrolls the window.
        float wheel = input->mouse.scroll_delta.x != 0.0f ? input->mouse.scroll_delta.x : input->mouse.scroll_delta.y;
        if (wheel != 0.0f && max_scroll > 0.0f && hovered) {
            float target = NK_CLAMP(0.0f, scroll - wheel * step, max_scroll);
            if (target != scroll) {
                scroll = target;
                input->mouse.scroll_delta = nk_vec2(0, 0);
            }
        }

        // Scroll just far enough to show the whole focused tile.
        if (data->scroll_to_selected) {
            int index = 0;
            for (int i = 0; i < data->row.activeChild && i < count; i++) {
                if (carousel->children[i]->render != NULL && nk_console_is_visible(carousel->children[i])) {
                    index++;
                }
            }
            float left = (float)index * step;
            if (left < scroll) {
                scroll = left;
            }
            else if (left + tile_width > scroll + layout->bounds.w) {
                scroll = left + tile_width - layout->bounds.w;
            }
            data->scroll_to_selected = nk_false;
        }
        data->scroll_x = (nk_uint)NK_CLAMP(0.0f, scroll, max_scroll);

        // All the tiles are placed in a single row.
        nk_layout_row_static(ctx, tile_height, data->tile_width, NK_MAX(visible_count, 1));

        // Clicking a tile can free others, so check the size each time.
        for (int i = 0; i < (int)cvector_size(carousel->children); i++) {
            nk_console* child = carousel->children[i];
            if (child->render == NULL || !nk_console_is_visible(child)) {
                continue;
            }

            // Hovering a tile with the mouse focuses it.
            if (!carousel->disabled && !top_data->input_processed && nk_input_is_mouse_moved(input) && nk_console_selectable(child) && hovered && nk_widget_is_hovered(ctx)) {
                data->row.activeChild = i;
                nk_console_set_active_widget(carousel);
            }

            // Let the focused tile know that it is active while rendering.
            carousel->activeWidget = (!carousel->disabled && nk_console_is_active_widget(carousel) && i == data->row.activeChild) ? child : NULL;

            // Tiles are rendered directly rather than through nk_console_render(), so push any of their styles here.
            struct nk_style saved_style;
            nk_bool style_pushed = nk_console_style_begin(child, &saved_style);

            // If the carousel is disabled, then temporarily disable the tile when rendering.
            if (carousel->disabled) {
                nk_bool child_disabled = child->disabled;
                child->disabled = nk_true;
                child->render(child);
                child->disabled = child_disabled;
            }
            else {
                child->render(child);
            }

            nk_console_style_end(child, &saved_style, style_pushed);
        }
        carousel->activeWidget = NULL;

        nk_group_scrolled_end(ctx);
    }

    // Show that there are more tiles to either side.
    if (max_scroll > 0.0f) {
        struct nk_rect arrow_bounds = nk_rect(screen_bounds.x + padding.x, screen_bounds.y + padding.y, screen_bounds.w - padding.x * 2.0f, tile_height);
        if (data->scroll_x > 0) {
            nk_console_carousel_draw_arrow(ctx, arrow_bounds, -1);
        }
        if ((float)data->scroll_x < max_scroll) {
            nk_console_carousel_draw_arrow(ctx, arrow_bounds, 1);
        }
    }

    // Trigger the changed event if a different tile was focused.
    if (original_selected != data->row.activeChild) {
        nk_console_trigger_event(carousel, NK_CONSOLE_EVENT_CHANGED);
    }

    return widget_bounds;
}

NK_API nk_console* nk_console_carousel(nk_console* parent, const char* label, int tile_width) {
    NK_ASSERT(parent != NULL);

    nk_console_carousel_data* data = (nk_console_carousel_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_carousel_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_carousel_data));
    data->tile_width = tile_width > 0 ? tile_width : NK_CONSOLE_CAROUSEL_TILE_WIDTH;

    nk_console* carousel = nk_console_label(parent, label);
    if (carousel == NULL) {
        NK_CONSOLE_FREE(nk_handle_id(0), data);
        return NULL;
    }
    carousel->data = (void*)data;
    carousel->type = NK_CONSOLE_CAROUSEL;
    carousel->render = nk_console_carousel_render;
    carousel->selectable = nk_true;
    return carousel;
}

NK_API int nk_console_carousel_selected_index(nk_console* carousel) {
    NK_ASSERT(carousel != NULL);
    NK_ASSERT(carousel->type == NK_CONSOLE_CAROUSEL);
    NK_ASSERT(carousel->data != NULL);
    if (cvector_size(carousel->children) == 0) {
        return -1;
    }
    nk_console_carousel_validate_selected(carousel);
    nk_console_carousel_data* data = (nk_console_carousel_data*)carousel->data;
    return data->row.activeChild;
}

NK_API void nk_console_carousel_set_selected_index(nk_console* carousel, int index) {
    NK_ASSERT(carousel != NULL);
    NK_ASSERT(carousel->type == NK_CONSOLE_CAROUSEL);
    NK_ASSERT(carousel->data != NULL);
    nk_console_carousel_data* data = (nk_console_carousel_data*)carousel->data;
    int count = (int)cvector_size(carousel->children);
    data->row.activeChild = NK_CLAMP(0, index, NK_MAX(count - 1, 0));
    data->scroll_to_selected = nk_true;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_CAROUSEL_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
