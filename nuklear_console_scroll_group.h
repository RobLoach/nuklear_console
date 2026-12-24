#ifndef NK_CONSOLE_SCROLL_GROUP_H__
#define NK_CONSOLE_SCROLL_GROUP_H__

/**
 * Data associated with a Scroll Group widget.
 */
typedef struct nk_console_scroll_group_data {
    int rows_visible; /** The number of rows to show, or 0 to fill the remaining window height. */
    nk_flags flags; /** The Nuklear window flags used for the group, like NK_WINDOW_BORDER. */
    nk_uint scroll_x; /** The horizontal scroll offset of the group. */
    nk_uint scroll_y; /** The vertical scroll offset of the group. */
    nk_bool content_fits; /** True when all the children fit, so the scrollbar is hidden. */
    struct nk_console* scrolled_to; /** The child that was last scrolled into view. Only compared, never dereferenced. */
} nk_console_scroll_group_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Create a Scroll Group: a fixed-height region with its own scrollbar, holding any widgets.
 *
 * Add widgets to the group with the usual widget functions, like nk_console_checkbox(group, ...). Up and Down move
 * focus through the widgets within the group, scrolling it to keep the focused widget in view. Moving past the first
 * or last widget leaves the group. Use nk_console_set_height() to give the group a fixed pixel height instead.
 *
 * @param parent Where the group should be placed.
 * @param rows_visible The number of rows to show at any given time. Pass 0 to fill the remaining window height.
 *
 * @return The created Scroll Group widget, or NULL on failure.
 */
NK_API nk_console* nk_console_scroll_group(nk_console* parent, int rows_visible);

/**
 * Render a Scroll Group widget.
 *
 * @param group The Scroll Group widget to render.
 *
 * @return The bounds of the group.
 */
NK_API struct nk_rect nk_console_scroll_group_render(nk_console* group);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_SCROLL_GROUP_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_SCROLL_GROUP_IMPLEMENTATION_ONCE
#define NK_CONSOLE_SCROLL_GROUP_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Get the index of the given child within the group, or -1 when it isn't one of its children.
 */
static int nk_console_scroll_group_child_index(nk_console* group, nk_console* child) {
    if (child == NULL) {
        return -1;
    }
    int count = (int)cvector_size(group->children);
    for (int i = 0; i < count; i++) {
        if (group->children[i] == child) {
            return i;
        }
    }
    return -1;
}

/**
 * Find the next selectable child of the group, starting after the given index and moving in the given direction.
 *
 * @param group The Scroll Group to search.
 * @param index The index to start from. Pass -1 with a direction of 1 to start from the first child.
 * @param direction 1 to search downwards, -1 to search upwards.
 *
 * @return The selectable child, or NULL when there are none.
 */
static nk_console* nk_console_scroll_group_find_selectable(nk_console* group, int index, int direction) {
    int count = (int)cvector_size(group->children);
    for (int i = index + direction; i >= 0 && i < count; i += direction) {
        if (group->children[i] != NULL && nk_console_selectable(group->children[i])) {
            return group->children[i];
        }
    }
    return NULL;
}

/**
 * Focus the first (direction = 1) or last (direction = -1) selectable widget in the group, when entering it.
 *
 * @internal
 */
static void nk_console_scroll_group_enter(nk_console* group, int direction) {
    int start = direction > 0 ? -1 : (int)cvector_size(group->children);
    nk_console* target = nk_console_scroll_group_find_selectable(group, start, direction);
    if (target == NULL) {
        return;
    }

    // Start over, so that a nested group being focused doesn't see where focus was within this group.
    group->activeWidget = NULL;
    nk_console_set_active_widget(target);

    // Entering a nested group lands on its edge too.
    if (target->type == NK_CONSOLE_SCROLL_GROUP && target->data != NULL) {
        nk_console_scroll_group_enter(target, direction);
    }
}

/**
 * Determine whether moving in the given direction would leave the group, as there are no more selectable widgets.
 */
static nk_bool nk_console_scroll_group_at_edge(nk_console* group, int direction) {
    nk_console* active = group->activeWidget;
    int index = nk_console_scroll_group_child_index(group, active);
    if (index < 0) {
        return nk_true;
    }
    if (nk_console_scroll_group_find_selectable(group, index, direction) != NULL) {
        return nk_false;
    }

    // A nested group may still move within itself.
    if (active->type == NK_CONSOLE_SCROLL_GROUP && active->data != NULL) {
        return nk_console_scroll_group_at_edge(active, direction);
    }

    // A list view may still move to another item that its search doesn't filter out.
    if (active->type == NK_CONSOLE_LIST_VIEW && active->data != NULL) {
        nk_console_list_view_data* list = (nk_console_list_view_data*)active->data;
        const char* filter = list->searchable ? list->search_buffer : NULL;
        for (int i = (int)list->selected + direction; i >= 0 && i < (int)list->row_count; i += direction) {
            if (nk_console_list_view_item_matches(list->get_label_callback(active, (nk_uint)i), filter)) {
                return nk_false;
            }
        }
    }
    return nk_true;
}

/**
 * Focus the group within its parents, keeping the widget focused within the group.
 */
static void nk_console_scroll_group_focus(nk_console* group) {
    for (nk_console* g = group; g->parent != NULL && g->parent->activeWidget != g; g = g->parent) {
        nk_console_trigger_event(g->parent->activeWidget, NK_CONSOLE_EVENT_BLUR);
        g->parent->activeWidget = g;
        nk_console_trigger_event(g, NK_CONSOLE_EVENT_FOCUS);
        if (g->parent->type != NK_CONSOLE_SCROLL_GROUP) {
            break;
        }
    }
}

/**
 * Determine the full height of the group, in pixels.
 */
static float nk_console_scroll_group_height(nk_console* group) {
    nk_console_scroll_group_data* data = (nk_console_scroll_group_data*)group->data;
    struct nk_context* ctx = group->ctx;
    const struct nk_style* style = &ctx->style;

    // An explicit height wins.
    if (group->height > 0) {
        return (float)group->height;
    }

    // Match Nuklear's minimum row height, plus the spacing between rows.
    float row_height = style->font->height + style->text.padding.y * 2.0f + style->window.min_row_height_padding * 2.0f + style->window.spacing.y;
    float frame = style->window.group_padding.y * 2.0f;
    if (data->flags & NK_WINDOW_BORDER) {
        frame += style->window.group_border * 2.0f;
    }

    if (data->rows_visible > 0) {
        return row_height * (float)data->rows_visible + frame;
    }

    // Fill the remaining window height. Before this widget lays out its own row, nk_layout_widget_bounds() reports
    // the previous row, so the group starts right after it.
    struct nk_rect peek = nk_layout_widget_bounds(ctx);
    struct nk_rect content = nk_window_get_content_region(ctx);
    float remaining = (content.y + content.h) - (peek.y + peek.h) - style->window.padding.y;
    return NK_MAX(remaining, row_height + frame);
}

NK_API struct nk_rect nk_console_scroll_group_render(nk_console* group) {
    NK_ASSERT(group != NULL);
    NK_ASSERT(group->data != NULL);
    nk_console_scroll_group_data* data = (nk_console_scroll_group_data*)group->data;
    struct nk_context* ctx = group->ctx;
    nk_console* top = nk_console_get_top(group);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;

    float height = nk_console_scroll_group_height(group);
    nk_layout_row_dynamic(ctx, height, 1);
    struct nk_rect widget_bounds = nk_layout_widget_bounds(ctx);

    // The group remembers its focused widget while it isn't focused itself, so only act on it while it is.
    if (!group->disabled && nk_console_is_active_widget(group)) {
        // Move off of a widget that is no longer selectable, such as one that was disabled.
        int index = nk_console_scroll_group_child_index(group, group->activeWidget);
        if (index < 0) {
            nk_console_set_active_widget(nk_console_scroll_group_find_selectable(group, -1, 1));
        }
        else if (!nk_console_selectable(group->activeWidget)) {
            nk_console* replacement = nk_console_scroll_group_find_selectable(group, index, 1);
            if (replacement == NULL) {
                replacement = nk_console_scroll_group_find_selectable(group, index, -1);
            }
            nk_console_set_active_widget(replacement);
        }

        // Consume Back, and moving past the first or last widget, before the widgets have a chance to.
        // A date or time widget being edited uses those buttons itself.
        nk_console* active = group->activeWidget;
        nk_bool editing = active != NULL && active->data != NULL && (active->type == NK_CONSOLE_DATE || active->type == NK_CONSOLE_TIME) &&
                          ((nk_console_datetime_data*)active->data)->editing;
        if (!top_data->input_processed && !editing) {
            nk_bool up = nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_UP) || nk_console_button_down(top, NK_GAMEPAD_BUTTON_UP);
            nk_bool down = nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_DOWN) || nk_console_button_down(top, NK_GAMEPAD_BUTTON_DOWN);
            if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_B) || group->activeWidget == NULL ||
                (up && nk_console_scroll_group_at_edge(group, -1)) ||
                (down && nk_console_scroll_group_at_edge(group, 1))) {
                nk_console_check_up_down(group);
            }
        }
    }

    // Hide the scrollbar when everything fits.
    nk_flags flags = data->flags;
    if (data->content_fits) {
        flags |= NK_WINDOW_NO_SCROLLBAR;
        data->scroll_y = 0;
    }

    if (group->disabled) {
        nk_widget_disable_begin(ctx);
    }

    if (nk_group_scrolled_offset_begin(ctx, &data->scroll_x, &data->scroll_y, group->label != NULL ? group->label : "", flags)) {
        struct nk_panel* layout = ctx->current->layout;
        struct nk_input* input = &ctx->input;
        nk_bool mouse_moved = nk_input_is_mouse_moved(input) && nk_input_is_mouse_hovering_rect(input, layout->clip);

        for (size_t i = 0; i < cvector_size(group->children); ++i) {
            nk_console* child = group->children[i];
            if (child == NULL || child->render == NULL || !nk_console_is_visible(child)) {
                continue;
            }

            // Children are rendered directly rather than through nk_console_render(), so push any of their styles here.
            struct nk_style saved_style;
            nk_bool style_pushed = nk_console_style_begin(child, &saved_style);

            // If the group is disabled, then temporarily disable the child when rendering.
            struct nk_rect child_bounds;
            if (group->disabled) {
                nk_bool child_disabled = child->disabled;
                child->disabled = nk_true;
                child_bounds = child->render(child);
                child->disabled = child_disabled;
            }
            else {
                child_bounds = child->render(child);
            }

            nk_console_style_end(child, &saved_style, style_pushed);

            // Freeing widgets while rendering can shrink the list.
            if (i >= cvector_size(group->children) || group->children[i] != child || child_bounds.w <= 0 || child_bounds.h <= 0) {
                continue;
            }

            // Scroll the group to show a newly focused widget. The bounds don't include the scroll offset.
            if (child == group->activeWidget && child != data->scrolled_to) {
                if (child_bounds.y + child_bounds.h > layout->bounds.y + layout->bounds.h + (float)data->scroll_y) {
                    data->scroll_y = (nk_uint)(child_bounds.y + child_bounds.h - layout->bounds.y - layout->bounds.h);
                }
                else if (child_bounds.y < layout->bounds.y + (float)data->scroll_y) {
                    data->scroll_y = (nk_uint)NK_MAX(0.0f, child_bounds.y - layout->bounds.y - ctx->style.window.group_padding.y);
                }
                data->scrolled_to = child;
            }

            // Allow the mouse to switch focus to the widget.
            child_bounds.x -= (float)data->scroll_x;
            child_bounds.y -= (float)data->scroll_y;
            if (mouse_moved && !top_data->input_processed && !group->disabled && nk_input_is_mouse_hovering_rect(input, child_bounds) && nk_console_selectable(child)) {
                nk_console_set_active_widget(child);
                nk_console_scroll_group_focus(group);
                data->scrolled_to = child;
                top_data->input_processed = nk_true;
            }
        }

        // Hovering the group without hovering a widget shouldn't focus the group itself.
        if (mouse_moved) {
            top_data->input_processed = nk_true;
        }

        // Measure the children to see if the scrollbar is needed.
        data->content_fits = layout->at_y + layout->row.height - layout->bounds.y <= layout->bounds.h;

        nk_group_scrolled_end(ctx);
    }

    if (group->disabled) {
        nk_widget_disable_end(ctx);
    }

    // Moving within the group scrolls the group itself, so have the window show the whole group.
    if (top_data->scroll_to_widget != NULL && top_data->scroll_to_widget->parent == group) {
        top_data->scroll_to_widget = group;
    }

    return widget_bounds;
}

NK_API nk_console* nk_console_scroll_group(nk_console* parent, int rows_visible) {
    NK_ASSERT(parent != NULL);

    // Create the widget data.
    nk_console_scroll_group_data* data = (nk_console_scroll_group_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_scroll_group_data));
    if (data == NULL) {
        return NULL;
    }
    nk_zero(data, sizeof(nk_console_scroll_group_data));
    data->rows_visible = rows_visible < 0 ? 0 : rows_visible;
    data->flags = NK_WINDOW_BORDER;

    nk_console* group = nk_console_label(parent, NULL);
    if (group == NULL) {
        NK_CONSOLE_FREE(nk_handle_id(0), data);
        return NULL;
    }
    group->type = NK_CONSOLE_SCROLL_GROUP;
    group->data = (void*)data;
    group->selectable = nk_true;
    group->render = nk_console_scroll_group_render;
    return group;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_SCROLL_GROUP_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
