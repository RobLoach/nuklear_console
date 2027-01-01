#ifndef NK_CONSOLE_FILE_H__
#define NK_CONSOLE_FILE_H__

#ifndef NK_CONSOLE_FILE_PATH_MAX
#ifdef PATH_MAX
#define NK_CONSOLE_FILE_PATH_MAX PATH_MAX
#else
#define NK_CONSOLE_FILE_PATH_MAX 4096
#endif
#endif // NK_CONSOLE_FILE_PATH_MAX

/**
 * NK_CONSOLE_FILE_SDL_NATIVE_DIALOG: When enabled in SDL3, will enable file widgets to use the native file dialogs.
 * Auto-enabled when SDL3 is detected. Define NK_CONSOLE_FILE_NO_SDL_NATIVE_DIALOG to disable.
 * The native dialog only opens when the widget is clicked with the mouse. Widgets activated with the keyboard or a
 * gamepad, or whose dialog fails to open (for example, with no portal or zenity on Linux), use the built-in file
 * browser instead.
 */
#if !defined(NK_CONSOLE_FILE_SDL_NATIVE_DIALOG) && !defined(NK_CONSOLE_FILE_NO_SDL_NATIVE_DIALOG) && defined(SDL_MAJOR_VERSION) && SDL_MAJOR_VERSION >= 3
#define NK_CONSOLE_FILE_SDL_NATIVE_DIALOG
#endif

/**
 * A single file or directory entry stored for the file widget's list view.
 */
typedef struct nk_console_file_entry {
    char* label; /** The basename of the file or directory. */
    nk_bool is_directory; /** True if this entry is a directory. */
} nk_console_file_entry;

/**
 * Custom data for the file widget.
 */
typedef struct nk_console_file_data {
    nk_console_button_data button; /** Inherited from Button */
    char* file_path_buffer; /** The string buffer for the chosen file path. */
    int file_path_buffer_size; /** The size of the buffer. */
    char directory[NK_CONSOLE_FILE_PATH_MAX]; /** When selecting a file, this is the current directory. */
    void* file_user_data; /** Custom user data for the file system. */
    nk_bool select_directory; /** Flag indicating if we are selecting a directory. */
    nk_bool use_list_view; /** When true, uses a list view for file selection. Defaults to buttons. */
    nk_bool file_action; /** When true, uses the label as the button text and skips the left-side label. */
    char starting_directory[NK_CONSOLE_FILE_PATH_MAX]; /** Optional user-specified starting directory. When set, overrides the buffer-derived directory. */
    char dir_label_buf[NK_CONSOLE_FILE_PATH_MAX + 2]; /** Scratch buffer for appending "/" to directory labels in the list view. */
    char entry_path[NK_CONSOLE_FILE_PATH_MAX]; /** Buffer for nk_console_file_get_entry_path(). */
    nk_console_file_entry* entries; /** cvector of file/directory entries for the list view. */
    char* filter; /** Optional semicolon-separated extension filter, e.g. ".png;.jpg". NULL means no filter. */
    void* sdl_dialog; /** The SDL native dialog open for the widget, if any. It owns its filters and result, and outlives the widget, which only detaches from it when destroyed. */
} nk_console_file_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Creates a file widget that allows the user to select a file.
 *
 * @param parent The parent widget.
 * @param label The label for the file widget. For example: "Select a file".
 * @param file_path_buffer The buffer to store the file path.
 * @param file_path_buffer_size The size of the buffer.
 *
 * @return The new file widget.
 */
NK_API nk_console* nk_console_file(nk_console* parent, const char* label, char* file_path_buffer, int file_path_buffer_size);

/**
 * Creates a directory widget that allows the user to select a directory.
 *
 * @param parent The parent widget.
 * @param label The label for the file widget. For example: "Select a directory".
 * @param dir_buffer The buffer to store the directory path.
 * @param dir_buffer_size The size of the buffer.
 *
 * @return The new file widget.
 */
NK_API nk_console* nk_console_dir(nk_console* parent, const char* label, char* dir_buffer, int dir_buffer_size);

/**
 * Creates a file action widget that shows a single full-width button. The label is used as the
 * button text before a file is selected; afterwards the button shows the chosen filename.
 *
 * @param parent The parent widget.
 * @param label The button label. For example: "Select a file". Pass NULL for the default text.
 * @param file_path_buffer The buffer to store the file path.
 * @param file_path_buffer_size The size of the buffer.
 *
 * @return The new file action widget.
 */
NK_API nk_console* nk_console_file_action(nk_console* parent, const char* label, char* file_path_buffer, int file_path_buffer_size);

/**
 * Creates a directory action widget that shows a single full-width button. The label is used as
 * the button text before a directory is selected; afterwards the button shows the chosen directory.
 *
 * @param parent The parent widget.
 * @param label The button label. For example: "Select a directory". Pass NULL for the default text.
 * @param dir_buffer The buffer to store the directory path.
 * @param dir_buffer_size The size of the buffer.
 *
 * @return The new directory action widget.
 */
NK_API nk_console* nk_console_dir_action(nk_console* parent, const char* label, char* dir_buffer, int dir_buffer_size);

/**
 * Render callback to display the file widget.
 */
NK_API struct nk_rect nk_console_file_render(nk_console* widget);

/**
 * Sets any custom user data specifically for the file widget.
 *
 * This can be helpful for storing additional file system data for the file widget.
 *
 * @param file The file widget.
 * @param user_data The custom user data.
 */
NK_API void nk_console_file_set_file_user_data(nk_console* file, void* user_data);

/**
 * Gets the custom user data specifically for the file widget.
 *
 * @param file The file widget.
 *
 * @return The custom user data.
 */
NK_API void* nk_console_file_get_file_user_data(nk_console* file);

/**
 * Add an individual file or directory entry to the given file widget's list view.
 *
 * This should be called from the file system callbacks. See `nuklear_console_file_system.h` for examples.
 *
 * @param parent The file widget.
 * @param path The path to the file or directory.
 * @param is_directory True if the path is a directory. False otherwise.
 *
 * @return Non-NULL if the entry was successfully added, NULL otherwise.
 *
 * @see nk_console_file_add_files_tinydir()
 * @see nk_console_file_add_files_raylib()
 */
NK_API nk_console* nk_console_file_add_entry(nk_console* parent, const char* path, nk_bool is_directory);

/**
 * Sets whether the file/directory widget uses a list view or buttons for file selection.
 *
 * @param file The file widget.
 * @param use_list_view True to use a list view, false to use buttons (the default).
 */
NK_API void nk_console_file_set_list_view(nk_console* file, nk_bool use_list_view);

/**
 * Gets whether the file/directory widget is using a list view for file selection.
 *
 * @param file The file widget.
 *
 * @return True if using a list view, false if using buttons (the default).
 */
NK_API nk_bool nk_console_file_get_list_view(nk_console* file);

/**
 * Sets the starting directory the file browser opens at when activated.
 *
 * When set, this overrides the directory derived from the buffer value.
 * Pass NULL or an empty string to clear and revert to buffer-derived behavior.
 *
 * @param file The file widget.
 * @param directory The starting directory path.
 */
NK_API void nk_console_file_set_directory(nk_console* file, const char* directory);

/**
 * Gets the starting directory set via nk_console_file_set_directory().
 *
 * @param file The file widget.
 *
 * @return The starting directory, or an empty string if not set.
 */
NK_API const char* nk_console_file_get_directory(nk_console* file);

/**
 * Sets a semicolon-separated extension filter for the file widget (e.g. ".png;.jpg").
 *
 * Only files whose extension matches one of the listed extensions will be shown.
 * Directories are always shown regardless of the filter.
 * Pass NULL or an empty string to clear the filter and show all files.
 *
 * @param file The file widget.
 * @param filter The filter string, e.g. ".png;.jpg". Pass NULL to clear.
 */
NK_API void nk_console_file_set_filter(nk_console* file, const char* filter);

/**
 * Gets the extension filter set via nk_console_file_set_filter().
 *
 * @param file The file widget.
 *
 * @return The filter string, or NULL if no filter is set.
 */
NK_API const char* nk_console_file_get_filter(nk_console* file);

/**
 * Gets the path of the focused file or directory in the file browser.
 *
 * @param widget The file widget, or a widget within its browser, like the action chosen from an entry's context menu.
 * @param is_directory Set to whether the entry is a directory. May be NULL.
 *
 * @return The path, which is only valid until the next call, or NULL when there's no focused entry.
 */
NK_API const char* nk_console_file_get_entry_path(nk_console* widget, nk_bool* is_directory);

/**
 * Gets the context menu of the focused file or directory in the file browser, to add actions to it.
 *
 * Call this from NK_CONSOLE_EVENT_FILE_CONTEXT_MENU on the file widget. The menu starts out empty each time.
 *
 * @code
 * void on_delete(nk_console* action, void* user_data) {
 *     delete_file(nk_console_file_get_entry_path(action, NULL));
 *     nk_console_add_event(action, NK_CONSOLE_EVENT_POST_RENDER_ONCE, &nk_console_file_refresh);
 * }
 *
 * void on_file_menu(nk_console* file, void* user_data) {
 *     nk_console_button_onclick(nk_console_file_get_entry_context_menu(file), "Delete", &on_delete);
 * }
 *
 * nk_console_add_event(file, NK_CONSOLE_EVENT_FILE_CONTEXT_MENU, &on_file_menu);
 * @endcode
 *
 * @param file The file widget.
 *
 * @return The context menu, or NULL when there's no focused entry.
 *
 * @see nk_console_context_menu()
 */
NK_API nk_console* nk_console_file_get_entry_context_menu(nk_console* file);

/**
 * Refreshes the file browser with the contents of its directory, like after an entry was deleted.
 *
 * Call this between frames, or through NK_CONSOLE_EVENT_POST_RENDER_ONCE.
 *
 * @param widget The file widget, or a widget within its browser.
 * @param user_data Unused.
 */
NK_API void nk_console_file_refresh(nk_console* widget, void* user_data);

/**
 * Normalizes ".", "..", and consecutive separators in a path string in place.
 *
 * Both '/' and '\\' are treated as separators; output uses '/'. Leading ".."
 * segments in relative paths are preserved. Absolute paths cannot navigate
 * above the root.
 *
 * @param buf The path buffer to normalize in place.
 * @param size The size of buf in bytes.
 */
NK_API void nk_console_file_normalize_path(char* buf, int size);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_FILE_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_FILE_IMPLEMENTATION_ONCE
#define NK_CONSOLE_FILE_IMPLEMENTATION_ONCE

#ifndef NK_QSORT
/**
 * Function that will be used to sort file entries.
 *
 * @see qsort()
 * @see nk_console_file_refresh()
 */
#include <stdlib.h>
#define NK_QSORT(arr, n, size, comp) qsort(arr, n, size, comp)
#endif

#include "nuklear_console_file_system.h"

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Gets the base name of a file path.
 *
 * @internal
 */
static const char* nk_console_file_basename(const char* path) {
    NK_ASSERT(path != NULL);

    int len = nk_strlen(path);
    for (int i = len - 1; i > 0; i--) {
        if (path[i] == '\\' || path[i] == '/') {
            path = path + i + 1;
            break;
        }
    }

    return path;
}

/**
 * Returns nk_true if the given basename matches the semicolon-separated extension filter.
 * Directories always match. Pass NULL filter to match everything.
 *
 * @internal
 */
static nk_bool nk_console_file_matches_filter(const char* basename, const char* filter) {
    if (filter == NULL || filter[0] == '\0') {
        return nk_true;
    }

    // Find the file extension.
    const char* ext = NULL;
    int len = nk_strlen(basename);
    for (int i = len - 1; i >= 0; i--) {
        if (basename[i] == '.') {
            ext = basename + i;
            break;
        }
    }
    if (ext == NULL) {
        return nk_false;
    }
    int ext_len = nk_strlen(ext);

    // Walk the semicolon-separated token list.
    const char* p = filter;
    while (*p != '\0') {
        const char* end = p;
        while (*end != '\0' && *end != ';') {
            end++;
        }
        int token_len = (int)(end - p);
        if (token_len == ext_len && NK_STRNCMP(ext, p, (size_t)token_len) == 0) {
            return nk_true;
        }
        p = (*end == ';') ? end + 1 : end;
    }
    return nk_false;
}

NK_API struct nk_rect nk_console_file_render(nk_console* console) {
    NK_ASSERT(console != NULL);
    NK_ASSERT(console->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)console->data;

    nk_console_layout_widget(console);

    // Display the label (skipped in file_action mode - it becomes the button text instead).
    if (!data->file_action && console->label != NULL && console->label[0] != '\0') {
        if (!nk_console_is_active_widget(console)) {
            nk_widget_disable_begin(console->ctx);
        }
        if (console->label_length > 0) {
            nk_text(console->ctx, console->label, console->label_length, NK_TEXT_LEFT);
        }
        else {
            nk_label(console->ctx, console->label, NK_TEXT_LEFT);
        }
        if (!nk_console_is_active_widget(console)) {
            nk_widget_disable_end(console->ctx);
        }
    }

    // Display the mocked button
    int swap_columns = console->columns;
    const char* button_label = NULL;
    int button_label_length = 0;
    console->columns = 0;
    if (data->file_path_buffer != NULL && data->file_path_buffer[0] != '\0') {
        button_label = nk_console_file_basename(data->file_path_buffer);
    }
    else if (data->file_action && console->label != NULL && console->label[0] != '\0') {
        // In file_action mode, use the widget label as the button text.
        button_label = console->label;
        button_label_length = console->label_length;
    }
    else {
        button_label = data->select_directory ? "[Select Directory]" : "[Select a File]";
    }
    struct nk_rect widget_bounds = nk_console_button_render_label(console, button_label, button_label_length);
    console->columns = swap_columns;

    return widget_bounds;
}

/**
 * Gets the file widget from a child button.
 *
 * @internal
 */
static nk_console* nk_console_file_button_get_file_widget(nk_console* button) {
    NK_ASSERT(button != NULL);
    if (button->type == NK_CONSOLE_FILE) {
        return button;
    }
    while (button->parent != NULL) {
        button = button->parent;
        if (button->type == NK_CONSOLE_FILE) {
            return button;
        }
    }

    return NULL;
}

/**
 * Free all file entries stored in the file data.
 *
 * @internal
 */
static void nk_console_file_entries_clear(nk_console_file_data* data) {
    NK_ASSERT(data != NULL);
    for (size_t i = 0; i < cvector_size(data->entries); i++) {
        nk_console_string_set(&data->entries[i].label, NULL, 0);
    }
    cvector_clear(data->entries);
}

#if defined(NK_CONSOLE_FILE_SDL_NATIVE_DIALOG) && SDL_MAJOR_VERSION >= 3
/**
 * A native file dialog open for a file widget.
 *
 * SDL can't cancel a dialog, so its callback may run after the widget is gone. The request
 * outlives both: a destroyed widget only clears `file`, and the request is freed on the main
 * thread once the dialog's result has been handled.
 *
 * @internal
 */
typedef struct nk_console_file_sdl_dialog {
    nk_console* file; /** The widget the dialog is for, or NULL once the widget is destroyed. Only used on the main thread. */
    SDL_DialogFileFilter* filters; /** The dialog's filters, which SDL requires to stay valid until its callback runs. */
    char* path; /** The selected path, or NULL when the dialog was cancelled. */
    nk_bool failed; /** True when the dialog couldn't be shown. */
} nk_console_file_sdl_dialog;
#endif

/**
 * Event handler: Destroy the file widget.
 *
 * @internal
 */
static void nk_console_file_event_destroy(nk_console* file, void* user_data) {
    NK_UNUSED(user_data);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;

    // Free the extension filter.
    nk_console_string_set(&data->filter, NULL, 0);

#if defined(NK_CONSOLE_FILE_SDL_NATIVE_DIALOG) && SDL_MAJOR_VERSION >= 3
    // A dialog that's still open outlives the widget, so leave it nothing to report back to.
    if (data->sdl_dialog != NULL) {
        ((nk_console_file_sdl_dialog*)data->sdl_dialog)->file = NULL;
        data->sdl_dialog = NULL;
    }
#endif

    // Clear all the file entries.
    nk_console_file_entries_clear(data);
    cvector_free(data->entries);
    data->entries = NULL;
}

#ifdef NK_CONSOLE_FILE_ADD_FILES
/**
 * get_label callback for the file list view. Appends "/" to directory entries.
 *
 * @internal
 */
static const char* nk_console_file_list_view_get_label(struct nk_console* list_view, nk_uint index) {
    nk_console* file = nk_console_file_button_get_file_widget(list_view);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;
    if (cvector_empty(data->entries)) {
        return "(Empty directory)";
    }
    if (index >= cvector_size(data->entries)) {
        return NULL;
    }
    nk_console_file_entry* entry = &data->entries[index];
    if (entry->is_directory) {
        nk_size len = (nk_size)nk_strlen(entry->label);
        if (len + 2 > sizeof(data->dir_label_buf)) {
            return entry->label;
        }
        NK_MEMCPY(data->dir_label_buf, entry->label, len);
        data->dir_label_buf[len] = '/';
        data->dir_label_buf[len + 1] = '\0';
        return data->dir_label_buf;
    }
    return entry->label;
}
#endif

NK_API void nk_console_file_normalize_path(char* buf, int size) {
    NK_ASSERT(buf != NULL);
    if (size <= 0 || buf[0] == '\0') return;

    char tmp[NK_CONSOLE_FILE_PATH_MAX];
    int tmp_len = 0;
    int seg_ends[NK_CONSOLE_FILE_PATH_MAX / 2 + 1];
    int seg_count = 0;

    const char* p = buf;
    nk_bool absolute = (*p == '/' || *p == '\\');
    if (absolute) {
        tmp[tmp_len++] = '/';
        p++;
        while (*p == '/' || *p == '\\') p++;
    }

    while (*p != '\0') {
        while (*p == '/' || *p == '\\') p++;
        if (*p == '\0') break;

        const char* seg = p;
        while (*p != '\0' && *p != '/' && *p != '\\') p++;
        int seg_len = (int)(p - seg);

        if (seg_len == 1 && seg[0] == '.') continue;

        if (seg_len == 2 && seg[0] == '.' && seg[1] == '.') {
            if (seg_count > 0) {
                seg_count--;
                tmp_len = seg_ends[seg_count];
            }
            else if (!absolute) {
                int restore_len = tmp_len;
                if (restore_len > 0 && tmp[restore_len - 1] != '/') {
                    if (tmp_len < size - 1) tmp[tmp_len++] = '/';
                }
                if (tmp_len + 2 < size) {
                    tmp[tmp_len++] = '.';
                    tmp[tmp_len++] = '.';
                }
            }
            continue;
        }

        int restore_len = tmp_len;
        if (tmp_len > 0 && tmp[tmp_len - 1] != '/') {
            if (tmp_len < size - 1) tmp[tmp_len++] = '/';
        }
        if (tmp_len + seg_len < size) {
            NK_MEMCPY(tmp + tmp_len, seg, (nk_size)seg_len);
            tmp_len += seg_len;
        }
        if (seg_count < NK_CONSOLE_FILE_PATH_MAX / 2) {
            seg_ends[seg_count++] = restore_len;
        }
    }

    tmp[tmp_len] = '\0';
    if (tmp_len < size) {
        NK_MEMCPY(buf, tmp, (nk_size)(tmp_len + 1));
    }
}

/**
 * Appends a path component to the path, inserting a forward-slash separator.
 *
 * @param path The path to append to, which is NK_CONSOLE_FILE_PATH_MAX in size.
 *
 * @return nk_false if the result would overflow the buffer, leaving it as it was.
 *
 * @internal
 */
static nk_bool nk_console_file_append_path(char* path, const char* label) {
    int len = nk_strlen(path);
    int label_len = nk_strlen(label);

    int dir_len_after_slash = (len == 1 && path[0] == '.') ? 0 : (len > 0 ? len + 1 : 0);
    if (dir_len_after_slash + label_len + 1 > NK_CONSOLE_FILE_PATH_MAX) {
        return nk_false;
    }

    if (dir_len_after_slash > 0) {
        path[len] = '/';
    }
    NK_MEMCPY(path + dir_len_after_slash, label, (nk_size)(label_len + 1));
    nk_console_file_normalize_path(path, NK_CONSOLE_FILE_PATH_MAX);
    return nk_true;
}

/**
 * Appends a path component to data->directory.
 * Returns nk_false and shows an error if the result would overflow the buffer.
 *
 * @internal
 */
static nk_bool nk_console_file_append_to_directory(nk_console_file_data* data, nk_console* file, const char* label) {
    if (!nk_console_file_append_path(data->directory, label)) {
        nk_console_show_message(file, "Error: File path is too long.");
        return nk_false;
    }
    return nk_true;
}

/**
 * Gets the focused entry in the file browser, or NULL when something else is focused.
 *
 * @internal
 */
static nk_console_file_entry* nk_console_file_focused_entry(nk_console* file) {
    nk_console_file_data* data = (nk_console_file_data*)file->data;
    if (file->activeWidget == NULL) {
        return NULL;
    }

    // The first children are the cancel, current directory and parent directory buttons.
    int index = nk_console_get_widget_index(file->activeWidget) - 3;
    if (index >= 0 && file->activeWidget->type == NK_CONSOLE_LIST_VIEW) {
        index = (int)((nk_console_list_view_data*)file->activeWidget->data)->selected;
    }
    return index >= 0 && index < (int)cvector_size(data->entries) ? &data->entries[index] : NULL;
}

NK_API const char* nk_console_file_get_entry_path(nk_console* widget, nk_bool* is_directory) {
    nk_console* file = nk_console_file_button_get_file_widget(widget);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;
    nk_console_file_entry* entry = nk_console_file_focused_entry(file);
    if (entry == NULL) {
        return NULL;
    }

    NK_MEMCPY(data->entry_path, data->directory, (nk_size)(nk_strlen(data->directory) + 1));
    if (!nk_console_file_append_path(data->entry_path, entry->label)) {
        return NULL;
    }
    if (is_directory != NULL) {
        *is_directory = entry->is_directory;
    }
    return data->entry_path;
}

NK_API nk_console* nk_console_file_get_entry_context_menu(nk_console* file) {
    file = nk_console_file_button_get_file_widget(file);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    return nk_console_file_focused_entry(file) != NULL ? nk_console_context_menu(file->activeWidget) : NULL;
}

#ifdef NK_CONSOLE_FILE_ADD_FILES
/**
 * Event handler to have the file widget fill in an entry's context menu before it opens.
 *
 * @internal
 */
static void nk_console_file_entry_event_context_menu(nk_console* widget, void* user_data) {
    NK_UNUSED(user_data);
    nk_console* file = nk_console_file_button_get_file_widget(widget);
    NK_ASSERT(file != NULL);

    // The actions are for the entry they were added for, and a list view shares its menu between all of its entries.
    if (widget->context_menu != NULL) {
        nk_console_free_children(widget->context_menu);
    }
    if (nk_console_file_focused_entry(file) != NULL) {
        nk_console_trigger_event(file, NK_CONSOLE_EVENT_FILE_CONTEXT_MENU);
    }
}
#endif

/**
 * Copies data->directory into the file path buffer and triggers the changed event.
 * Shows the given error message instead if it doesn't fit.
 *
 * @internal
 */
static void nk_console_file_copy_directory_to_buffer(nk_console_file_data* data, nk_console* file, const char* error) {
    int desired_length = nk_strlen(data->directory);
    if (desired_length >= data->file_path_buffer_size) {
        nk_console_show_message(file, error);
        return;
    }
    NK_MEMCPY(data->file_path_buffer, data->directory, (nk_size)desired_length);
    data->file_path_buffer[desired_length] = '\0';
    nk_console_trigger_event(file, NK_CONSOLE_EVENT_CHANGED);
}

#ifdef NK_CONSOLE_FILE_ADD_FILES
/**
 * Click handler for the file list view. Navigates into directories or selects files.
 *
 * @internal
 */
static void nk_console_file_list_view_onclick(nk_console* list_view, void* user_data) {
    NK_UNUSED(user_data);
    nk_console* file = nk_console_file_button_get_file_widget(list_view);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;

    nk_console_list_view_data* lv_data = (nk_console_list_view_data*)list_view->data;
    nk_uint selected = lv_data->selected;
    if (selected >= cvector_size(data->entries)) {
        return;
    }

    nk_console_file_entry* entry = &data->entries[selected];
    if (!nk_console_file_append_to_directory(data, file, entry->label)) {
        return;
    }

    if (entry->is_directory) {
        // Navigate into the directory.
        nk_console_set_active_parent(file);
        nk_console_add_event(file, NK_CONSOLE_EVENT_POST_RENDER_ONCE, &nk_console_file_refresh);
    }
    else {
        // Copy the path to the file buffer.
        nk_console_file_copy_directory_to_buffer(data, file, "Error: File path is too long.");

        // Exit the file browser.
        nk_console_navigate_back(file);
    }
}
#endif

/**
 * Click handler for the "select this directory" button in directory-selection mode.
 *
 * @internal
 */
static void nk_console_file_select_dir_onclick(nk_console* button, void* user_data) {
    NK_UNUSED(user_data);
    nk_console* file = nk_console_file_button_get_file_widget(button);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;

    nk_console_file_copy_directory_to_buffer(data, file, "Error: Directory path is too long.");

    // Exit the file browser.
    nk_console_navigate_back(file);
}

/**
 * Event hanlder for when the user clicks on an individual file entry.
 *
 * @internal
 */
static void nk_console_file_entry_onclick(nk_console* button, void* user_data) {
    NK_UNUSED(user_data);
    NK_ASSERT(button != NULL);
    if (button->label == NULL) {
        return;
    }

    nk_console* file = nk_console_file_button_get_file_widget(button);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);

    nk_console_file_data* data = (nk_console_file_data*)file->data;
    if (!nk_console_file_append_to_directory(data, file, button->label)) {
        return;
    }

    // Navigate into the directory (or back to parent via "..").
    nk_console_set_active_parent(file);
    nk_console_add_event(file, NK_CONSOLE_EVENT_POST_RENDER_ONCE, &nk_console_file_refresh);
}

#ifdef NK_CONSOLE_FILE_ADD_FILES
/**
 * Click handler for file entry buttons (non-directory) in button view mode.
 *
 * @internal
 */
static void nk_console_file_button_file_onclick(nk_console* button, void* user_data) {
    NK_UNUSED(user_data);
    NK_ASSERT(button != NULL);
    if (button->label == NULL) {
        return;
    }
    nk_console* file = nk_console_file_button_get_file_widget(button);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;
    if (!nk_console_file_append_to_directory(data, file, button->label)) {
        return;
    }
    nk_console_file_copy_directory_to_buffer(data, file, "Error: File path is too long.");
    nk_console_navigate_back(file);
}
#endif

NK_API nk_console* nk_console_file_add_entry(nk_console* parent, const char* path, nk_bool is_directory) {
    NK_ASSERT(parent != NULL);
    NK_ASSERT(path != NULL);
    if (path[0] == '\0') {
        return NULL;
    }

    nk_console* file = nk_console_file_button_get_file_widget(parent);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);

    nk_console_file_data* data = (nk_console_file_data*)file->data;

    // Are we only selecting directories?
    if (is_directory == nk_false && data->select_directory == nk_true) {
        return NULL;
    }

    int len = nk_strlen(path);

    // Ignore the current directory.
    if (len == 1 && path[0] == '.') {
        return NULL;
    }
    else if (len == 2 && path[0] == '.' && path[1] == '.') {
        // Ignore the parent directory.
        return NULL;
    }

    // Apply the extension filter to files (directories are never filtered out).
    const char* basename = nk_console_file_basename(path);
    if (!is_directory && !nk_console_file_matches_filter(basename, data->filter)) {
        return NULL;
    }

    nk_console_file_entry entry;
    entry.label = NULL;
    if (!nk_console_string_set(&entry.label, basename, 0)) {
        return NULL;
    }
    entry.is_directory = is_directory;
    cvector_push_back(data->entries, entry);

    // Return the file widget as a non-NULL success indicator.
    return file;
}

/**
 * Gets the length of the directory string of the given file path.
 *
 * @internal
 */
static int nk_console_file_get_directory_len(const char* file_path) {
    NK_ASSERT(file_path != NULL);
    int len = nk_strlen(file_path);
    for (int i = len - 1; i > 0; i--) {
        if (file_path[i] == '\\' || file_path[i] == '/') {
            return i;
        }
    }
    return 0;
}

#ifdef NK_CONSOLE_FILE_ADD_FILES
/**
 * Comparison function for sorting file entries: directories before files, then alphabetically.
 *
 * @internal
 */
static int nk_console_file_entry_compare(const void* a, const void* b) {
    const nk_console_file_entry* ea = (const nk_console_file_entry*)a;
    const nk_console_file_entry* eb = (const nk_console_file_entry*)b;
    if (ea->is_directory != eb->is_directory) {
        return ea->is_directory ? -1 : 1;
    }
    return NK_STRCMP(ea->label, eb->label);
}
#endif

/**
 * Fills the list view with the files in the current directory.
 */
NK_API void nk_console_file_refresh(nk_console* widget, void* user_data) {
    NK_UNUSED(user_data);
    widget = nk_console_file_button_get_file_widget(widget);
    NK_ASSERT(widget != NULL);
    NK_ASSERT(widget->data != NULL);

    nk_console_file_data* data = (nk_console_file_data*)widget->data;

    // Clear existing entries.
    nk_console_file_entries_clear(data);

    // Build the static children (cancel, directory label, parent dir button) on the first call only.
    // children[1]'s label points directly to data->directory, so it auto-updates on subsequent calls.
    if (widget->children == NULL || cvector_empty(widget->children)) {
        // Add the back/cancel button
        nk_console* cancelButton = nk_console_button_onclick(widget, "Cancel", &nk_console_button_back);
        nk_console_button_set_symbol(cancelButton, NK_SYMBOL_X);

        // Show the active directory.
        if (!data->select_directory) {
            // Active directory label
            nk_console* activeLabel = nk_console_label(widget, NULL);
            nk_console_set_label_static(activeLabel, data->directory, 0);
            activeLabel->alignment = NK_TEXT_CENTERED;
        }
        else {
            // Add a button to select the current directory.
            nk_console* button = nk_console_button(widget, NULL);
            nk_console_set_label_static(button, data->directory, 0);
            nk_console_button_set_symbol(button, NK_SYMBOL_CIRCLE_SOLID);
            nk_console_set_tooltip(button, "Use this directory");
            nk_console_add_event(button, NK_CONSOLE_EVENT_CLICKED, &nk_console_file_select_dir_onclick);
        }

        // Add the parent directory button
        nk_console* parent_directory_button = nk_console_button_onclick(widget, "..", &nk_console_file_entry_onclick);
        nk_console_button_set_symbol(parent_directory_button, NK_SYMBOL_TRIANGLE_LEFT);
        nk_console_set_tooltip(parent_directory_button, "Navigate to the parent directory");
    }

    // Focus the parent directory button (always children[2]).
    NK_ASSERT(cvector_size(widget->children) > 2 && widget->children[2] != NULL);
    nk_console_set_active_widget(widget->children[2]);

    // The entry listing is being rebuilt, so any retained scroll position is meaningless. Scroll back to the top.
    if (widget->ctx != NULL && widget->ctx->current != NULL) {
        nk_window_set_scroll(widget->ctx, 0, 0);
    }

#ifdef NK_CONSOLE_FILE_ADD_FILES
    // Populate the entries array via the file system callback.
    NK_CONSOLE_FILE_ADD_FILES(widget, data->directory);

    // Sort entries: directories first, then files, both alphabetically.
    if (!cvector_empty(data->entries)) {
        NK_QSORT(data->entries, cvector_size(data->entries), sizeof(nk_console_file_entry), nk_console_file_entry_compare);
    }

    if (data->use_list_view) {
        // Show at least 1 item so the get_label callback can display "[Empty]".
        nk_uint display_count = cvector_empty(data->entries) ? 1 : (nk_uint)cvector_size(data->entries);
        if (cvector_size(widget->children) >= 4 && widget->children[3]->type == NK_CONSOLE_LIST_VIEW) {
            // Update the existing list view in place.
            nk_console_list_view_set_item_count(widget->children[3], display_count);
        }
        else {
            // Remove any old button-mode children before creating the list view.
            while (cvector_size(widget->children) > 3) {
                size_t idx = cvector_size(widget->children) - 1;
                nk_console* child = widget->children[idx];
                cvector_erase(widget->children, idx);
                nk_console_free(child);
            }
            nk_console* list_view = nk_console_list_view(widget, "file_entries", 10, display_count, &nk_console_file_list_view_get_label);
            nk_console_add_event(list_view, NK_CONSOLE_EVENT_CLICKED, &nk_console_file_list_view_onclick);
            nk_console_add_event(list_view, NK_CONSOLE_EVENT_CONTEXT_MENU, &nk_console_file_entry_event_context_menu);
        }
    }
    else {
        // Button mode: remove old entry children (list view or previous button entries).
        while (cvector_size(widget->children) > 3) {
            size_t idx = cvector_size(widget->children) - 1;
            nk_console* child = widget->children[idx];
            cvector_erase(widget->children, idx);
            nk_console_free(child);
        }

        if (cvector_empty(data->entries)) {
            nk_console* empty_label = nk_console_label(widget, "[Empty Directory]");
            empty_label->alignment = NK_TEXT_CENTERED;
            empty_label->disabled = nk_true;
        }
        else {
            for (size_t i = 0; i < cvector_size(data->entries); i++) {
                nk_console_file_entry* entry = &data->entries[i];
                nk_console* btn = nk_console_button_onclick(widget, entry->label, entry->is_directory ? &nk_console_file_entry_onclick : &nk_console_file_button_file_onclick);
                if (entry->is_directory) {
                    nk_console_button_set_symbol(btn, NK_SYMBOL_TRIANGLE_RIGHT);
                }
                nk_console_add_event(btn, NK_CONSOLE_EVENT_CONTEXT_MENU, &nk_console_file_entry_event_context_menu);
            }
        }

        // Focus the first entry button if available.
        if (cvector_size(widget->children) > 3) {
            nk_console_set_active_widget(widget->children[3]);
        }
    }
#else
    // NK_CONSOLE_FILE_ADD_FILES is undefined, so back out.
    nk_console_show_message(widget, "Error: File system not available.");

    // Go back to the parent widget, and disable the widget.
    if (widget->parent != NULL) {
        widget->disabled = nk_true;
        nk_console_set_active_parent(widget->parent);
    }
#endif
}

/**
 * Event handler to clear out unneeded data for the file widget.
 *
 * Only the browser's listing goes; the widget's settings, like its extension filter, stay for the
 * next time it opens.
 *
 * @see nk_console_file_event_back
 * @internal
 */
static void nk_console_file_event_back_post_render(nk_console* file, void* user_data) {
    NK_UNUSED(user_data);

    // Remove all the children, since we don't need them.
    nk_console_free_children(file);

    // Clear out all the file entries too.
    nk_console_file_data* data = (nk_console_file_data*)file->data;
    if (data != NULL) {
        nk_console_file_entries_clear(data);
        cvector_free(data->entries);
        data->entries = NULL;
    }
}

/**
 * Event handler to clear out all unneeded data when not using the widget.
 * @internal
 */
static void nk_console_file_event_back(nk_console* file, void* user_data) {
    NK_UNUSED(user_data);
    // Clear it out at post-render to avoid segfaults.
    nk_console_add_event(file, NK_CONSOLE_EVENT_POST_RENDER_ONCE, &nk_console_file_event_back_post_render);
}

static void nk_console_file_open_browser(nk_console* file);

/**
 * Event handler: Called when the make file button is clicked.
 *
 * Will build out the sub-elements to select a file.
 *
 * @internal
 */
#if defined(NK_CONSOLE_FILE_SDL_NATIVE_DIALOG) && SDL_MAJOR_VERSION >= 3
/**
 * Whether a mouse click activated the file widget this frame, rather than the keyboard or a gamepad.
 * @internal
 */
static nk_bool nk_console_file_mouse_activated(nk_console* file) {
    if (file->ctx == NULL || nk_console_button_pushed(file, NK_GAMEPAD_BUTTON_A)) {
        return nk_false;
    }
    const struct nk_input* in = &file->ctx->input;
    return nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT) || nk_input_is_mouse_released(in, NK_BUTTON_LEFT);
}

/**
 * SDL_MainThreadCallback that hands a finished dialog's result to its widget, when the widget
 * still exists, and frees the dialog request.
 *
 * A dialog that couldn't be shown opens the built-in file browser instead.
 *
 * @internal
 */
static void nk_console_file_sdl_dialog_finish(void* userdata) {
    nk_console_file_sdl_dialog* dialog = (nk_console_file_sdl_dialog*)userdata;
    nk_console* file = dialog->file;
    nk_console_file_data* data = file != NULL ? (nk_console_file_data*)file->data : NULL;
    if (data != NULL) {
        if (data->sdl_dialog == dialog) {
            data->sdl_dialog = NULL;
        }
        if (dialog->failed) {
            nk_console_file_open_browser(file);
        }
        else if (dialog->path != NULL) {
            int len = nk_strlen(dialog->path);
            if (len < data->file_path_buffer_size) {
                NK_MEMCPY(data->file_path_buffer, dialog->path, (nk_size)(len + 1));
                nk_console_trigger_event(file, NK_CONSOLE_EVENT_CHANGED);
            }
        }
    }

    if (dialog->filters != NULL) {
        NK_CONSOLE_FREE(nk_handle_id(0), dialog->filters);
    }
    SDL_free(dialog->path);
    SDL_free(dialog);
}

/**
 * SDL_DialogFileCallback fired when the native file/folder picker closes.
 *
 * SDL may invoke this from a different thread than the one that opened the
 * dialog, and after the widget is destroyed, so it only records the result in
 * the dialog request and hands it to the main thread, which owns the widget,
 * via SDL_RunOnMainThread(). That also orders these writes before the main
 * thread reads them.
 *
 * @internal
 */
static void nk_console_file_sdl_dialog_callback(void* userdata, const char* const* filelist, int filter) {
    NK_UNUSED(filter);
    nk_console_file_sdl_dialog* dialog = (nk_console_file_sdl_dialog*)userdata;
    if (filelist == NULL) {
        /* The dialog couldn't be shown, so browse with the built-in file browser instead. */
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "nk_console: file dialog failed, using the built-in browser: %s", SDL_GetError());
        dialog->failed = nk_true;
    }
    else if (filelist[0] != NULL) {
        dialog->path = SDL_strdup(filelist[0]);
    }

    // On the main thread this runs right away. Should SDL fail to queue it from another thread,
    // the request is leaked rather than freed while the widget may still point at it.
    SDL_RunOnMainThread(nk_console_file_sdl_dialog_finish, dialog, false);
}

/**
 * Build a heap-allocated array of SDL_DialogFileFilter from the semicolon-separated filter string.
 * Returns NULL if filter is NULL or empty. SDL requires the array to remain valid at least until
 * the dialog callback is invoked, so the dialog request owns it, and frees it once the dialog
 * has finished.
 * @internal
 */
static SDL_DialogFileFilter* nk_console_file_build_sdl_filters(const char* filter, int* out_count) {
    *out_count = 0;
    if (filter == NULL || filter[0] == '\0') return NULL;
    int filter_len = nk_strlen(filter);
    /* Allocate the filter struct and pattern string in one block. */
    SDL_DialogFileFilter* filters = (SDL_DialogFileFilter*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(SDL_DialogFileFilter) + (nk_size)(filter_len + 1));
    if (filters == NULL) return NULL;
    /* Pattern string lives right after the struct. */
    char* sdl_pattern = (char*)(filters + 1);
    /* Strip the leading dot of each entry for the SDL pattern (SDL uses "png;jpg" not ".png;.jpg").
     * Dots within an extension are kept, so ".tar.gz" becomes "tar.gz". */
    int p = 0;
    const char* src = filter;
    nk_bool entry_start = nk_true;
    while (*src) {
        if (entry_start && *src == '.') {
            entry_start = nk_false;
            src++;
            continue;
        }
        entry_start = (*src == ';') ? nk_true : nk_false;
        sdl_pattern[p++] = *src;
        src++;
    }
    sdl_pattern[p] = '\0';
    filters[0].name = "Supported Files";
    filters[0].pattern = sdl_pattern;
    *out_count = 1;
    return filters;
}

/**
 * NK_CONSOLE_FILE_SDL_WINDOW: Resolves the file widget to the SDL_Window that owns it.
 *
 * Define it when the application wants to name the window explicitly, for example when
 * several windows are open and the focused one isn't the one holding the console.
 */
#ifndef NK_CONSOLE_FILE_SDL_WINDOW
#define NK_CONSOLE_FILE_SDL_WINDOW(c) NULL
#endif

/**
 * Find the SDL_Window that the native file dialog should be modal to.
 *
 * Prefers the window given by NK_CONSOLE_FILE_SDL_WINDOW(), then the window holding
 * input focus, and finally the application's first window. A NULL result makes SDL
 * show the dialog without a parent, so it isn't modal to anything.
 *
 * @internal
 */
static SDL_Window* nk_console_file_sdl_dialog_window(nk_console* file) {
    NK_UNUSED(file);

    SDL_Window* window = NK_CONSOLE_FILE_SDL_WINDOW(file);
    if (window != NULL) {
        return window;
    }

    // The console is being interacted with, so its window is the one with focus.
    window = SDL_GetKeyboardFocus();
    if (window != NULL) {
        return window;
    }

    window = SDL_GetMouseFocus();
    if (window != NULL) {
        return window;
    }

    // Nothing has focus, so fall back to the first window the application created.
    int window_count = 0;
    SDL_Window** windows = SDL_GetWindows(&window_count);
    if (windows != NULL) {
        if (window_count > 0) {
            window = windows[0];
        }
        SDL_free(windows);
    }

    return window;
}
#endif /* NK_CONSOLE_FILE_SDL_NATIVE_DIALOG */

static void nk_console_file_event_clicked(nk_console* button, void* user_data) {
    NK_UNUSED(user_data);
    NK_ASSERT(button != NULL);
    NK_ASSERT(button->data != NULL);

    nk_console* file = nk_console_file_button_get_file_widget(button);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);

#if defined(NK_CONSOLE_FILE_SDL_NATIVE_DIALOG) && SDL_MAJOR_VERSION >= 3
    // Only mouse users get the native dialog; keyboard and gamepad users get the built-in browser.
    nk_console_file_sdl_dialog* dialog = !nk_console_file_mouse_activated(file) ? NULL : (nk_console_file_sdl_dialog*)SDL_calloc(1, sizeof(nk_console_file_sdl_dialog));
    if (dialog != NULL) {
        nk_console_file_data* data = (nk_console_file_data*)file->data;

        // A dialog that's still open finishes on its own; only the new one reports back.
        if (data->sdl_dialog != NULL) {
            ((nk_console_file_sdl_dialog*)data->sdl_dialog)->file = NULL;
        }
        dialog->file = file;
        data->sdl_dialog = dialog;

        // Parent the dialog to the application's window so that it displays as a modal.
        SDL_Window* sdl_window = nk_console_file_sdl_dialog_window(file);

        // SDL requires the filters to stay valid until the dialog callback is invoked,
        // so the dialog request keeps them.
        int filter_count = 0;
        dialog->filters = nk_console_file_build_sdl_filters(data->filter, &filter_count);
        const char* starting = data->starting_directory[0] ? data->starting_directory : NULL;

        // The dialog can finish, and free its request, before these return.
        if (data->select_directory) {
            SDL_ShowOpenFolderDialog(nk_console_file_sdl_dialog_callback, dialog, sdl_window, starting, false);
        }
        else {
            SDL_ShowOpenFileDialog(nk_console_file_sdl_dialog_callback, dialog, sdl_window, dialog->filters, filter_count, starting, false);
        }
        return;
    }
#endif /* NK_CONSOLE_FILE_SDL_NATIVE_DIALOG */

    nk_console_file_open_browser(file);
}

/**
 * Open the built-in file browser on the file widget.
 * @internal
 */
static void nk_console_file_open_browser(nk_console* file) {
    nk_console_file_data* data = (nk_console_file_data*)file->data;
    NK_ASSERT(data != NULL);

    if (data->starting_directory[0] != '\0') {
        int len = nk_strlen(data->starting_directory);
        NK_MEMCPY(data->directory, data->starting_directory, (nk_size)(len + 1));
    }
    else {
        int directory_len = nk_console_file_get_directory_len(data->file_path_buffer);
        if (directory_len >= NK_CONSOLE_FILE_PATH_MAX) {
            // Too long to browse; fall back to the current working directory.
            nk_console_show_message(file, "Error: File path is too long.");
            directory_len = 0;
        }
        NK_MEMCPY(data->directory, data->file_path_buffer, (nk_size)directory_len);
        data->directory[directory_len] = '\0';

        if (nk_strlen(data->directory) == 0) {
            // TODO: file: Make get current working directory function.
            data->directory[0] = '.';
            data->directory[1] = '\0';
        }
    }

    // Set the active parent to the file widget, and refresh it after rendering everything else.
    nk_console_set_active_parent(file);
    nk_console_add_event(file, NK_CONSOLE_EVENT_POST_RENDER_ONCE, &nk_console_file_refresh);
}

NK_API void nk_console_file_set_list_view(nk_console* file, nk_bool use_list_view) {
    file = nk_console_file_button_get_file_widget(file);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;
    data->use_list_view = use_list_view;
}

NK_API nk_bool nk_console_file_get_list_view(nk_console* file) {
    file = nk_console_file_button_get_file_widget(file);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;
    return data->use_list_view;
}

NK_API void nk_console_file_set_file_user_data(nk_console* file, void* user_data) {
    file = nk_console_file_button_get_file_widget(file);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;
    data->file_user_data = user_data;
}

NK_API void* nk_console_file_get_file_user_data(nk_console* file) {
    file = nk_console_file_button_get_file_widget(file);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;
    return data->file_user_data;
}

NK_API void nk_console_file_set_directory(nk_console* file, const char* directory) {
    file = nk_console_file_button_get_file_widget(file);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;
    if (directory == NULL || directory[0] == '\0') {
        data->starting_directory[0] = '\0';
        return;
    }
    int len = nk_strlen(directory);
    if (len >= NK_CONSOLE_FILE_PATH_MAX) {
        NK_ASSERT(0); // Directory path too long
        return;
    }
    NK_MEMCPY(data->starting_directory, directory, (nk_size)(len + 1));
}

NK_API const char* nk_console_file_get_directory(nk_console* file) {
    file = nk_console_file_button_get_file_widget(file);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;
    return data->starting_directory;
}

NK_API void nk_console_file_set_filter(nk_console* file, const char* filter) {
    file = nk_console_file_button_get_file_widget(file);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;

    nk_console_string_set(&data->filter, filter != NULL && filter[0] != '\0' ? filter : NULL, 0);
}

NK_API const char* nk_console_file_get_filter(nk_console* file) {
    file = nk_console_file_button_get_file_widget(file);
    NK_ASSERT(file != NULL);
    NK_ASSERT(file->data != NULL);
    nk_console_file_data* data = (nk_console_file_data*)file->data;
    return data->filter;
}

NK_API nk_console* nk_console_file(nk_console* parent, const char* label, char* file_path_buffer, int file_path_buffer_size) {
    NK_ASSERT(parent != NULL);
    NK_ASSERT(file_path_buffer != NULL);
    NK_ASSERT(file_path_buffer_size > 0);

    // Create the widget data.
    nk_console_file_data* data = (nk_console_file_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_file_data));
    if (data == NULL) return NULL;
    nk_zero(data, sizeof(nk_console_file_data));

    data->file_path_buffer = file_path_buffer;
    data->file_path_buffer_size = file_path_buffer_size;

    nk_console* widget = nk_console_label(parent, label);
    widget->type = NK_CONSOLE_FILE;
    widget->columns = label == NULL ? 1 : 2;
    widget->render = nk_console_file_render;
    widget->selectable = nk_true;
    widget->data = data;

    nk_console_add_event(widget, NK_CONSOLE_EVENT_CLICKED, &nk_console_file_event_clicked);
    nk_console_add_event(widget, NK_CONSOLE_EVENT_BACK, &nk_console_file_event_back);
    nk_console_add_event(widget, NK_CONSOLE_EVENT_DESTROYED, &nk_console_file_event_destroy);

    return widget;
}

NK_API nk_console* nk_console_dir(nk_console* parent, const char* label, char* dir_buffer, int dir_buffer_size) {
    nk_console* widget = nk_console_file(parent, label, dir_buffer, dir_buffer_size);
    if (widget == NULL) {
        return NULL;
    }

    nk_console_file_data* data = (nk_console_file_data*)widget->data;
    data->select_directory = nk_true;

    return widget;
}

NK_API nk_console* nk_console_file_action(nk_console* parent, const char* label, char* file_path_buffer, int file_path_buffer_size) {
    nk_console* widget = nk_console_file(parent, label, file_path_buffer, file_path_buffer_size);
    if (widget == NULL) {
        return NULL;
    }

    nk_console_file_data* data = (nk_console_file_data*)widget->data;
    data->file_action = nk_true;
    widget->columns = 1;

    return widget;
}

NK_API nk_console* nk_console_dir_action(nk_console* parent, const char* label, char* dir_buffer, int dir_buffer_size) {
    nk_console* widget = nk_console_file_action(parent, label, dir_buffer, dir_buffer_size);
    if (widget == NULL) {
        return NULL;
    }

    nk_console_file_data* data = (nk_console_file_data*)widget->data;
    data->select_directory = nk_true;

    return widget;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_FILE_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
