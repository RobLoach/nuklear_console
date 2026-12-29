#ifndef NK_CONSOLE_KEY_VALUE_H__
#define NK_CONSOLE_KEY_VALUE_H__

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add a non-interactive key/value row to @p parent, like "Version    1.2.0".
 *
 * This is a row with two labels: the key on the left, and the right-aligned value. Both strings are copied.
 *
 * @param parent The parent widget. This can't be a row, as rows can't be nested.
 * @param key The key text, displayed in the first column.
 * @param value The value text, displayed in the second column.
 *
 * @return The new row.
 */
NK_API nk_console* nk_console_key_value(nk_console* parent, const char* key, const char* value);
/** Replace the key text of the key/value @p widget. The string is copied. */
NK_API void nk_console_key_value_set_key(nk_console* widget, const char* key);
/** Replace the value text of the key/value @p widget. The string is copied. */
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

/**
 * Set the text of the label at the given @p index to a copy of @p text, which is stored in the label's data.
 */
static void nk_console_key_value_set_text(nk_console* widget, int index, const char* text) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(cvector_size(widget->children) == 2);
    nk_console* label = widget->children[index];

    // Empty labels don't take up a column, so use a space to keep the value on the right.
    if (text == NULL || text[0] == '\0') {
        text = " ";
    }

    nk_size size = (nk_size)nk_strlen(text) + 1;
    char* copy = (char*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, size);
    if (copy == NULL) return;
    NK_MEMCPY(copy, text, size);

    // Free the old text last, as the new text may be part of it.
    nk_console_mfree(nk_handle_id(0), label->data);
    label->data = copy;
    nk_console_set_label(label, copy, 0);
}

NK_API nk_console* nk_console_key_value(nk_console* parent, const char* key, const char* value) {
    NK_ASSERT(parent != NULL);
    NK_ASSERT(parent->type != NK_CONSOLE_ROW);

    nk_console* row = nk_console_row_begin(parent);
    if (row == NULL) return NULL;
    nk_console_label(row, " ");

    // Left-aligned labels are drawn at the top of their row, so match that.
    nk_console_label(row, " ")->alignment = NK_TEXT_ALIGN_RIGHT | NK_TEXT_ALIGN_TOP;
    nk_console_key_value_set_key(row, key);
    nk_console_key_value_set_value(row, value);
    nk_console_row_end(row);
    return row;
}

NK_API void nk_console_key_value_set_key(nk_console* widget, const char* key) {
    nk_console_key_value_set_text(widget, 0, key);
}

NK_API void nk_console_key_value_set_value(nk_console* widget, const char* value) {
    nk_console_key_value_set_text(widget, 1, value);
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_KEY_VALUE_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
