#ifndef NK_CONSOLE_GRID_H__
#define NK_CONSOLE_GRID_H__

typedef struct nk_console_grid_data {
    int activeChild; /** The index of the child that has focus within the grid. */
} nk_console_grid_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Create a grid, which lays its children out in the given amount of columns, wrapping onto new lines.
 *
 * Add children with the normal widget functions, like nk_console_button(grid, "Slot 1"). Up, down, left and right move
 * focus between the cells, and up or down leave the grid at its top and bottom lines.
 *
 * @param parent The parent of which to create the new grid.
 * @param columns The amount of columns in each line of the grid. Values below 1 are treated as 1.
 *
 * @return The new grid.
 */
NK_API nk_console* nk_console_grid(nk_console* parent, int columns);

/**
 * Change the amount of columns in each line of the grid.
 *
 * @param grid The grid to change.
 * @param columns The amount of columns in each line of the grid. Values below 1 are treated as 1.
 */
NK_API void nk_console_grid_set_columns(nk_console* grid, int columns);

/**
 * Render the grid and all of its children.
 *
 * @param console The grid to render.
 *
 * @return The bounds of the line holding the focused child when the grid is active, otherwise the bounds of the whole grid.
 */
NK_API struct nk_rect nk_console_grid_render(nk_console* console);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_GRID_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_GRID_IMPLEMENTATION_ONCE
#define NK_CONSOLE_GRID_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Get the amount of columns in each line of the grid, which is always at least 1.
 *
 * @internal
 */
static int nk_console_grid_columns(nk_console* grid) {
    return grid->columns > 0 ? grid->columns : 1;
}

static nk_console* nk_console_grid_active_child(nk_console* grid) {
    NK_ASSERT(grid != NULL);
    NK_ASSERT(grid->data != NULL);

    int numChildren = (int)cvector_size(grid->children);
    if (numChildren == 0) {
        return NULL;
    }

    nk_console_grid_data* data = (nk_console_grid_data*)grid->data;
    if (data->activeChild < 0) {
        data->activeChild = 0;
    }
    else if (data->activeChild >= numChildren) {
        data->activeChild = numChildren - 1;
    }

    return grid->children[data->activeChild];
}

/**
 * Find the selectable child in the given line that is closest to the given column, preferring the left on ties.
 *
 * @return The index of the child, or -1 when the line has no selectable child.
 *
 * @internal
 */
static int nk_console_grid_nearest_in_line(nk_console* grid, int line, int column) {
    int columns = nk_console_grid_columns(grid);
    int numChildren = (int)cvector_size(grid->children);
    for (int distance = 0; distance < columns; ++distance) {
        int left = column - distance;
        int right = column + distance;
        if (left >= 0 && line * columns + left < numChildren && nk_console_selectable(grid->children[line * columns + left])) {
            return line * columns + left;
        }
        if (right < columns && line * columns + right < numChildren && nk_console_selectable(grid->children[line * columns + right])) {
            return line * columns + right;
        }
    }

    return -1;
}

/**
 * Move focus to the closest selectable child in the next line going up (direction = -1) or down (direction = 1).
 *
 * @return True when focus moved within the grid, false when there is no such line and focus should leave the grid.
 *
 * @internal
 */
static nk_bool nk_console_grid_step(nk_console* grid, int direction) {
    if (nk_console_grid_active_child(grid) == NULL) {
        return nk_false;
    }

    nk_console_grid_data* data = (nk_console_grid_data*)grid->data;
    int columns = nk_console_grid_columns(grid);
    int lines = ((int)cvector_size(grid->children) + columns - 1) / columns;
    for (int line = data->activeChild / columns + direction; line >= 0 && line < lines; line += direction) {
        int found = nk_console_grid_nearest_in_line(grid, line, data->activeChild % columns);
        if (found >= 0) {
            data->activeChild = found;
            return nk_true;
        }
    }

    return nk_false;
}

/**
 * Focus the grid's first line when entering it going down (direction = 1), or its last line when going up
 * (direction = -1), keeping the focused column where possible.
 *
 * @internal
 */
static void nk_console_grid_enter(nk_console* grid, int direction) {
    if (nk_console_grid_active_child(grid) == NULL) {
        return;
    }

    nk_console_grid_data* data = (nk_console_grid_data*)grid->data;
    int columns = nk_console_grid_columns(grid);
    int lines = ((int)cvector_size(grid->children) + columns - 1) / columns;
    for (int line = direction > 0 ? 0 : lines - 1; line >= 0 && line < lines; line += direction) {
        int found = nk_console_grid_nearest_in_line(grid, line, data->activeChild % columns);
        if (found >= 0) {
            data->activeChild = found;
            return;
        }
    }
}

/**
 * Pick the nearest selectable child to the currently active child.
 *
 * @internal
 */
static void nk_console_grid_pick_nearest_selectable_child(nk_console* grid) {
    if (nk_console_grid_active_child(grid) == NULL) {
        return;
    }

    nk_console_grid_data* data = (nk_console_grid_data*)grid->data;
    int amount = (int)cvector_size(grid->children);
    for (int i = 1; i < amount; ++i) {
        if (data->activeChild + i < amount && nk_console_selectable(grid->children[data->activeChild + i])) {
            data->activeChild += i;
            return;
        }
        if (data->activeChild - i >= 0 && nk_console_selectable(grid->children[data->activeChild - i])) {
            data->activeChild -= i;
            return;
        }
    }
}

static void nk_console_grid_check_left_right(nk_console* grid, nk_console* top) {
    nk_console_grid_data* data = (nk_console_grid_data*)grid->data;
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    if (top_data->input_processed) {
        return;
    }

    int direction = 0;
    if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LEFT)) {
        direction = -1;
    }
    else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RIGHT)) {
        direction = 1;
    }
    else {
        return;
    }

    // Move to the next selectable child, staying within the current line.
    int columns = nk_console_grid_columns(grid);
    int line = data->activeChild / columns;
    int numChildren = (int)cvector_size(grid->children);
    for (int i = data->activeChild + direction; i >= 0 && i < numChildren && i / columns == line; i += direction) {
        if (nk_console_selectable(grid->children[i])) {
            data->activeChild = i;
            break;
        }
    }
    top_data->input_processed = nk_true;
}

NK_API void nk_console_grid_set_columns(nk_console* grid, int columns) {
    NK_ASSERT(grid != NULL);
    grid->columns = columns > 0 ? columns : 1;
}

NK_API nk_console* nk_console_grid(nk_console* parent, int columns) {
    // Create the grid data.
    nk_console_grid_data* data = (nk_console_grid_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_grid_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_grid_data));

    // Create the grid.
    nk_console* grid = nk_console_label(parent, NULL);
    grid->data = data;
    grid->alignment = NK_TEXT_ALIGN_CENTERED;
    grid->type = NK_CONSOLE_GRID;
    grid->render = nk_console_grid_render;
    grid->selectable = nk_true;
    nk_console_grid_set_columns(grid, columns);
    return grid;
}

NK_API struct nk_rect nk_console_grid_render(nk_console* console) {
    NK_ASSERT(console != NULL);
    NK_ASSERT(console->data != NULL);

    nk_console_grid_data* data = (nk_console_grid_data*)console->data;
    nk_console* top = nk_console_get_top(console);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;
    int columns = nk_console_grid_columns(console);
    int numChildren = (int)cvector_size(console->children);

    // Every line is as tall as the tallest child, taking each child's style into account.
    float line_height = nk_console_layout_height(console);
    for (int i = 0; i < numChildren; ++i) {
        float child_height = nk_console_layout_height(console->children[i]);
        if (child_height > line_height) {
            line_height = child_height;
        }
    }

    // Consume directional input before children have a chance to.
    if (nk_console_is_active_widget(console)) {
        // Move off of a child that is no longer selectable, such as one that was disabled.
        nk_console* active_child = nk_console_grid_active_child(console);
        if (active_child != NULL && !nk_console_selectable(active_child)) {
            nk_console_grid_pick_nearest_selectable_child(console);
        }

        // Up and down move between the grid's lines through nk_console_check_up_down().
        nk_console_grid_check_left_right(console, top);
        nk_console_check_up_down(console);
    }

    // Set the active widget to the active child of the grid.
    if (!console->disabled && nk_console_is_active_widget(console) && numChildren > 0) {
        console->activeWidget = nk_console_grid_active_child(console);
    }

    struct nk_rect grid_bounds = nk_rect(0, 0, 0, 0);
    struct nk_rect active_bounds = nk_rect(0, 0, 0, 0);
    struct nk_input* input = &console->ctx->input;
    for (int line_start = 0; line_start < numChildren; line_start += columns) {
        int line_end = NK_MIN(line_start + columns, numChildren);

        // Each line uses the advanced layout system, with room for every widget its children display.
        int line_widgets = 0;
        for (int i = line_start; i < line_end; ++i) {
            line_widgets += NK_MAX(console->children[i]->columns, 1);
        }

        // Count the missing cells of a shorter last line too, so that its cells line up with the lines above.
        line_widgets += columns - (line_end - line_start);
        nk_layout_row_begin(console->ctx, NK_DYNAMIC, line_height, line_widgets);

        struct nk_rect line_bounds = nk_layout_widget_bounds(console->ctx);
        if (line_start == 0) {
            grid_bounds = line_bounds;
        }
        else {
            grid_bounds.h = line_bounds.y + line_bounds.h - grid_bounds.y;
        }

        // Focus the child that the mouse moves over, considering how far the window is scrolled.
        nk_uint scroll_x, scroll_y;
        nk_window_get_scroll(console->ctx, &scroll_x, &scroll_y);
        struct nk_rect hover_bounds = nk_rect(line_bounds.x - (float)scroll_x, line_bounds.y - (float)scroll_y, line_bounds.w, line_bounds.h);
        if (nk_console_selectable(console) && top_data->input_processed == nk_false &&
            line_bounds.w > 0 && nk_input_is_mouse_moved(input) &&
            nk_input_is_mouse_hovering_rect(input, hover_bounds)) {
            nk_console_set_active_widget(console);
            int column = (int)((input->mouse.pos.x - hover_bounds.x) / hover_bounds.w * (float)columns);
            int index = line_start + NK_CLAMP(0, column, columns - 1);
            if (index < numChildren && nk_console_selectable(console->children[index])) {
                data->activeChild = index;
            }
            if (!console->disabled) {
                console->activeWidget = nk_console_grid_active_child(console);
            }
        }

        if (data->activeChild >= line_start && data->activeChild < line_end) {
            active_bounds = line_bounds;
        }

        // Render the children in the line.
        for (int i = line_start; i < line_end; ++i) {
            nk_console* child = console->children[i];

            // Keep the cell of a hidden child empty, so the other cells stay in place.
            if (child->render == NULL || !nk_console_is_visible(child)) {
                nk_layout_row_push(console->ctx, 1.0f / (float)columns);
                nk_spacing(console->ctx, 1);
                continue;
            }

            // Children are rendered directly rather than through nk_console_render(),
            // so push any of their styles here.
            struct nk_style saved_style;
            nk_bool style_pushed = nk_console_style_begin(child, &saved_style);

            // If the grid is disabled, then temporarily disable the child when rendering.
            if (console->disabled) {
                nk_bool child_disabled = child->disabled;
                child->disabled = nk_true;
                child->render(child);
                child->disabled = child_disabled;
            }
            else {
                child->render(child);
            }

            // Finish the styles.
            nk_console_style_end(child, &saved_style, style_pushed);
        }

        // Finished rendering the line, so complete its layout.
        nk_layout_row_end(console->ctx);
    }

    console->activeWidget = NULL;

    // When focused, report the focused line so that scrolling keeps it in view.
    if (nk_console_is_active_widget(console) && active_bounds.w > 0) {
        return active_bounds;
    }
    return grid_bounds;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_GRID_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
