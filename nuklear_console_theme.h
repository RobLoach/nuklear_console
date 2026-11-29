/**
 * @file Theme widgets, which apply nuklear_tinted color schemes.
 *
 * Include nuklear_tinted.h before nuklear_console.h to use them. Without nuklear_tinted, they're stubs that add no
 * widget and return NULL.
 *
 * @see https://github.com/robloach/nuklear_tinted
 */

#ifndef NK_CONSOLE_THEME_H__
#define NK_CONSOLE_THEME_H__

// Auto-detect nuklear_tinted is included. Use it if it is, place a stub otherwise.
#if defined(NUKLEAR_TINTED_H) && !defined(NK_CONSOLE_NO_TINTED) && !defined(NK_CONSOLE_TINTED)
#define NK_CONSOLE_TINTED
#endif

// The scheme types come from tinted-c, so name them by struct to declare the widgets without it.
struct tinted_scheme;
struct tinted8_scheme;

#ifndef NK_CONSOLE_THEME_DEFAULT_LABEL
/** The label for a NULL scheme, which applies Nuklear's default style. */
#define NK_CONSOLE_THEME_DEFAULT_LABEL "Default"
#endif

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add a combobox that applies the chosen tinted-c scheme to the context's style.
 *
 * The chosen scheme applies right away, and again whenever it changes. Handlers added to the returned widget for
 * NK_CONSOLE_EVENT_CHANGED run after the scheme applies, so they can adjust the style further.
 *
 * @param parent The parent widget.
 * @param label The combobox label.
 * @param schemes The schemes to choose from, by their names. A NULL entry applies Nuklear's default style, labelled
 * NK_CONSOLE_THEME_DEFAULT_LABEL. The array must outlive the widget.
 * @param count The number of schemes.
 * @param selected The index of the chosen scheme, which is kept in range.
 *
 * @return The new theme widget, or NULL without nuklear_tinted.
 */
NK_API nk_console* nk_console_theme(nk_console* parent, const char* label, const struct tinted_scheme* const* schemes, int count, int* selected);
/**
 * Add a combobox that applies the chosen Tinted8 scheme to the context's style, like nk_console_theme().
 *
 * @see nk_console_theme()
 */
NK_API nk_console* nk_console_theme_tinted8(nk_console* parent, const char* label, const struct tinted8_scheme* const* schemes, int count, int* selected);
#ifdef NK_CONSOLE_TINTED
/** Internal: apply the theme widget's chosen scheme. */
NK_API void nk_console_theme_changed(nk_console* theme, void* user_data);
/** Internal: apply the Tinted8 theme widget's chosen scheme. */
NK_API void nk_console_theme_tinted8_changed(nk_console* theme, void* user_data);
#endif

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_THEME_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_THEME_IMPLEMENTATION_ONCE
#define NK_CONSOLE_THEME_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

#ifdef NK_CONSOLE_TINTED

/**
 * The index of the theme widget's chosen scheme, or -1 when none is chosen.
 *
 * The combobox shows the chosen option's label, so match it to find the scheme. The first child is Back.
 */
static int nk_console_theme_chosen(nk_console* theme) {
    for (size_t i = 1; i < cvector_size(theme->children); i++) {
        if (theme->children[i]->label == theme->label) {
            return (int)i - 1;
        }
    }
    return -1;
}

/**
 * Add the theme combobox, with an option named after each scheme, and apply the chosen scheme.
 */
static nk_console* nk_console_theme_add(nk_console* parent, const char* label, const void* schemes, int count, int* selected, const char* (*name)(const void* schemes, int index), nk_console_event changed) {
    // Creating the combobox without items resets the selection, so keep it to restore.
    int initial = selected != NULL ? *selected : 0;
    nk_console* theme = nk_console_combobox(parent, label, NULL, '|', selected);
    if (theme == NULL) {
        return NULL;
    }

    for (int i = 0; i < count; i++) {
        // The option labels point at the scheme names, which outlive the widget along with the schemes.
        const char* scheme_name = name(schemes, i);
        nk_console_button_onclick(theme, scheme_name != NULL ? scheme_name : NK_CONSOLE_THEME_DEFAULT_LABEL, &nk_console_combobox_button_click);
    }

    if (selected != NULL && count > 0) {
        *selected = initial < 0 ? 0 : (initial >= count ? count - 1 : initial);
        theme->label = theme->children[*selected + 1]->label;
        theme->label_length = theme->children[*selected + 1]->label_length;
    }

    nk_console_add_event_handler(theme, NK_CONSOLE_EVENT_CHANGED, changed, (void*)schemes, NULL);
    changed(theme, (void*)schemes);
    return theme;
}

NK_API void nk_console_theme_changed(nk_console* theme, void* user_data) {
    const tinted_scheme* const* schemes = (const tinted_scheme* const*)user_data;
    int chosen = nk_console_theme_chosen(theme);
    if (chosen < 0) {
        return;
    }
    if (schemes[chosen] == NULL) {
        nk_style_default(theme->ctx);
    }
    else {
        nuklear_tinted_set_scheme(theme->ctx, schemes[chosen]);
    }
}

NK_API void nk_console_theme_tinted8_changed(nk_console* theme, void* user_data) {
    const tinted8_scheme* const* schemes = (const tinted8_scheme* const*)user_data;
    int chosen = nk_console_theme_chosen(theme);
    if (chosen < 0) {
        return;
    }
    if (schemes[chosen] == NULL) {
        nk_style_default(theme->ctx);
    }
    else {
        nuklear_tinted_set_tinted8_scheme(theme->ctx, schemes[chosen]);
    }
}

static const char* nk_console_theme_name(const void* schemes, int index) {
    const tinted_scheme* scheme = ((const tinted_scheme* const*)schemes)[index];
    return scheme != NULL ? scheme->name : NULL;
}

static const char* nk_console_theme_tinted8_name(const void* schemes, int index) {
    const tinted8_scheme* scheme = ((const tinted8_scheme* const*)schemes)[index];
    return scheme != NULL ? scheme->name : NULL;
}

NK_API nk_console* nk_console_theme(nk_console* parent, const char* label, const struct tinted_scheme* const* schemes, int count, int* selected) {
    return nk_console_theme_add(parent, label, schemes, count, selected, &nk_console_theme_name, &nk_console_theme_changed);
}

NK_API nk_console* nk_console_theme_tinted8(nk_console* parent, const char* label, const struct tinted8_scheme* const* schemes, int count, int* selected) {
    return nk_console_theme_add(parent, label, schemes, count, selected, &nk_console_theme_tinted8_name, &nk_console_theme_tinted8_changed);
}

#else

NK_API nk_console* nk_console_theme(nk_console* parent, const char* label, const struct tinted_scheme* const* schemes, int count, int* selected) {
    NK_UNUSED(parent);
    NK_UNUSED(label);
    NK_UNUSED(schemes);
    NK_UNUSED(count);
    NK_UNUSED(selected);
    return NULL;
}

NK_API nk_console* nk_console_theme_tinted8(nk_console* parent, const char* label, const struct tinted8_scheme* const* schemes, int count, int* selected) {
    NK_UNUSED(parent);
    NK_UNUSED(label);
    NK_UNUSED(schemes);
    NK_UNUSED(count);
    NK_UNUSED(selected);
    return NULL;
}

#endif // NK_CONSOLE_TINTED

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_THEME_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
