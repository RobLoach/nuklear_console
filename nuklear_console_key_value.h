#ifndef NK_CONSOLE_KEY_VALUE_H__
#define NK_CONSOLE_KEY_VALUE_H__

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add a non-interactive key/value row to @p parent, like "Version    1.2.0".
 *
 * This is a row with two labels: the key on the left, and the right-aligned value. Both strings are referenced rather
 * than copied, so they must outlive the widget.
 *
 * @param parent The parent widget. This can't be a row, as rows can't be nested.
 * @param key The key text, displayed in the first column.
 * @param value The value text, displayed in the second column.
 *
 * @return The new row.
 */
NK_API nk_console* nk_console_key_value(nk_console* parent, const char* key, const char* value);
/** Replace the key text of the key/value @p widget. The string is referenced, not copied. */
NK_API void nk_console_key_value_set_key(nk_console* widget, const char* key);
/** Replace the value text of the key/value @p widget. The string is referenced, not copied. */
NK_API void nk_console_key_value_set_value(nk_console* widget, const char* value);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_KEY_VALUE_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_KEY_VALUE_IMPLEMENTATION_ONCE
#define NK_CONSOLE_KEY_VALUE_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

NK_API nk_console* nk_console_key_value(nk_console* parent, const char* key, const char* value) {
    NK_ASSERT(parent != NULL);
    NK_ASSERT(parent->type != NK_CONSOLE_ROW);

    nk_console* row = nk_console_row_begin(parent);
    if (row == NULL) return NULL;

    nk_console_label(row, key);

    // Left-aligned labels are drawn at the top of their row, so match that.
    nk_console_label(row, value)->alignment = NK_TEXT_ALIGN_RIGHT | NK_TEXT_ALIGN_TOP;
    nk_console_key_value_set_key(row, key);
    nk_console_row_end(row);
    return row;
}

NK_API void nk_console_key_value_set_key(nk_console* widget, const char* key) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(cvector_size(widget->children) == 2);

    // Empty labels don't take up a column, so use a space to keep the value on the right.
    nk_console_set_label(widget->children[0], key != NULL && key[0] != '\0' ? key : " ", 0);
}

NK_API void nk_console_key_value_set_value(nk_console* widget, const char* value) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(cvector_size(widget->children) == 2);
    nk_console_set_label(widget->children[1], value, 0);
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_KEY_VALUE_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
