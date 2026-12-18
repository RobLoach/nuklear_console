#ifndef NK_CONSOLE_BREADCRUMB_H__
#define NK_CONSOLE_BREADCRUMB_H__

#ifndef NK_CONSOLE_BREADCRUMB_SEPARATOR
/**
 * The text placed between each label of the breadcrumb path.
 * Define this before including nuklear_console.h to override the default.
 */
#define NK_CONSOLE_BREADCRUMB_SEPARATOR " > "
#endif

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add a non-selectable breadcrumb to @p parent, displaying the path of the active parent (e.g. "Options > Video").
 *
 * The breadcrumb is only displayed while @p parent is the active parent. To display it on every screen, use nk_console_set_breadcrumb().
 *
 * @return The new breadcrumb widget.
 */
NK_API nk_console* nk_console_breadcrumb(nk_console* parent);

/**
 * Show or hide a breadcrumb header above the active parent's widgets, on every screen of the console.
 *
 * The header is owned by the top-level console, so it follows the user into submenus. It is hidden on the top-level screen itself, as there is no path to display.
 *
 * @param console Any widget within the console family.
 * @param show nk_true to show the breadcrumb header, nk_false to remove it.
 *
 * @return The breadcrumb header widget, which can be styled, or NULL when hidden.
 */
NK_API nk_console* nk_console_set_breadcrumb(nk_console* console, nk_bool show);

/**
 * Fill @p buffer with the labels of the active parent and its ancestors, joined with NK_CONSOLE_BREADCRUMB_SEPARATOR.
 *
 * Widgets without a label, like rows, are skipped. When the buffer is too small, the deepest labels are kept and the start of the path is cut off.
 *
 * @param console Any widget within the console family.
 * @param buffer Receives the null-terminated path. May be NULL to only measure the path.
 * @param buffer_size The size of @p buffer in bytes.
 *
 * @return The length of the full path, excluding the null terminator.
 */
NK_API int nk_console_get_active_path(nk_console* console, char* buffer, int buffer_size);

/** Render the breadcrumb widget. @return The bounding rect. */
NK_API struct nk_rect nk_console_breadcrumb_render(nk_console* widget);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_BREADCRUMB_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_BREADCRUMB_IMPLEMENTATION_ONCE
#define NK_CONSOLE_BREADCRUMB_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Copy the end of @p text in front of @p position, without going past the start of the buffer.
 *
 * @return The new position.
 *
 * @internal
 */
static int nk_console_breadcrumb_prepend(char* buffer, int position, const char* text, int length) {
    int copy_length = length < position ? length : position;
    if (copy_length > 0) {
        NK_MEMCPY(buffer + position - copy_length, text + length - copy_length, (nk_size)copy_length);
    }
    return position - copy_length;
}

NK_API int nk_console_get_active_path(nk_console* console, char* buffer, int buffer_size) {
    NK_ASSERT(console != NULL);

    const char* separator = NK_CONSOLE_BREADCRUMB_SEPARATOR;
    int separator_length = nk_strlen(separator);
    int capacity = (buffer != NULL && buffer_size > 0) ? buffer_size - 1 : 0;

    // Walk up from the active parent, filling the buffer from its end so the deepest labels are kept.
    int position = capacity;
    int total = 0;
    for (nk_console* widget = nk_console_active_parent(console); widget != NULL; widget = widget->parent) {
        if (widget->label == NULL) {
            continue;
        }
        int length = widget->label_length > 0 ? widget->label_length : nk_strlen(widget->label);
        if (length <= 0) {
            continue;
        }
        if (total > 0) {
            position = nk_console_breadcrumb_prepend(buffer, position, separator, separator_length);
            total += separator_length;
        }
        position = nk_console_breadcrumb_prepend(buffer, position, widget->label, length);
        total += length;
    }

    if (buffer == NULL || buffer_size <= 0) {
        return total;
    }

    // Don't start in the middle of a UTF-8 character when the path was cut off.
    while (position < capacity && (buffer[position] & 0xC0) == 0x80) {
        position++;
    }

    // Move the path to the start of the buffer.
    int written = capacity - position;
    for (int i = 0; i < written; i++) {
        buffer[i] = buffer[position + i];
    }
    buffer[written] = '\0';
    return total;
}

NK_API struct nk_rect nk_console_breadcrumb_render(nk_console* widget) {
    // Leave room in front of the path for the ellipsis.
    char buffer[256];
    char* path = buffer + 3;
    int total = nk_console_get_active_path(widget, path, (int)sizeof(buffer) - 3);
    if (total <= 0) {
        return nk_rect(0, 0, 0, 0);
    }

    nk_console_layout_widget(widget);
    struct nk_rect widget_bounds = nk_layout_widget_bounds(widget->ctx);

    // Truncate from the left so that the current screen stays visible.
    const struct nk_user_font* font = widget->ctx->style.font;
    int length = nk_strlen(path);
    float available = widget_bounds.w - widget->ctx->style.text.padding.x * 2.0f;
    nk_bool truncated = total > length;
    if (truncated || font->width(font->userdata, font->height, path, length) > available) {
        float ellipsis_width = font->width(font->userdata, font->height, "...", 3);
        int start = 0;
        while (start < length && ellipsis_width + font->width(font->userdata, font->height, path + start, length - start) > available) {
            start++;

            // Skip over the rest of the UTF-8 character.
            while (start < length && (path[start] & 0xC0) == 0x80) {
                start++;
            }
        }
        path = path + start - 3;
        path[0] = '.';
        path[1] = '.';
        path[2] = '.';
    }

    nk_label(widget->ctx, path, widget->alignment);
    return widget_bounds;
}

/**
 * Create a breadcrumb widget without adding it to the parent's children.
 *
 * @internal
 */
static nk_console* nk_console_breadcrumb_create(nk_console* parent) {
    nk_handle handle = {0};
    nk_console* breadcrumb = (nk_console*)nk_console_malloc(handle, NULL, sizeof(nk_console));
    nk_zero(breadcrumb, sizeof(nk_console));
    breadcrumb->ctx = parent->ctx;
    breadcrumb->type = NK_CONSOLE_BREADCRUMB;
    breadcrumb->parent = parent;
    breadcrumb->alignment = NK_TEXT_LEFT;
    breadcrumb->columns = 1;
    breadcrumb->render = nk_console_breadcrumb_render;
    breadcrumb->visible = nk_true;
    breadcrumb->style_inherits = nk_true;
    return breadcrumb;
}

NK_API nk_console* nk_console_breadcrumb(nk_console* parent) {
    NK_ASSERT(parent != NULL);

    nk_console* breadcrumb = nk_console_breadcrumb_create(parent);
    nk_console_add_child(parent, breadcrumb);
    return breadcrumb;
}

NK_API nk_console* nk_console_set_breadcrumb(nk_console* console, nk_bool show) {
    NK_ASSERT(console != NULL);

    nk_console* top = nk_console_get_top(console);
    nk_console_top_data* data = (nk_console_top_data*)top->data;
    NK_ASSERT(data != NULL);

    if (show) {
        // The header's parent is the top so it inherits its style, but it isn't one of its children, so it is never navigated to.
        if (data->breadcrumb == NULL) {
            data->breadcrumb = nk_console_breadcrumb_create(top);
        }
    }
    else if (data->breadcrumb != NULL) {
        nk_console* breadcrumb = data->breadcrumb;
        data->breadcrumb = NULL;
        nk_console_free(breadcrumb);
    }

    return data->breadcrumb;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_BREADCRUMB_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
