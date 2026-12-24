#ifndef NK_CONSOLE_ACTION_BAR_H__
#define NK_CONSOLE_ACTION_BAR_H__

// The action bar lays out its buttons as a row.
#include "nuklear_console_row.h"

typedef struct nk_console_action_bar_data {
    nk_console_row_data row; /** The bar's row data. Must be first, so the bar can be rendered as a row. */
    nk_console* last_widget; /** The parent's widget that was focused before the bar, which Up returns to. Only compared against, as it may have been freed. */
} nk_console_action_bar_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Get the action bar of the given parent, creating it when it doesn't have one yet.
 *
 * The action bar is a row of buttons that is pinned to the bottom of the window while the parent's other widgets
 * scroll above it. Add buttons to it like any other parent, with nk_console_button_onclick(bar, "Save", &callback).
 *
 * Down from the last widget moves into the bar, Left and Right move between its buttons, and Up returns to the widget
 * that was focused before. NK_CONSOLE_ACTION_BAR_BUTTON jumps straight to it.
 *
 * The bar is always kept as the parent's last child. It is only pinned when the parent is rendered as the active
 * parent, so @p parent should be a menu, like a button with children, or the top-level console.
 *
 * @param parent The menu that the action bar belongs to.
 *
 * @return The action bar.
 *
 * @see NK_CONSOLE_ACTION_BAR_BUTTON
 */
NK_API nk_console* nk_console_action_bar(nk_console* parent);

/**
 * Render the action bar's buttons as a row.
 *
 * Called by the active parent's render, after the rest of its widgets, with the layout pinned to the bottom of the window.
 *
 * @param bar The action bar to render.
 *
 * @return The bounds of the action bar.
 */
NK_API struct nk_rect nk_console_action_bar_render(nk_console* bar);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_ACTION_BAR_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_ACTION_BAR_IMPLEMENTATION_ONCE
#define NK_CONSOLE_ACTION_BAR_IMPLEMENTATION_ONCE

#ifndef NK_CONSOLE_ACTION_BAR_BUTTON
/**
 * The gamepad button that moves focus to the active parent's action bar. Defaults to Start.
 *
 * @see nk_console_action_bar()
 */
#define NK_CONSOLE_ACTION_BAR_BUTTON NK_GAMEPAD_BUTTON_START
#endif

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Get the given parent's action bar, which is always its last child.
 *
 * @internal
 */
static nk_console* nk_console_action_bar_find(nk_console* parent) {
    size_t count = cvector_size(parent->children);
    if (count == 0 || parent->children[count - 1] == NULL || parent->children[count - 1]->type != NK_CONSOLE_ACTION_BAR) {
        return NULL;
    }
    return parent->children[count - 1];
}

/**
 * Get the given parent's action bar when it is to be pinned: visible, and with buttons to show.
 *
 * @internal
 */
static nk_console* nk_console_action_bar_find_pinned(nk_console* parent) {
    nk_console* bar = nk_console_action_bar_find(parent);
    if (bar == NULL || bar->ctx == NULL || bar->ctx->current == NULL || cvector_size(bar->children) == 0 || !nk_console_is_visible(bar)) {
        return NULL;
    }
    return bar;
}

/**
 * Get the height of the action bar's row, matching how nk_console_row_render() lays it out.
 *
 * @internal
 */
static float nk_console_action_bar_row_height(nk_console* bar) {
    float height = nk_console_layout_height(bar);
    for (size_t i = 0; i < cvector_size(bar->children); ++i) {
        float child_height = nk_console_layout_height(bar->children[i]);
        if (child_height > height) {
            height = child_height;
        }
    }

    // Nuklear uses the window's minimum row height when no height is given.
    if (height <= 0.0f) {
        height = bar->ctx->current->layout->row.min_height;
    }
    return height;
}

/**
 * Get the widget that Up from the action bar returns to, if it is still one of the parent's selectable widgets.
 *
 * @internal
 */
static nk_console* nk_console_action_bar_last_widget(nk_console* bar) {
    nk_console_action_bar_data* data = (nk_console_action_bar_data*)bar->data;
    if (data->last_widget == NULL || bar->parent == NULL) {
        return NULL;
    }

    // The widget may have been freed since, so only use it when it's still a child.
    for (size_t i = 0; i < cvector_size(bar->parent->children); ++i) {
        nk_console* child = bar->parent->children[i];
        if (child == data->last_widget && child != bar && nk_console_selectable(child)) {
            return child;
        }
    }
    return NULL;
}

/**
 * Prepare the active parent's action bar, before the parent's other widgets are rendered.
 *
 * Shrinks the window's content region, so that the scrolling widgets are clipped above the bar, and their scrolling
 * and mouse input stops at the bar.
 *
 * @param parent The active parent.
 * @param content_clip Where the window's full content region is saved, to be restored by nk_console_action_bar_end().
 *
 * @return nk_true when the content region was shrunk, nk_false when there is no action bar to pin.
 *
 * @internal
 */
static nk_bool nk_console_action_bar_begin(nk_console* parent, struct nk_rect* content_clip) {
    nk_console* bar = nk_console_action_bar_find_pinned(parent);
    if (bar == NULL) {
        return nk_false;
    }

    nk_console* top = nk_console_get_top(bar);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    nk_console_action_bar_data* data = (nk_console_action_bar_data*)bar->data;

    // Update the bar's columns from its buttons, which may have changed after they were added. Keep the height, as it may
    // have been set with nk_console_set_height(), and the row already grows to fit its tallest button when it's rendered.
    int height = bar->height;
    nk_console_row_end(bar);
    bar->height = height;

    // Remember the focused widget, so that Up from the bar can return to it.
    if (parent->activeWidget != NULL && parent->activeWidget != bar) {
        data->last_widget = parent->activeWidget;
    }

    // Jump to the action bar.
    if (!top_data->input_processed && !nk_console_is_active_widget(bar) && nk_console_selectable(bar) && nk_console_button_pushed(top, NK_CONSOLE_ACTION_BAR_BUTTON)) {
        nk_console_set_active_widget(bar);
        top_data->input_processed = nk_true;
    }

    // Clip the content above the bar.
    struct nk_window* win = bar->ctx->current;
    float bar_height = nk_console_action_bar_row_height(bar) + bar->ctx->style.window.spacing.y;
    *content_clip = win->layout->clip;
    win->layout->clip.h = NK_MAX(0.0f, win->layout->clip.h - bar_height);
    nk_push_scissor(&win->buffer, win->layout->clip);
    return nk_true;
}

/**
 * Render the active parent's action bar, pinned to the bottom of the window, after the parent's other widgets.
 *
 * @param parent The active parent.
 * @param began The value that nk_console_action_bar_begin() returned.
 * @param content_clip The content region saved by nk_console_action_bar_begin().
 *
 * @internal
 */
static void nk_console_action_bar_end(nk_console* parent, nk_bool began, struct nk_rect content_clip) {
    nk_console* bar = nk_console_action_bar_find_pinned(parent);
    if (bar == NULL) {
        // The bar may have been removed while rendering, so still restore the content region.
        if (began && parent->ctx != NULL && parent->ctx->current != NULL) {
            parent->ctx->current->layout->clip = content_clip;
            nk_push_scissor(&parent->ctx->current->buffer, content_clip);
        }
        return;
    }

    struct nk_context* ctx = bar->ctx;
    struct nk_window* win = ctx->current;
    struct nk_panel* layout = win->layout;
    float row_height = nk_console_action_bar_row_height(bar);
    if (!began) {
        content_clip = layout->clip;
    }

    // Restore the content region, so that the bar can be drawn below the content.
    layout->clip = content_clip;
    nk_push_scissor(&win->buffer, content_clip);

    // Reserve the bar's space at the end of the content, so the last widget can scroll above the bar.
    nk_layout_row_dynamic(ctx, row_height, 1);

    // Move the layout to the bottom of the window, accounting for the scroll, as Nuklear offsets each row by it.
    float content_end = layout->at_y;
    float content_row_height = layout->row.height;
    layout->at_y = content_clip.y + content_clip.h - row_height - ctx->style.window.spacing.y + (float)*layout->offset_y;
    layout->row.height = 0.0f;

    // Render the bar, with its style.
    struct nk_style saved_style;
    nk_bool style_pushed = nk_console_style_begin(bar, &saved_style);
    if (bar->render != NULL) {
        bar->render(bar);
    }
    nk_console_style_end(bar, &saved_style, style_pushed);

    // Put the layout back at the end of the content, so the window measures and scrolls the content alone.
    layout->at_y = content_end;
    layout->row.height = content_row_height;
}

NK_API struct nk_rect nk_console_action_bar_render(nk_console* bar) {
    NK_ASSERT(bar != NULL);
    NK_ASSERT(bar->data != NULL);

    nk_console* top = nk_console_get_top(bar);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;

    // The bar is pinned in view, so there's never a need to scroll to it.
    if (top_data->scroll_to_widget == bar) {
        top_data->scroll_to_widget = NULL;
    }

    // Up returns to the widget that was focused before the bar.
    if (nk_console_is_active_widget(bar) && !bar->disabled && !top_data->input_processed && nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_UP)) {
        nk_console* last_widget = nk_console_action_bar_last_widget(bar);
        if (last_widget != NULL) {
            nk_console_set_active_widget(last_widget);
            top_data->scroll_to_widget = last_widget;
            top_data->input_processed = nk_true;
        }
    }

    // Left, Right, mouse and the buttons themselves are handled like any row.
    return nk_console_row_render(bar);
}

NK_API nk_console* nk_console_action_bar(nk_console* parent) {
    NK_ASSERT(parent != NULL);
    // Rows, trees and tabs are never active parents, so their action bar would never be shown.
    NK_ASSERT(parent->type != NK_CONSOLE_ROW && parent->type != NK_CONSOLE_TREE && parent->type != NK_CONSOLE_TAB && parent->type != NK_CONSOLE_ACTION_BAR);

    // Each parent has only one action bar.
    nk_console* bar = nk_console_action_bar_find(parent);
    if (bar != NULL) {
        return bar;
    }

    // Create the action bar data.
    nk_console_action_bar_data* data = (nk_console_action_bar_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_action_bar_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_action_bar_data));

    // Buttons may be added at any time, so update the row as each one is added.
    data->row.widgets_added = nk_true;

    // Create the action bar.
    bar = nk_console_label(parent, NULL);
    bar->data = data;
    bar->alignment = NK_TEXT_ALIGN_CENTERED;
    bar->type = NK_CONSOLE_ACTION_BAR;
    bar->render = nk_console_action_bar_render;
    bar->columns = 0;
    bar->selectable = nk_false;
    return bar;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_ACTION_BAR_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
