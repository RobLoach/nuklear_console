// This test suite uses pntr_nuklear to render the Nuklear Context to an image.
// https://github.com/RobLoach/pntr_nuklear

#include <assert.h>
#include <stdio.h>

#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_IMPLEMENTATION
#include "pntr.h"

// Nuklear's text editing moves overlapping memory with NK_MEMCPY, which pntr_nuklear maps to memcpy.
#include <string.h>
#define NK_MEMCPY memmove

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define PNTR_NUKLEAR_IMPLEMENTATION
#define NK_BUTTON_TRIGGER_ON_RELEASE
#include "pntr_nuklear.h"

#ifndef NK_CONSOLE_NO_GAMEPAD
#define NK_GAMEPAD_NONE
#define NK_GAMEPAD_IMPLEMENTATION
#include "nuklear_gamepad.h"
#endif

// Including nuklear_tinted before nuklear_console enables its theme widgets.
#ifdef NK_CONSOLE_TEST_THEME
#define NK_TINTED_IMPLEMENTATION
#include "nuklear_tinted.h"
#define TINTED_IMPLEMENTATION
#include "base16-dracula.h"
#include "base16-catppuccin-latte.h"
#include "tinted8-nord.h"
#endif

#define NK_CONSOLE_IMPLEMENTATION
#include "nuklear_console.h"

#ifdef NK_CONSOLE_TINTED
static nk_bool test_color_is(struct nk_color color, tinted_color expected) {
    return color.r == expected.r && color.g == expected.g && color.b == expected.b;
}
#endif

static void test_event_counter(nk_console* widget, void* user_data) {
    (void)widget;
    if (user_data != NULL) {
        (*(int*)user_data)++;
    }
}

typedef struct test_post_render_once_data {
    nk_console* widget;
    int callback_count;
    int destructor_count;
} test_post_render_once_data;

static void test_post_render_once_callback(nk_console* widget, void* user_data) {
    test_post_render_once_data* data = (test_post_render_once_data*)user_data;
    assert(data != NULL);
    assert(widget == data->widget);
    data->callback_count++;
}

static void test_post_render_once_destructor(nk_console* widget, void* user_data) {
    test_post_render_once_data* data = (test_post_render_once_data*)user_data;
    assert(data != NULL);
    assert(widget == data->widget);
    data->destructor_count++;
}

static void test_free_self(nk_console* widget, void* user_data) {
    (void)user_data;
    nk_console_free(widget);
}

static void test_free_user_data(nk_console* widget, void* user_data) {
    (void)widget;
    nk_console_free((nk_console*)user_data);
}

static void test_free_container(nk_console* widget, void* user_data) {
    nk_console* container = (nk_console*)user_data;
    nk_console* shown = widget->parent->children[cvector_size(widget->parent->children) - 1];
    nk_console_free(container);
    assert(nk_console_get_widget_index(shown) == -1);
}

static void test_free_parent(nk_console* widget, void* user_data) {
    (void)user_data;
    nk_console_free(widget->parent);
}

static void test_free_self_then_parent(nk_console* widget, void* user_data) {
    (void)user_data;
    nk_console* parent = widget->parent;
    nk_console_free(widget);
    nk_console_free(parent);
}

static void test_free_children(nk_console* widget, void* user_data) {
    (void)user_data;
    nk_console_free_children(widget);
}

static void test_free_siblings_then_self(nk_console* widget, void* user_data) {
    nk_console_free_children((nk_console*)user_data);
    nk_console_free(widget);
}

static void test_free_top(nk_console* widget, void* user_data) {
    (void)user_data;
    nk_console_free(nk_console_get_top(widget));
}

static void test_combobox_update_on_change(nk_console* combobox, void* user_data) {
    (*(int*)user_data)++;
    nk_console_combobox_update(combobox, "Updated", "One;Two;Three;Four", ';', ((nk_console_combobox_data*)combobox->data)->selected);
}

static void test_rename_on_click(nk_console* widget, void* user_data) {
    (void)user_data;
    nk_console_set_label(widget, "Renamed", 0);
    nk_console_set_tooltip(widget, "Renamed tooltip");
}

/**
 * A context menu action that deletes the widget the menu was opened from.
 */
static void test_context_menu_delete(nk_console* action, void* user_data) {
    (void)user_data;
    nk_console* target = nk_console_context_menu_get_target(action);
    assert(target != NULL);
    nk_console_free(target);
}

/**
 * A context menu action that checks that the menu closed before the action was triggered.
 */
static void test_context_menu_closed(nk_console* action, void* user_data) {
    nk_console* target = nk_console_context_menu_get_target(action);
    assert(nk_console_active_parent(action) == target->parent);
    assert(target->parent->activeWidget == target);
    (*(int*)user_data)++;
}

/**
 * Rebuild the widget's context menu each time that it's asked for.
 */
static void test_context_menu_build(nk_console* widget, void* user_data) {
    nk_console* menu = nk_console_context_menu(widget);
    nk_console_free_children(menu);
    nk_console_button(menu, "Paste")->disabled = nk_true;
    nk_console_button(menu, "Delete");
    (*(int*)user_data)++;
}

static void test_context_menu_free_parent(nk_console* widget, void* user_data) {
    (void)user_data;
    nk_console_free(widget->parent);
}

static const char* list_view_get_label(struct nk_console* list_view, nk_uint index) {
    (void)list_view;
    static const char* items[] = {"Apple", "Banana", "Cherry", "Date", "Elderberry"};
    if (index < 5) {
        return items[index];
    }
    return NULL;
}

/**
 * End a frame without drawing it. Building the commands resets the popup state that only nk_build() clears,
 * so a stale tooltip from this window can't loop the next drawn frame's commands (#342).
 */
static void test_end_frame(struct nk_context* ctx) {
    nk__begin(ctx);
    nk_clear(ctx);
}

/**
 * Render one frame of the given console, typing the UTF-8 text and pressing the key.
 */
static void test_render_frame(nk_console* console, const char* text, enum nk_keys key) {
    struct nk_context* ctx = console->ctx;
    nk_input_begin(ctx);
    if (text != NULL) {
        int len = (int)strlen(text);
        int i = 0;
        while (i < len) {
            nk_rune unicode = 0;
            int glyph_len = nk_utf_decode(text + i, &unicode, len - i);
            assert(glyph_len > 0);
            nk_input_unicode(ctx, unicode);
            i += glyph_len;
        }
    }
    if (key != NK_KEY_NONE) {
        nk_input_key(ctx, key, nk_true);
    }
    nk_input_end(ctx);
    nk_console_render_window(console, "masked_test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
    test_end_frame(ctx);

    // Release the key so the next frame doesn't see it pressed.
    if (key != NK_KEY_NONE) {
        nk_input_begin(ctx);
        nk_input_key(ctx, key, nk_false);
        nk_input_end(ctx);
    }
}

/**
 * Event handler that adds enough siblings to the widget to reallocate its parent's children.
 */
static void test_event_add_siblings(nk_console* widget, void* user_data) {
    NK_UNUSED(user_data);
    for (int i = 0; i < 32; i++) {
        nk_console_label(widget->parent, "Added");
    }
}

/**
 * Render one frame of the given console with the key tapped, optionally while holding shift.
 */
static void test_tap_key(nk_console* console, enum nk_keys key, nk_bool shift) {
    struct nk_context* ctx = console->ctx;
    nk_input_begin(ctx);
    nk_input_key(ctx, NK_KEY_SHIFT, shift);
    nk_input_key(ctx, key, nk_true);
    nk_input_key(ctx, key, nk_false);
    nk_input_end(ctx);
    nk_console_render_window(console, "tap_test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
    test_end_frame(ctx);
    nk_input_begin(ctx);
    nk_input_key(ctx, NK_KEY_SHIFT, nk_false);
    nk_input_end(ctx);
}

/**
 * Render one frame of the given console in the same window as test_tap_key(), with the mouse at the given position.
 *
 * @param button -1 to only move the mouse, otherwise whether the left mouse button is down.
 *
 * @return The window's content region.
 */
static struct nk_rect test_mouse_frame_at(nk_console* console, float x, float y, int button) {
    struct nk_context* ctx = console->ctx;
    nk_input_begin(ctx);
    nk_input_motion(ctx, (int)x, (int)y);
    if (button >= 0) {
        nk_input_button(ctx, NK_BUTTON_LEFT, (int)x, (int)y, button ? nk_true : nk_false);
    }
    nk_input_end(ctx);
    nk_console_render_window(console, "tap_test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
    struct nk_rect clip = nk_window_find(ctx, "tap_test")->layout->clip;
    test_end_frame(ctx);
    return clip;
}

/**
 * Render one frame of the console with Ctrl+Tab tapped, optionally while holding shift.
 */
static void test_tap_ctrl_tab(nk_console* console, nk_bool shift) {
    struct nk_context* ctx = console->ctx;
    nk_input_begin(ctx);
    nk_input_key(ctx, NK_KEY_CTRL, nk_true);
    nk_input_end(ctx);
    test_tap_key(console, NK_KEY_TAB, shift);
    nk_input_begin(ctx);
    nk_input_key(ctx, NK_KEY_CTRL, nk_false);
    nk_input_end(ctx);
}

/**
 * Render one frame of the console with the left mouse button at the given position.
 */
static void test_mouse_frame(nk_console* console, int x, int y, nk_bool down) {
    struct nk_context* ctx = console->ctx;
    nk_input_begin(ctx);
    nk_input_motion(ctx, x, y);
    nk_input_button(ctx, NK_BUTTON_LEFT, x, y, down);
    nk_input_end(ctx);
    nk_console_render_window(console, "tap_test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
    test_end_frame(ctx);
}

static void test_click(nk_console* console, int x, int y) {
    test_mouse_frame(console, x, y, nk_false);
    test_mouse_frame(console, x, y, nk_true);
    test_mouse_frame(console, x, y, nk_false);
}

/**
 * Render one frame of the console with a right-click at the given position, without moving the mouse beforehand.
 */
static void test_right_click(nk_console* console, int x, int y) {
    struct nk_context* ctx = console->ctx;
    nk_input_begin(ctx);
    nk_input_button(ctx, NK_BUTTON_RIGHT, x, y, nk_true);
    nk_input_button(ctx, NK_BUTTON_RIGHT, x, y, nk_false);
    nk_input_end(ctx);
    nk_console_render_window(console, "tap_test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
    test_end_frame(ctx);
}

static void test_window_close(nk_console* button, void* user_data) {
    (void)user_data;
    nk_console_window_close(button);
}

/**
 * Open a window with two buttons, the first of which counts its clicks.
 */
static void test_window_open(nk_console* button, void* user_data) {
    nk_console* window = nk_console_window(button, "Popup", nk_rect(50, 300, 200, 200), NK_WINDOW_TITLE | NK_WINDOW_CLOSABLE);
    nk_console_button_onclick_handler(window, "Count", &test_event_counter, user_data, NULL);
    nk_console_button_onclick(window, "Close", &test_window_close);
}

int main() {
    // nk_console_file_normalize_path()
    {
        char path[256];

        // "." segments are removed.
        snprintf(path, sizeof(path), "./a");
        nk_console_file_normalize_path(path, sizeof(path));
        assert(strcmp(path, "a") == 0);

        // ".." collapses the preceding segment.
        snprintf(path, sizeof(path), "a/b/../c");
        nk_console_file_normalize_path(path, sizeof(path));
        assert(strcmp(path, "a/c") == 0);

        // Leading ".." in a relative path is preserved.
        snprintf(path, sizeof(path), "../a");
        nk_console_file_normalize_path(path, sizeof(path));
        assert(strcmp(path, "../a") == 0);

        // Multiple ".." that cancel normal segments.
        snprintf(path, sizeof(path), "a/b/../../c");
        nk_console_file_normalize_path(path, sizeof(path));
        assert(strcmp(path, "c") == 0);

        // Consecutive separators are collapsed.
        snprintf(path, sizeof(path), "a//b");
        nk_console_file_normalize_path(path, sizeof(path));
        assert(strcmp(path, "a/b") == 0);

        // Backslash treated as separator.
        snprintf(path, sizeof(path), "a\\b\\..\\c");
        nk_console_file_normalize_path(path, sizeof(path));
        assert(strcmp(path, "a/c") == 0);

        // Mixed separators are normalized to forward slash.
        snprintf(path, sizeof(path), "a\\b/c\\d");
        nk_console_file_normalize_path(path, sizeof(path));
        assert(strcmp(path, "a/b/c/d") == 0);
    }

    // Load Nuklear
    pntr_font* font = pntr_load_font_default();
    assert(font != NULL);
    struct nk_context* ctx = pntr_load_nuklear(font);
    assert(ctx != NULL);

    // nk_console_init()
    struct nk_console* console = nk_console_init(ctx);
    assert(console != NULL);

    // Gamepad
    #ifndef NK_CONSOLE_NO_GAMEPAD
    struct nk_gamepads gamepads;
    assert(nk_gamepad_init(&gamepads, ctx, NULL) == nk_true);
    nk_console_set_gamepads(console, &gamepads);
    #endif

    // nk_console_label()
    {
        nk_console* label = nk_console_label(console, "Simple label.");
        assert(label != NULL);
    }

    // nk_console_button()
    {
        nk_console* button = nk_console_button(console, "Button");
        assert(button != NULL);

        // nk_image_id() must set has_image so the render path draws it.
        nk_console_button_set_image(button, nk_image_id(1));
        nk_console_button_data* btn_data = (nk_console_button_data*)button->data;
        assert(btn_data->has_image == nk_true);
        struct nk_image btn_img = nk_console_button_get_image(button);
        assert(btn_img.handle.id == 1);
        // Reset so the render pass doesn't try to draw an invalid texture.
        btn_data->has_image = nk_false;
    }

    // nk_console_checkbox()
    {
        static nk_bool checkbox_value = nk_true;
        nk_console* checkbox = nk_console_checkbox(console, "Checkbox", &checkbox_value);
        assert(checkbox != NULL);
    }

    // nk_console_spacing()
    {
        nk_console_label(console, "Spacing:");
        nk_console* spacing = nk_console_spacing(console, 3);
        assert(spacing != NULL);
    }

    // nk_console_progress()
    {
        static nk_size process_value = 20;
        nk_console* progress = nk_console_progress(console, "Progress Bar", &process_value, 100);
        assert(progress != NULL);
    }

    // nk_console_input_gamepad()
    {
        static int gamepad_number = 0;
        static enum nk_gamepad_button gamepad_button = NK_GAMEPAD_BUTTON_LB;
        nk_console* input = nk_console_input_gamepad(console, "Input Button", -1, &gamepad_number, &gamepad_button);
        assert(input != NULL);
        assert(nk_console_input_is_gamepad(input) == nk_true);
        assert(nk_console_input_is_key(input) == nk_false);
        assert(nk_console_input_is_mouse(input) == nk_false);

        // A keyboard key (typed character or special key) is stored in an
        // nk_rune as an NK_CONSOLE_KEY_* value.
        static nk_rune out_key = NK_CONSOLE_KEY_ENTER;
        nk_console* input_key = nk_console_input_key(console, "Key Input", &out_key);
        assert(input_key != NULL);
        assert(nk_console_input_is_key(input_key) == nk_true);

        // A mouse button binding.
        static enum nk_buttons out_mouse = NK_BUTTON_LEFT;
        nk_console* input_mouse = nk_console_input_mouse(console, "Mouse Input", &out_mouse);
        assert(input_mouse != NULL);
        assert(nk_console_input_is_mouse(input_mouse) == nk_true);

        // Value getters return the captured value of the active source, and the
        // sentinel for sources that aren't active on that widget.
        assert(nk_console_input_get_gamepad(input) == NK_GAMEPAD_BUTTON_LB);
        assert(nk_console_input_get_key(input_key) == NK_CONSOLE_KEY_ENTER);
        assert(nk_console_input_get_mouse(input_mouse) == NK_BUTTON_LEFT);
        assert(nk_console_input_get_key(input) == NK_CONSOLE_KEY_NONE);
        assert(nk_console_input_get_gamepad(input_key) == NK_GAMEPAD_BUTTON_INVALID);
        assert(nk_console_input_get_mouse(input_key) == NK_CONSOLE_MOUSE_BUTTON_NONE);

        // Resolvers: special keys and typed characters share one NK_CONSOLE_KEY_*
        // space. Control keys map to ASCII; printable chars to their codepoint.
        assert(nk_console_input_rune_from_keys(NK_KEY_ENTER) == NK_CONSOLE_KEY_ENTER);
        assert(nk_console_input_rune_from_keys(NK_KEY_TAB) == NK_CONSOLE_KEY_TAB);
        assert(nk_console_input_rune_from_keys(NK_KEY_UP) == NK_CONSOLE_KEY_UP);
        assert(nk_console_input_rune_from_keys(NK_KEY_NONE) == NK_CONSOLE_KEY_NONE);

        // Port back to enum nk_keys; printable characters have no equivalent.
        assert(nk_console_input_rune_to_keys(NK_CONSOLE_KEY_ENTER) == NK_KEY_ENTER);
        assert(nk_console_input_rune_to_keys(NK_CONSOLE_KEY_UP) == NK_KEY_UP);
        assert(nk_console_input_rune_to_keys(NK_CONSOLE_KEY_DELETE) == NK_KEY_DEL);
        assert(nk_console_input_rune_to_keys((nk_rune)'A') == NK_KEY_NONE);

        // Names cover special keys, control keys, and printable codepoints
        // (incl. ',' == 44, which collided under the old nk_rune scheme).
        assert(strcmp(nk_console_input_key_name(NK_CONSOLE_KEY_ENTER), "Enter") == 0);
        assert(strcmp(nk_console_input_key_name(NK_CONSOLE_KEY_NONE), "<None>") == 0);
        assert(strcmp(nk_console_input_key_name(NK_CONSOLE_KEY_UP), "Up") == 0);
        assert(strcmp(nk_console_input_key_name((nk_rune)'A'), "A") == 0);
        assert(strcmp(nk_console_input_key_name((nk_rune)' '), "Space") == 0);
        assert(strcmp(nk_console_input_key_name((nk_rune)','), ",") == 0);

        // Defaults: getters return initial values before any set.
        assert(nk_console_input_get_gamepad_default(input) == NK_GAMEPAD_BUTTON_INVALID);
        assert(nk_console_input_get_key_default(input_key) == NK_CONSOLE_KEY_NONE);
        assert(nk_console_input_get_mouse_default(input_mouse) == NK_CONSOLE_MOUSE_BUTTON_NONE);

        // Defaults: round-trip set then get.
        nk_console_input_set_gamepad_default(input, NK_GAMEPAD_BUTTON_A);
        assert(nk_console_input_get_gamepad_default(input) == NK_GAMEPAD_BUTTON_A);

        nk_console_input_set_key_default(input_key, NK_CONSOLE_KEY_ENTER);
        assert(nk_console_input_get_key_default(input_key) == NK_CONSOLE_KEY_ENTER);

        nk_console_input_set_mouse_default(input_mouse, NK_BUTTON_RIGHT);
        assert(nk_console_input_get_mouse_default(input_mouse) == NK_BUTTON_RIGHT);
    }

    // nk_console_input() combinations
    {
        // Before any capture, is_*() reflects which pointers are configured.
        // (Statics so the stored pointers stay valid when the console renders.)
        static int combo_gp_number = 0;
        static enum nk_gamepad_button combo_gp_button = NK_GAMEPAD_BUTTON_A;
        static nk_rune combo_key = NK_CONSOLE_KEY_ENTER;
        static enum nk_buttons combo_mouse = NK_BUTTON_LEFT;
        nk_console* combo = nk_console_input(console, "Combination", -1, &combo_gp_number, &combo_gp_button, &combo_key, &combo_mouse);
        assert(nk_console_input_is_gamepad(combo) == nk_true);
        assert(nk_console_input_is_key(combo) == nk_true);
        assert(nk_console_input_is_mouse(combo) == nk_true);

        // Gamepad-or-key: both pointers configured, both return true before capture.
        static int gpkey_number = 0;
        static enum nk_gamepad_button gpkey_button = NK_GAMEPAD_BUTTON_A;
        static nk_rune gpkey_key = NK_CONSOLE_KEY_ENTER;
        nk_console* gpkey = nk_console_input(console, "Gamepad or Key", -1, &gpkey_number, &gpkey_button, &gpkey_key, NULL);
        assert(nk_console_input_is_key(gpkey) == nk_true);
        assert(nk_console_input_is_gamepad(gpkey) == nk_true);
        assert(nk_console_input_is_mouse(gpkey) == nk_false);
    }

    // nk_console_combobox()
    {
        static int value_combobox = 3;
        nk_console* combobox = nk_console_combobox(console, "ComboBox", "Fists;Chainsaw;Pistol;Shotgun;Chaingun", ';', &value_combobox);
        assert(combobox != NULL);
    }

    // nk_console_combobox() with NULL items must not crash
    {
        static int value_null_combobox = 5;
        nk_console* combobox_null = nk_console_combobox(console, "NullComboBox", NULL, '|', &value_null_combobox);
        assert(combobox_null != NULL);
        assert(value_null_combobox == 0);
        // Only the back button should be a child (no item children).
        assert(cvector_size(combobox_null->children) == 1);
    }

    // nk_console_property_int/float()
    {
        static int property_int_test = 10;
        static float property_float_test = 0.5f;
        nk_console* property_int = nk_console_property_int(console, "Property Int", 10, &property_int_test, 30, 1, 1);
        nk_console* property_float = nk_console_property_float(console, "Property Float", 0.0f, &property_float_test, 2.0f, 0.1f, 1);
        assert(property_int != NULL);
        assert(property_float != NULL);
    }

    // nk_console_slider_float/int()
    {
        static float slider_float_test = 1.0f;
        static int slider_int_test = 15;
        nk_console* slider_float = nk_console_slider_float(console, "Slider Float", 0.0f, &slider_float_test, 2.0f, 0.1f);
        nk_console* slider_int = nk_console_slider_int(console, "Slider Int", 0, &slider_int_test, 20, 1);
        assert(slider_float != NULL);
        assert(slider_int != NULL);
    }

    // nk_console_textedit()
    {
        static const int textedit_buffer_size = 256;
        static char textedit_buffer[256] = "brianwatling";
        nk_console* textedit = nk_console_textedit(console, "Textedit", textedit_buffer, textedit_buffer_size);
        assert(textedit != NULL);

        // The on-screen keyboard defaults to QWERTY, unless NK_CONSOLE_TEXTEDIT_KEYBOARD_ALPHABETICAL is defined.
        const nk_console_textedit_key** layout = nk_console_textedit_layout_ascii;
#ifdef NK_CONSOLE_TEXTEDIT_KEYBOARD_ALPHABETICAL
        assert(strcmp(layout[1][0].normal, "a") == 0);
        assert(strcmp(layout[1][0].shifted, "A") == 0);
#else
        assert(strcmp(layout[1][0].normal, "q") == 0);
        assert(strcmp(layout[1][0].shifted, "Q") == 0);
#endif

        // Every row, and the layout itself, is NULL-terminated like the keyboard build loop expects.
        int layout_rows = 0;
        while (layout[layout_rows] != NULL) {
            int layout_keys = 0;
            while (layout[layout_rows][layout_keys].normal != NULL) {
                layout_keys++;
            }
            assert(layout_keys > 0);
            layout_rows++;
        }
        assert(layout_rows == 4);
    }

    // nk_console_color()
    {
        static struct nk_colorf color_value = {0.31f, 1.0f, 0.48f, 1.0f};
        nk_console* color = nk_console_color(console, "Color", &color_value, NK_RGBA);
        assert(color != NULL);
    }

    // nk_console_file()
    {
        static const int file_path_buffer_size = 256;
        static char file_path_buffer[256] = "";
        nk_console* file = nk_console_file(console, "File", file_path_buffer, file_path_buffer_size);
        assert(file != NULL);

        // Backing out of the file browser keeps the widget's extension filter (regression for the
        // filter being freed along with the browser's entries).
        nk_console_file_set_filter(file, ".txt;.png");
        nk_console_trigger_event(file, NK_CONSOLE_EVENT_BACK);
        nk_console_render_window(console, "file_back_test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
        assert(nk_console_file_get_filter(file) != NULL);
        assert(strcmp(nk_console_file_get_filter(file), ".txt;.png") == 0);

        // The new filter can be part of the current one.
        nk_console_file_set_filter(file, nk_console_file_get_filter(file) + 5);
        assert(strcmp(nk_console_file_get_filter(file), ".png") == 0);
        nk_console_file_set_filter(file, "");
        assert(nk_console_file_get_filter(file) == NULL);
    }

    // nk_console_file() with paths longer than NK_CONSOLE_FILE_PATH_MAX
    {
        nk_console_top_data* top_data = (nk_console_top_data*)(nk_console_get_top(console)->data);
        cvector_clear(top_data->messages);

        // Opening the browser with an over-long selected file falls back to "." with an error message.
        static char long_file_path[NK_CONSOLE_FILE_PATH_MAX * 2 + 16];
        memset(long_file_path, 'a', sizeof(long_file_path) - 1);
        long_file_path[NK_CONSOLE_FILE_PATH_MAX + 4] = '/';
        long_file_path[sizeof(long_file_path) - 1] = '\0';
        nk_console* file = nk_console_file(console, "Long File", long_file_path, (int)sizeof(long_file_path));
        nk_console_trigger_event(file, NK_CONSOLE_EVENT_CLICKED);
        nk_console_file_data* file_data = (nk_console_file_data*)file->data;
        assert(strcmp(file_data->directory, ".") == 0);
        assert(cvector_size(top_data->messages) == 1);
        assert(strcmp(top_data->messages[0].text, "Error: File path is too long.") == 0);
        nk_console_trigger_event(file, NK_CONSOLE_EVENT_BACK);
        nk_console_render_window(console, "file_long_path_test_1", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
        cvector_clear(top_data->messages);

        // Navigating to ".." from a directory at the length limit shows an error rather than aborting.
        static char long_dir[NK_CONSOLE_FILE_PATH_MAX - 1];
        memset(long_dir, 'b', sizeof(long_dir) - 1);
        long_dir[sizeof(long_dir) - 1] = '\0';
        nk_console_file_set_directory(file, long_dir);
        nk_console_trigger_event(file, NK_CONSOLE_EVENT_CLICKED);
        nk_console_render_window(console, "file_long_path_test_2", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
        assert(cvector_size(file->children) > 2);
        nk_console_trigger_event(file->children[2], NK_CONSOLE_EVENT_CLICKED); // ".."
        assert(strcmp(file_data->directory, long_dir) == 0);
        assert(cvector_size(top_data->messages) > 0);
        assert(strcmp(top_data->messages[cvector_size(top_data->messages) - 1].text, "Error: File path is too long.") == 0);
        nk_console_trigger_event(file, NK_CONSOLE_EVENT_BACK);
        nk_console_render_window(console, "file_long_path_test_3", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
        cvector_clear(top_data->messages);
    }

    // nk_console_dir()
    {
        static const int dir_buffer_size = 256;
        static char dir_buffer[256] = "";
        nk_console* dir = nk_console_dir(console, "Directory", dir_buffer, dir_buffer_size);
        assert(dir != NULL);

        // Verify that setting a path with "." segments is normalized correctly.
        snprintf(dir_buffer, (size_t)dir_buffer_size, "resources/./subdir");
        nk_console_file_normalize_path(dir_buffer, dir_buffer_size);
        assert(strcmp(dir_buffer, "resources/subdir") == 0);

        // Verify that ".." collapses the preceding segment (regression for #188).
        snprintf(dir_buffer, (size_t)dir_buffer_size, "resources/subdir/../other");
        nk_console_file_normalize_path(dir_buffer, dir_buffer_size);
        assert(strcmp(dir_buffer, "resources/other") == 0);
    }

    // nk_console_dir_action()
    {
        static const int dir_action_buffer_size = 256;
        static char dir_action_buffer[256] = "";
        nk_console* dir_action = nk_console_dir_action(console, "Select Directory", dir_action_buffer, dir_action_buffer_size);
        assert(dir_action != NULL);
    }

    // Navigation, with Events
    if (nk_begin(ctx, "nav_test", nk_rect(0, 0, 300, 600), 0)) {
        nk_console* nav = nk_console_init(ctx);
        assert(nav != NULL);

        // Build tree
        nk_console* submenu = nk_console_button(nav, "Submenu");
        nk_console* leaf_a = nk_console_button(submenu, "Leaf A");
        nk_console* leaf_b = nk_console_button(submenu, "Leaf B");
        assert(submenu != NULL);
        assert(leaf_a != NULL);
        assert(leaf_b != NULL);

        // nk_console_find_by_path()
        assert(nk_console_find_by_path(nav, "Submenu") == submenu);
        assert(nk_console_find_by_path(nav, "Submenu/Leaf A") == leaf_a);
        assert(nk_console_find_by_path(nav, "Submenu/Leaf B") == leaf_b);
        assert(nk_console_find_by_path(nav, "Missing") == NULL);

        // Active parent starts at root
        assert(nk_console_active_parent(nav) == nav);

        // Navigate into submenu: target has children → active parent = submenu
        assert(nk_console_navigate_to_path(nav, "Submenu") == nk_true);
        assert(nk_console_active_parent(nav) == submenu);

        // Navigate to leaf: no children → active parent = submenu, active widget = leaf_a
        assert(nk_console_navigate_to_path(nav, "Submenu/Leaf A") == nk_true);
        assert(nk_console_active_parent(nav) == submenu);
        assert(nk_console_get_active_widget(leaf_a) == leaf_a);

        // FOCUS / BLUR fire when the active widget changes
        int focus_a = 0, blur_a = 0, focus_b = 0;
        nk_console_add_event_handler(leaf_a, NK_CONSOLE_EVENT_FOCUS, test_event_counter, &focus_a, NULL);
        nk_console_add_event_handler(leaf_a, NK_CONSOLE_EVENT_BLUR,  test_event_counter, &blur_a,  NULL);
        nk_console_add_event_handler(leaf_b, NK_CONSOLE_EVENT_FOCUS, test_event_counter, &focus_b, NULL);

        nk_console_set_active_widget(leaf_b);
        assert(blur_a  == 1);
        assert(focus_b == 1);
        assert(nk_console_get_active_widget(leaf_b) == leaf_b);

        nk_console_set_active_widget(leaf_a);
        assert(focus_a == 1);
        assert(nk_console_get_active_widget(leaf_a) == leaf_a);

        // BACK event fires on the leaving parent when navigating back
        int back_count = 0;
        nk_console_add_event_handler(submenu, NK_CONSOLE_EVENT_BACK, test_event_counter, &back_count, NULL);

        nk_console_button_back(leaf_a, NULL);
        assert(back_count == 1);
        assert(nk_console_active_parent(nav) == nav);

        // Navigate back from a widget inside a row skips the row and goes to
        // the row's parent, preventing a crash (#227).
        {
            nk_console* menu = nk_console_button(nav, "Menu");
            nk_console* row = nk_console_row_begin(menu);
            nk_console* btn_in_row = nk_console_button(row, "Row Button");
            nk_console_row_end(row);
            assert(btn_in_row->parent == row);
            assert(row->type == NK_CONSOLE_ROW);

            // Navigate into menu so it becomes the active parent.
            nk_console_set_active_parent(menu);
            assert(nk_console_active_parent(nav) == menu);

            // Simulate navigating back when the active widget is inside a row.
            // nk_console_navigate_back(btn_in_row->parent) == navigate_back(row).
            // The row should be skipped; active parent should become nav (row->parent->parent).
            nk_console_navigate_back(row);
            assert(nk_console_active_parent(nav) == nav);
        }

        // Navigate back from a button *inside* a row that has its own children:
        // opening the button then pressing Back must land on the row's parent
        // page (not the row itself, which can't be an active parent) (#227).
        {
            nk_console* page = nk_console_button(nav, "Row Page");
            nk_console* row = nk_console_row_begin(page);
            nk_console* tools = nk_console_button(row, "Tools");
            nk_console_button(tools, "Hammer"); // gives tools children, making it a sub-page
            nk_console_row_end(row);
            assert(tools->parent == row);

            // Open the tools sub-page.
            nk_console_set_active_parent(tools);
            assert(nk_console_active_parent(nav) == tools);

            // Press Back from inside tools: navigate_back(back_button->parent) == navigate_back(tools).
            nk_console_navigate_back(tools);

            // The row is skipped: the active parent is the row's parent page, and
            // focus lands on the row (so its active child stays highlighted).
            assert(nk_console_active_parent(nav) == page);
            assert(nk_console_get_active_widget(row) == row);
        }

        nk_console_free(nav);
    }
    nk_end(ctx);

    // Navigation outside a frame: nk_console_set_active_parent() skips the
    // window-scroll reset when no window is current, so navigating between
    // frames doesn't assert inside nk_window_set_scroll().
    {
        nk_console* nav = nk_console_init(ctx);
        assert(nav != NULL);
        nk_console* submenu = nk_console_button(nav, "Submenu");
        nk_console* leaf = nk_console_button(submenu, "Leaf");
        assert(leaf != NULL);

        assert(nk_console_navigate_to_path(nav, "Submenu") == nk_true);
        assert(nk_console_active_parent(nav) == submenu);
        assert(nk_console_navigate_to_path(nav, "Submenu/Leaf") == nk_true);
        assert(nk_console_get_active_widget(leaf) == leaf);

        nk_console_free(nav);
    }

    // nk_console_get_focused(): the focused widget across the console, looking into rows and tabs.
    {
        assert(nk_console_get_focused(NULL) == NULL);

        nk_console* nav = nk_console_init(ctx);
        assert(nav != NULL);
        nk_console* button = nk_console_button(nav, "Button");
        nk_console* row = nk_console_row_begin(nav);
        nk_console* row_a = nk_console_button(row, "Row A");
        nk_console* row_b = nk_console_button(row, "Row B");
        nk_console_row_end(row);
        nk_console* tabs = nk_console_tabs(nav);
        nk_console* tab_a = nk_console_tab(tabs, "Tab A");
        nk_console* tab_b = nk_console_tab(tabs, "Tab B");
        nk_console* submenu = nk_console_button(nav, "Submenu");
        nk_console* leaf_a = nk_console_button(submenu, "Leaf A");
        nk_console* leaf_b = nk_console_button(submenu, "Leaf B");
        assert(row_a != NULL && tab_a != NULL && leaf_a != NULL);

        // Rendering a frame must not change what is focused, so check before and after one.
        #define TEST_FOCUSED(expected) do { \
            assert(nk_console_get_focused(nav) == (expected)); \
            test_render_frame(nav, NULL, NK_KEY_NONE); \
            assert(nk_console_get_focused(nav) == (expected)); \
        } while (0)

        // A plain button.
        nk_console_set_active_widget(button);
        TEST_FOCUSED(button);

        // A row gives its focused child, not the row.
        nk_console_set_active_widget(row);
        nk_console_set_active_widget(row_b);
        assert(nk_console_get_active_widget(nav) == row);
        TEST_FOCUSED(row_b);
        assert(nk_console_get_active_widget(nav) == row);
        assert(((nk_console_row_data*)row->data)->activeChild == 1);

        // Focusing a row child directly focuses its row too, and survives rendering.
        int focus_row_a = 0, blur_row_a = 0, focus_row_b = 0;
        nk_console_add_event_handler(row_a, NK_CONSOLE_EVENT_FOCUS, test_event_counter, &focus_row_a, NULL);
        nk_console_add_event_handler(row_a, NK_CONSOLE_EVENT_BLUR, test_event_counter, &blur_row_a, NULL);
        nk_console_add_event_handler(row_b, NK_CONSOLE_EVENT_FOCUS, test_event_counter, &focus_row_b, NULL);
        nk_console_set_active_widget(button);
        nk_console_set_active_widget(row_a);
        assert(nk_console_get_active_widget(nav) == row);
        assert(focus_row_a == 1);
        TEST_FOCUSED(row_a);
        nk_console_set_active_widget(row_a);
        assert(focus_row_a == 1);
        nk_console_set_active_widget(row_b);
        assert(blur_row_a == 1 && focus_row_b == 1);
        TEST_FOCUSED(row_b);

        // With the tab headers focused, the selected tab.
        nk_console_set_active_widget(tabs);
        nk_console_tabs_set_selected(tab_b);
        TEST_FOCUSED(tab_b);

        // Within a submenu, the submenu's focused widget.
        nk_console_set_active_parent(submenu);
        nk_console_set_active_widget(leaf_b);
        TEST_FOCUSED(leaf_b);

        // Any widget within the console gives the same result.
        assert(nk_console_get_focused(leaf_a) == leaf_b);
        assert(nk_console_get_focused(row_a) == leaf_b);
        assert(nk_console_get_focused(tab_a) == leaf_b);
        assert(nk_console_get_focused(button) == leaf_b);

        // With another window open, the focused window's focused widget.
        nk_console* window = nk_console_window(nav, "Window", nk_rect(0, 0, 100, 100), NK_WINDOW_TITLE);
        nk_console* window_button = nk_console_button(window, "Window Button");
        nk_console_set_active_widget(window_button);
        TEST_FOCUSED(window_button);
        nk_console_window_focus(nav);
        TEST_FOCUSED(leaf_b);
        #undef TEST_FOCUSED

        nk_console_free(nav);
    }

    // Scroll on parent switch (#265): switching to a parent with an active
    // widget queues it as the render loop's scroll target instead of resetting
    // the scroll to the top.
    {
        nk_console* nav = nk_console_init(ctx);
        assert(nav != NULL);
        nk_console* submenu = nk_console_button(nav, "Submenu");
        nk_console* leaf_a = nk_console_button(submenu, "Leaf A");
        nk_console* leaf_b = nk_console_button(submenu, "Leaf B");
        assert(leaf_a != NULL && leaf_b != NULL);
        nk_console_top_data* top_data = (nk_console_top_data*)nav->data;

        // Without an active widget, no scroll target is queued.
        nk_console_set_active_parent(submenu);
        assert(top_data->scroll_to_widget == NULL);

        // Navigating to a leaf queues the leaf itself, not the previously active widget.
        nk_console_set_active_widget(leaf_a);
        assert(nk_console_navigate_to_path(nav, "Submenu/Leaf B") == nk_true);
        assert(top_data->scroll_to_widget == leaf_b);

        // Re-entering a parent queues its remembered active widget.
        nk_console_set_active_parent(nav);
        top_data->scroll_to_widget = NULL;
        nk_console_set_active_parent(submenu);
        assert(top_data->scroll_to_widget == leaf_b);

        // Freeing the queued widget clears the scroll target rather than leaving it dangling.
        nk_console_set_active_widget(leaf_a);
        submenu->children[1] = NULL; // Detach leaf_b, like a listing rebuild would.
        nk_console_free(leaf_b);
        assert(top_data->scroll_to_widget == NULL);

        nk_console_free(nav);
    }

    // nk_console_free() on a child leaves no dangling pointers (#86).
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* submenu = nk_console_button(nav, "Submenu");
        nk_console* leaf_a = nk_console_button(submenu, "Leaf A");
        nk_console* leaf_b = nk_console_button(submenu, "Leaf B");
        nk_console* leaf_c = nk_console_button(submenu, "Leaf C");
        nk_console* other = nk_console_button(nav, "Other");
        nk_console_set_tooltip(leaf_b, "Tooltip");
        nk_console_top_data* top_data = (nk_console_top_data*)nav->data;

        // Freeing the active widget removes it and focuses the sibling that took its place.
        assert(nk_console_navigate_to_path(nav, "Submenu/Leaf B") == nk_true);
        top_data->tooltip_last = leaf_b->tooltip;
        nk_console_free(leaf_b);
        assert(cvector_size(submenu->children) == 2);
        assert(submenu->children[0] == leaf_a && submenu->children[1] == leaf_c);
        assert(submenu->activeWidget == leaf_c);
        assert(top_data->scroll_to_widget == NULL);
        assert(top_data->tooltip_last == NULL);

        // Freeing the last widget falls back to the previous sibling.
        nk_console_free(leaf_c);
        assert(submenu->activeWidget == leaf_a);

        // Render and navigate after freeing a child.
        nk_console_render_window(nav, "free_child_test_1", nk_rect(0, 0, 300, 400), NK_WINDOW_TITLE);
        nk_clear(ctx);
        nk_input_begin(ctx);
        nk_input_key(ctx, NK_KEY_DOWN, nk_true);
        nk_input_key(ctx, NK_KEY_DOWN, nk_false);
        nk_input_end(ctx);
        nk_console_render_window(nav, "free_child_test_1", nk_rect(0, 0, 300, 400), NK_WINDOW_TITLE);
        nk_clear(ctx);
        nk_input_begin(ctx);
        nk_input_end(ctx);
        assert(nk_console_active_parent(nav) == submenu);
        assert(submenu->activeWidget == leaf_a);

        // Freeing the active parent switches back to its parent.
        nk_console_set_active_widget(submenu);
        nk_console_free(submenu);
        assert(nk_console_active_parent(nav) == nav);
        assert(cvector_size(nav->children) == 1);
        assert(nav->activeWidget == other);
        nk_console_render_window(nav, "free_child_test_2", nk_rect(0, 0, 300, 400), NK_WINDOW_TITLE);
        nk_clear(ctx);
        nk_input_begin(ctx);
        nk_input_key(ctx, NK_KEY_UP, nk_true);
        nk_input_key(ctx, NK_KEY_UP, nk_false);
        nk_input_end(ctx);
        nk_console_render_window(nav, "free_child_test_2", nk_rect(0, 0, 300, 400), NK_WINDOW_TITLE);
        nk_clear(ctx);
        nk_input_begin(ctx);
        nk_input_end(ctx);
        assert(nav->activeWidget == other);

        // Freeing an ancestor of the active parent switches to the ancestor's parent.
        nk_console* outer = nk_console_button(nav, "Outer");
        nk_console* inner = nk_console_button(outer, "Inner");
        nk_console_button(inner, "Deep");
        assert(nk_console_navigate_to_path(nav, "Outer/Inner/Deep") == nk_true);
        assert(nk_console_active_parent(nav) == inner);
        nk_console_free(outer);
        assert(nk_console_active_parent(nav) == nav);
        assert(cvector_size(nav->children) == 1);
        nk_console_render_window(nav, "free_child_test_3", nk_rect(0, 0, 300, 400), NK_WINDOW_TITLE);
        nk_clear(ctx);

        // Freeing a widget within a row keeps the row's active child index in range.
        nk_console* row = nk_console_row_begin(nav);
        nk_console* row_a = nk_console_button(row, "A");
        nk_console* row_b = nk_console_button(row, "B");
        nk_console* row_c = nk_console_button(row, "C");
        nk_console_row_end(row);
        ((nk_console_row_data*)row->data)->activeChild = 2;
        nk_console_free(row_a);
        assert(((nk_console_row_data*)row->data)->activeChild == 1);
        assert(row->children[1] == row_c);
        (void)row_b;

        // Freeing a tree also frees and detaches the children it references.
        size_t before_tree = cvector_size(nav->children);
        nk_console* tree = nk_console_tree(nav, "Tree", nk_true);
        nk_console_label(tree, "Tree Child A");
        nk_console_label(tree, "Tree Child B");
        assert(cvector_size(nav->children) == before_tree + 3);
        nk_console_free(tree);
        assert(cvector_size(nav->children) == before_tree);
        nk_console_render_window(nav, "free_child_test_4", nk_rect(0, 0, 300, 400), NK_WINDOW_TITLE);
        nk_clear(ctx);

        nk_console_free(nav);
    }

    // nk_console_image()
    pntr_image* image_value = pntr_load_image("resources/image.png");
    assert(image_value != NULL);
    {
        nk_console* image = nk_console_image(console, pntr_image_nk(image_value));
        nk_console_set_height(image, image_value->height);
        assert(image != NULL);
    }

    // nk_console_show_message()
    {
        nk_console_show_message(console, "This is an info message");

        // Verify that messages longer than NK_CONSOLE_MESSAGE_MAX_LENGTH are truncated.
        char long_msg[NK_CONSOLE_MESSAGE_MAX_LENGTH + 46];
        memset(long_msg, 'A', NK_CONSOLE_MESSAGE_MAX_LENGTH + 45);
        long_msg[NK_CONSOLE_MESSAGE_MAX_LENGTH + 45] = '\0';
        nk_console_show_message(console, long_msg);
        nk_console_top_data* top_data = (nk_console_top_data*)(nk_console_get_top(console)->data);
        nk_console_message* last_msg = &top_data->messages[cvector_size(top_data->messages) - 1];
        assert(nk_strlen(last_msg->text) == NK_CONSOLE_MESSAGE_MAX_LENGTH);
    }

    // nk_console_message_slide_fraction() (#301)
    {
        nk_console_top_data* top_data = (nk_console_top_data*)(nk_console_get_top(console)->data);
        nk_console_message msg;
        memset(&msg, 0, sizeof(msg));

        // A non-animated message rests on screen at any duration.
        nk_bool saved_observed = top_data->message_time_observed;
        msg.animate = nk_false;
        msg.duration = NK_CONSOLE_MESSAGE_DURATION;
        assert(nk_console_message_slide_fraction(top_data, &msg) == 0.0f);
        msg.duration = 0.5f;
        assert(nk_console_message_slide_fraction(top_data, &msg) == 0.0f);

        // When animated, the fraction is a pure function of the duration, so a
        // zero-delta frame keeps the same offset instead of snapping to rest.
        msg.animate = nk_true;
        msg.duration = NK_CONSOLE_MESSAGE_DURATION;
        assert(nk_console_message_slide_fraction(top_data, &msg) == 1.0f);
        float mid_in = nk_console_message_slide_fraction(top_data, &msg);
        msg.duration = NK_CONSOLE_MESSAGE_DURATION - 0.5f;
        float half_in = nk_console_message_slide_fraction(top_data, &msg);
        assert(half_in > 0.0f && half_in < mid_in);
        msg.duration = NK_CONSOLE_MESSAGE_DURATION * 0.5f;
        assert(nk_console_message_slide_fraction(top_data, &msg) == 0.0f); // Resting.
        msg.duration = 0.5f;
        float half_out = nk_console_message_slide_fraction(top_data, &msg);
        assert(half_out > 0.0f && half_out < 1.0f);
        msg.duration = 0.0f;
        assert(nk_console_message_slide_fraction(top_data, &msg) == 1.0f);

        // Whether a message animates is decided when it is queued, so it can never
        // flip mid-flight and teleport from its resting spot to off screen (#301).
        top_data->message_time_observed = nk_false;
        nk_console_show_message(console, "Queued before any timing");
        assert(top_data->messages[cvector_size(top_data->messages) - 1].animate == nk_false);
        top_data->message_time_observed = nk_true;
        nk_console_show_message(console, "Queued once timing is available");
        assert(top_data->messages[cvector_size(top_data->messages) - 1].animate == nk_true);

        top_data->message_time_observed = saved_observed;
    }

    // nk_console_set_message_position() / nk_console_get_message_position()
    {
        assert(nk_console_get_message_position(console) == NK_CONSOLE_MESSAGE_POSITION_BOTTOM);
        nk_console_set_message_position(console, NK_CONSOLE_MESSAGE_POSITION_TOP);
        assert(nk_console_get_message_position(console) == NK_CONSOLE_MESSAGE_POSITION_TOP);
        nk_console_set_message_position(console, NK_CONSOLE_MESSAGE_POSITION_LEFT);
        assert(nk_console_get_message_position(console) == NK_CONSOLE_MESSAGE_POSITION_LEFT);
        nk_console_set_message_position(console, NK_CONSOLE_MESSAGE_POSITION_BOTTOM);
        assert(nk_console_get_message_position(console) == NK_CONSOLE_MESSAGE_POSITION_BOTTOM);
    }

    // nk_console_row()
    {
        nk_console* row = nk_console_row_begin(console);
        assert(row != NULL);
        nk_console_label(row, "Row Column 1")->alignment = NK_TEXT_CENTERED;
        nk_console_label(row, "Row Column 2")->alignment = NK_TEXT_CENTERED;
        nk_console_row_end(row);
    }

    // nk_console_selectable()
    {
        nk_console* widget = nk_console_label(console, "Selectable");
        widget->selectable = nk_false;
        widget->disabled = nk_false;
        assert(nk_console_selectable(widget) == nk_false);
        widget->selectable = nk_true;
        assert(nk_console_selectable(widget) == nk_true);
        widget->disabled = nk_true;
        assert(nk_console_selectable(widget) == nk_false);
        widget->selectable = nk_true;
        widget->disabled = nk_false;
        widget->visible = nk_true;
        assert(nk_console_selectable(widget) == nk_true);
        widget->visible = nk_false;
        assert(nk_console_selectable(widget) == nk_false);
    }

    // nk_console_knob_int/float()
    {
        static int knob_int_val = 5;
        nk_console* knob_int = nk_console_knob_int(console, "Knob Int", 0, &knob_int_val, 10, 1, 1.0f);
        assert(knob_int != NULL);
        static float knob_float_val = 0.5f;
        nk_console* knob_float = nk_console_knob_float(console, "Knob Float", 0.0f, &knob_float_val, 1.0f, 0.1f, 1.0f);
        assert(knob_float != NULL);
    }

    // NULL labels on progress, property, slider, knob and combobox widgets must render without crashing
    {
        nk_console* nolabels = nk_console_init(ctx);
        assert(nolabels != NULL);
        static nk_size progress_val = 10;
        static int int_val = 5;
        static float float_val = 0.5f;
        static int combobox_val = 0;
        nk_console* progress = nk_console_progress(nolabels, NULL, &progress_val, 100);
        assert(progress != NULL);
        nk_console_progress_update(progress, NULL, &progress_val, 50);
        assert(progress->label_length == 0);
        assert(progress->columns == 1);
        assert(nk_console_property_int(nolabels, NULL, 0, &int_val, 10, 1, 1) != NULL);
        assert(nk_console_property_float(nolabels, NULL, 0.0f, &float_val, 1.0f, 0.1f, 1) != NULL);
        assert(nk_console_slider_int(nolabels, NULL, 0, &int_val, 10, 1) != NULL);
        assert(nk_console_slider_float(nolabels, NULL, 0.0f, &float_val, 1.0f, 0.1f) != NULL);
        assert(nk_console_knob_int(nolabels, NULL, 0, &int_val, 10, 1, 1.0f) != NULL);
        assert(nk_console_knob_float(nolabels, NULL, 0.0f, &float_val, 1.0f, 0.1f, 1.0f) != NULL);
        assert(nk_console_combobox(nolabels, NULL, "A|B", '|', &combobox_val) != NULL);
        assert(nk_console_label(nolabels, NULL) != NULL);
        nk_console_render_window(nolabels, "nolabels", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
        nk_clear(ctx);
        nk_console_free(nolabels);
    }

    // nk_console_radio()
    {
        static int radio_selected = 1;
        nk_console* radio1 = nk_console_radio(console, "Option A", &radio_selected);
        nk_console* radio2 = nk_console_radio(console, "Option B", &radio_selected);
        nk_console* radio3 = nk_console_radio(console, "Option C", &radio_selected);
        assert(radio1 != NULL);
        assert(radio2 != NULL);
        assert(radio3 != NULL);

        // Disabled and invisible radios still hold their place in the group.
        radio2->disabled = nk_true;
        radio3->visible = nk_false;
        assert(nk_console_radio_index(radio1) == 0);
        assert(nk_console_radio_index(radio2) == 1);
        assert(nk_console_radio_index(radio3) == 2);
        assert(nk_console_radio_is_selected(radio2) == nk_true);
        radio_selected = 2;
        assert(nk_console_radio_is_selected(radio3) == nk_true);
        assert(nk_console_radio_is_selected(radio2) == nk_false);
        radio2->disabled = nk_false;
        radio3->visible = nk_true;
    }

    // nk_console_chart()
    {
        static const float chart_values[] = {0.1f, 0.5f, 0.3f, 0.8f, 0.2f, 0.9f};
        nk_console* chart = nk_console_chart(console, "Chart", NK_CHART_LINES, chart_values, 6, 0.0f, 1.0f);
        assert(chart != NULL);
        assert(chart->type == NK_CONSOLE_CHART);
        nk_console_chart_update(chart, chart_values, 6, 0.0f, 1.0f);
        nk_console* chart_col = nk_console_chart(console, NULL, NK_CHART_COLUMN, chart_values, 6, 0.0f, 1.0f);
        assert(chart_col != NULL);
        assert(chart->columns == 2);
        assert(chart_col->columns == 1);
        nk_console_chart_data* chart_data = (nk_console_chart_data*)chart->data;
        assert(chart_data->min_value == 0.0f && chart_data->max_value == 1.0f);
        nk_console_chart_update(chart, chart_values, 3, 0.0f, 100.0f);
        assert(chart_data->count == 3);
        assert(chart_data->max_value == 100.0f);

        // Taller chart
        nk_console_set_height(chart_col, 120);
        assert(nk_console_height(chart_col) == 120);
        assert(nk_console_layout_height(chart_col) == 120.0f);
    }

    // nk_console_rule_horizontal()
    {
        static struct nk_color rule_color = {200, 200, 200, 255};
        nk_console* rule = nk_console_rule_horizontal(console, rule_color, nk_false);
        assert(rule != NULL);
    }

    // nk_console_tree()
    {
        nk_console* tree = nk_console_tree(console, "Tree Node", nk_true);
        assert(tree != NULL);
        nk_console* tree_label = nk_console_label(tree, "Tree Child");
        assert(tree_label != NULL);
    }

    // nk_console_list_view()
    {
        nk_console* list_view = nk_console_list_view(console, "list_view", 3, 5, list_view_get_label);
        assert(list_view != NULL);
    }

    // nk_console_list_view_item_matches() - the search/filter predicate.
    {
        assert(nk_console_list_view_item_matches("Banana", "") == nk_true);       // empty filter matches everything
        assert(nk_console_list_view_item_matches("Banana", NULL) == nk_true);
        assert(nk_console_list_view_item_matches(NULL, "x") == nk_false);          // NULL label, non-empty filter
        assert(nk_console_list_view_item_matches("Banana", "ana") == nk_true);     // substring
        assert(nk_console_list_view_item_matches("Banana", "BANANA") == nk_true);  // case-insensitive
        assert(nk_console_list_view_item_matches("Banana", "nana") == nk_true);    // match at the end
        assert(nk_console_list_view_item_matches("Banana", "xyz") == nk_false);    // no match
        assert(nk_console_list_view_item_matches("item42", "42") == nk_true);      // digits compare verbatim
        assert(nk_console_list_view_item_matches("a[b", "{") == nk_false);         // ASCII fold only: '[' must not alias '{'
    }

    // nk_console_list_view_set_searchable() - inserts/removes the search field.
    {
        nk_console* lv = nk_console_list_view(console, "searchable_lv", 3, 5, list_view_get_label);
        assert(lv != NULL);
        nk_console_list_view_data* lv_data = (nk_console_list_view_data*)lv->data;

        int before = (int)cvector_size(console->children);
        nk_console_list_view_set_searchable(lv, nk_true);
        assert(lv_data->search != NULL);
        // The search field is inserted as a sibling, immediately before the list view.
        assert((int)cvector_size(console->children) == before + 1);
        assert(nk_console_get_widget_index(lv_data->search) == nk_console_get_widget_index(lv) - 1);

        // Enabling again must not add a second field.
        nk_console_list_view_set_searchable(lv, nk_true);
        assert((int)cvector_size(console->children) == before + 1);

        // Disabling removes the field and clears the filter.
        snprintf(lv_data->search_buffer, sizeof(lv_data->search_buffer), "abc");
        nk_console_list_view_set_searchable(lv, nk_false);
        assert(lv_data->search == NULL);
        assert(lv_data->search_buffer[0] == '\0');
        assert((int)cvector_size(console->children) == before);
    }

    // A key-driven frame before the screenshot must not hang the draw (#342).
    test_render_frame(console, NULL, NK_KEY_NONE);

    // nk_console_free() on a searchable list view also removes its search field.
    {
        int before = (int)cvector_size(console->children);
        nk_console* lv = nk_console_list_view(console, "free_searchable_lv", 3, 5, list_view_get_label);
        assert(lv != NULL);
        nk_console_list_view_set_searchable(lv, nk_true);
        assert((int)cvector_size(console->children) == before + 2);

        // Detach the list view from its parent and free it alone.
        int lv_idx = nk_console_get_widget_index(lv);
        assert(lv_idx >= 0);
        cvector_erase(console->children, (size_t)lv_idx);
        nk_console_free(lv);
        assert((int)cvector_size(console->children) == before);
        nk_console_render_window(console, "free_searchable_lv_test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
    }

    // nk_console_color() - RGB and RGBA modes
    struct nk_colorf rgb_color = {1.0f, 0.0f, 0.0f, 1.0f};
    struct nk_colorf rgba_color = {0.0f, 1.0f, 0.0f, 0.5f};
    nk_console* color_rgb = nk_console_color(console, "Color RGB", &rgb_color, NK_RGB);
    assert(color_rgb != NULL);
    nk_console* color_rgba = nk_console_color(console, "Color RGBA", &rgba_color, NK_RGBA);
    assert(color_rgba != NULL);

    // nk_console_set_style() / nk_console_get_style() / nk_console_layout_height()
    {
        // The fonts and styles are shared by pointer, so they must outlive the widgets.
        static struct nk_user_font big_font;
        static struct nk_user_font small_font;
        static struct nk_style big_style;
        static struct nk_style small_style;

        // By default, no style is set: the context's own style is used.
        nk_console* style_parent = nk_console_button(console, "Styles");
        nk_console* style_child = nk_console_label(style_parent, "Style Label");
        assert(style_parent->style == NULL);
        assert(nk_console_get_style(style_parent) == NULL);
        assert(nk_console_get_style(style_child) == NULL);

        // Build the styles from the live context style, changing only what they need.
        big_font = *ctx->style.font;
        big_font.height *= 2.0f;
        big_style = ctx->style;
        big_style.font = &big_font;
        big_style.text.color = nk_rgb(255, 0, 0);

        small_font = *ctx->style.font;
        small_font.height *= 0.5f;
        small_style = ctx->style;
        small_style.font = &small_font;

        // Setting a style makes it the widget's effective style.
        nk_console_set_style(style_parent, &big_style);
        assert(style_parent->style == &big_style);
        assert(nk_console_get_style(style_parent) == &big_style);

        // Children inherit the closest ancestor's style...
        assert(nk_console_get_style(style_child) == &big_style);

        // ...unless they set their own.
        nk_console_set_style(style_child, &small_style);
        assert(style_child->style == &small_style);
        assert(nk_console_get_style(style_child) == &small_style);

        // Clearing a style restores inheritance.
        nk_console_set_style(style_child, NULL);
        assert(style_child->style == NULL);
        assert(nk_console_get_style(style_child) == &big_style);

        // Styles are inherited by default.
        assert(style_parent->style_inherits == nk_true);
        assert(nk_console_get_style_inherits(style_parent) == nk_true);

        // Disabling inheritance keeps the style to the widget itself.
        nk_console_set_style_inherits(style_parent, nk_false);
        assert(nk_console_get_style_inherits(style_parent) == nk_false);
        assert(nk_console_get_style(style_parent) == &big_style);
        assert(nk_console_get_style(style_child) == NULL);

        // A child's own style still applies.
        nk_console_set_style(style_child, &small_style);
        assert(nk_console_get_style(style_child) == &small_style);
        nk_console_set_style(style_child, NULL);

        // Children fall back to a further ancestor's style.
        nk_console_set_style(style_parent->parent, &small_style);
        assert(nk_console_get_style(style_child) == &small_style);
        nk_console_set_style(style_parent->parent, NULL);

        // Re-enabling inheritance restores it.
        nk_console_set_style_inherits(style_parent, nk_true);
        assert(nk_console_get_style(style_child) == &big_style);

        // nk_console_layout_height(): an explicit height wins.
        nk_console_set_height(style_child, 100);
        assert(nk_console_layout_height(style_child) == 100.0f);

        // Otherwise the row height is derived from the effective style's font and paddings.
        nk_console_set_height(style_child, 0);
        float expected = big_font.height + big_style.text.padding.y * 2.0f + big_style.window.min_row_height_padding * 2.0f;
        assert(nk_console_layout_height(style_child) == expected);

        // With no style and no height, 0 defers to the window's minimum row height.
        nk_console_set_style(style_parent, NULL);
        assert(nk_console_layout_height(style_child) == 0.0f);

        // Rows render their children directly, so style a row child to exercise that path.
        {
            nk_console* style_row = nk_console_row_begin(console);
            assert(style_row != NULL);
            nk_console_set_style(nk_console_label(style_row, "Styled Row Column"), &small_style);
            nk_console_label(style_row, "Default Row Column");
            nk_console_row_end(style_row);
        }

        // Leave the style set so the render passes below exercise the style swap.
        nk_console_set_style(style_parent, &big_style);
    }

    // Create the screen buffer
    pntr_image* screen = pntr_new_image(300, 800);
    assert(screen != NULL);

    // nk_console_render_window()
    nk_console_render_window(console, "nuklear_console_test", nk_rect(0, 0, (float)screen->width, (float)screen->height), NK_WINDOW_TITLE);

    // Draw the nuklear context on the screen.
    pntr_draw_nuklear(screen, ctx);

    // nk_console_color() - mutate and re-render to verify no crash and color update
    rgb_color.r = 0.0f;
    rgb_color.g = 0.5f;
    rgb_color.b = 1.0f;
    rgba_color.r = 1.0f;
    rgba_color.g = 0.0f;
    rgba_color.b = 0.5f;
    rgba_color.a = 0.8f;
    nk_console_render_window(console, "nuklear_console_color_test", nk_rect(0, 0, (float)screen->width, (float)screen->height), NK_WINDOW_TITLE);
    pntr_draw_nuklear(screen, ctx);

    // Save the output test image.
    pntr_save_image(screen, "nuklear_console_test.png");

    // List view search/filter behavior, driven through a real render pass.
    {
        nk_console* lv = nk_console_list_view(console, "filter_lv", 3, 5, list_view_get_label);
        assert(lv != NULL);
        nk_console_list_view_data* lv_data = (nk_console_list_view_data*)lv->data;
        nk_console_list_view_set_searchable(lv, nk_true);

        // Filter down to a single match ("Banana"); selection snaps onto it even
        // though it started on a now-hidden item.
        snprintf(lv_data->search_buffer, sizeof(lv_data->search_buffer), "an");
        lv_data->selected = 0; // Apple, which does not match.
        nk_console_render_window(console, "filter_test_1", nk_rect(0, 0, (float)screen->width, (float)screen->height), NK_WINDOW_TITLE);
        assert(lv_data->selected == 1); // Banana
        assert(strcmp(nk_console_list_view_selected_label(lv), "Banana") == 0);

        // A filter that matches nothing leaves the selection untouched and reports NULL.
        snprintf(lv_data->search_buffer, sizeof(lv_data->search_buffer), "zzz");
        lv_data->selected = 2; // Cherry
        nk_console_render_window(console, "filter_test_2", nk_rect(0, 0, (float)screen->width, (float)screen->height), NK_WINDOW_TITLE);
        assert(lv_data->selected == 2); // unchanged
        assert(nk_console_list_view_selected_label(lv) == NULL);

        // Clearing the filter restores normal selection reporting.
        lv_data->search_buffer[0] = '\0';
        nk_console_render_window(console, "filter_test_3", nk_rect(0, 0, (float)screen->width, (float)screen->height), NK_WINDOW_TITLE);
        assert(strcmp(nk_console_list_view_selected_label(lv), "Cherry") == 0);
    }

    // Row navigation skips disabled and hidden children.
    {
        nk_console* nav = nk_console_init(ctx);
        assert(nav != NULL);
        #ifndef NK_CONSOLE_NO_GAMEPAD
        nk_console_set_gamepads(nav, &gamepads);
        #endif
        nk_console* row = nk_console_row_begin(nav);
        nk_console* first = nk_console_button(row, "First");
        nk_console* disabled = nk_console_button(row, "Disabled");
        nk_console* hidden = nk_console_button(row, "Hidden");
        nk_console* last = nk_console_button(row, "Last");
        nk_console_set_disabled(disabled, nk_true);
        hidden->visible = nk_false;
        nk_console_row_end(row);
        nk_console_row_data* row_data = (nk_console_row_data*)row->data;
        nk_console_set_active_widget(row);
        assert(row_data->activeChild == 0);

        // Pressing Right from the first child lands on the last, skipping the disabled and hidden ones.
        nk_input_begin(ctx);
        nk_input_key(ctx, NK_KEY_RIGHT, nk_true);
        nk_input_key(ctx, NK_KEY_RIGHT, nk_false);
        nk_input_end(ctx);
        nk_console_render_window(nav, "row_nav_right", nk_rect(0, 0, (float)screen->width, (float)screen->height), NK_WINDOW_TITLE);
        nk_clear(ctx);
        assert(row->children[row_data->activeChild] == last);

        // Pressing Left goes back to the first child.
        nk_input_begin(ctx);
        nk_input_key(ctx, NK_KEY_LEFT, nk_true);
        nk_input_key(ctx, NK_KEY_LEFT, nk_false);
        nk_input_end(ctx);
        nk_console_render_window(nav, "row_nav_left", nk_rect(0, 0, (float)screen->width, (float)screen->height), NK_WINDOW_TITLE);
        nk_clear(ctx);
        assert(row->children[row_data->activeChild] == first);

        // A row starting on a disabled child picks the nearest navigable one.
        nk_console* row2 = nk_console_row_begin(nav);
        nk_console_set_disabled(nk_console_button(row2, "Disabled"), nk_true);
        nk_console* enabled = nk_console_button(row2, "Enabled");
        nk_console_row_end(row2);
        assert(row2->children[((nk_console_row_data*)row2->data)->activeChild] == enabled);

        nk_input_begin(ctx);
        nk_input_end(ctx);
        nk_console_free(nav);
    }

    // Combobox clamps an out-of-range selected value written by the app after creation.
    {
        nk_console* nav = nk_console_init(ctx);
        assert(nav != NULL);
        #ifndef NK_CONSOLE_NO_GAMEPAD
        nk_console_set_gamepads(nav, &gamepads);
        #endif
        static int combo_selected = 0;
        nk_console* combo = nk_console_combobox(nav, "Combo", "A|B|C", '|', &combo_selected);
        nk_console_set_active_widget(combo);

        // Rendering with no input clamps to the last item and shows its label.
        combo_selected = 10;
        nk_input_begin(ctx);
        nk_input_end(ctx);
        nk_console_render_window(nav, "combo_range_render", nk_rect(0, 0, 300, 400), NK_WINDOW_TITLE);
        nk_clear(ctx);
        assert(combo_selected == 2);
        assert(combo->label_length == 1 && combo->label[0] == 'C');

        // Changing it to another item shows that item's label.
        combo_selected = 0;
        nk_input_begin(ctx);
        nk_input_end(ctx);
        nk_console_render_window(nav, "combo_range_change", nk_rect(0, 0, 300, 400), NK_WINDOW_TITLE);
        nk_clear(ctx);
        assert(combo->label_length == 1 && combo->label[0] == 'A');

        // Pressing Left from out of range moves to the item before the last.
        combo_selected = 10;
        nk_input_begin(ctx);
        nk_input_key(ctx, NK_KEY_LEFT, nk_true);
        nk_input_key(ctx, NK_KEY_LEFT, nk_false);
        nk_input_end(ctx);
        nk_console_render_window(nav, "combo_range_left", nk_rect(0, 0, 300, 400), NK_WINDOW_TITLE);
        nk_clear(ctx);
        assert(combo_selected == 1);
        assert(combo->label_length == 1 && combo->label[0] == 'B');

        // Pressing Right from out of range stays on the last item.
        combo_selected = 10;
        nk_input_begin(ctx);
        nk_input_key(ctx, NK_KEY_RIGHT, nk_true);
        nk_input_key(ctx, NK_KEY_RIGHT, nk_false);
        nk_input_end(ctx);
        nk_console_render_window(nav, "combo_range_right", nk_rect(0, 0, 300, 400), NK_WINDOW_TITLE);
        nk_clear(ctx);
        assert(combo_selected == 2);
        assert(combo->label_length == 1 && combo->label[0] == 'C');

        // Clicking the main button with a negative value focuses the first item.
        combo_selected = -5;
        nk_console_combobox_button_main_click(combo, NULL);
        assert(combo_selected == 0);
        assert(combo->activeWidget == combo->children[1]);

        nk_input_begin(ctx);
        nk_input_end(ctx);
        nk_console_free(nav);
    }

    // nk_console_marquee_slice()
    {
        const char* text = "Hello, Marquee!";
        int text_len = (int)strlen(text);
        float full_width = ctx->style.font->width(ctx->style.font->userdata, ctx->style.font->height, text, text_len);
        float speed = 60.0f;
        float pause = 1.5f;
        float scroll_x;
        float shift;
        char buf[256];

        // Text fits in available width: returned unchanged.
        scroll_x = 0.0f;
        const char* result = nk_console_marquee_slice(ctx, text, text_len, full_width, full_width + 10.0f, speed, pause, &scroll_x, buf, sizeof(buf), &shift);
        assert(result == text);
        assert(scroll_x == 0.0f);
        assert(shift == 0.0f);

        // Zero delta time with no scroll accumulated yet: returned unchanged.
        float saved_dt = ctx->delta_time_seconds;
        ctx->delta_time_seconds = 0.0f;
        scroll_x = 0.0f;
        result = nk_console_marquee_slice(ctx, text, text_len, full_width, full_width * 0.5f, speed, pause, &scroll_x, buf, sizeof(buf), &shift);
        assert(result == text);
        assert(scroll_x == 0.0f);
        ctx->delta_time_seconds = saved_dt;

        // Pause window: scroll advances but offset is still negative, full text returned.
        float avail = full_width * 0.5f;
        ctx->delta_time_seconds = 0.1f;
        scroll_x = 0.0f;
        result = nk_console_marquee_slice(ctx, text, text_len, full_width, avail, speed, pause, &scroll_x, buf, sizeof(buf), &shift);
        assert(scroll_x > 0.0f);
        assert(result == text);

        // After enough time, text starts scrolling (returned slice differs from text).
        scroll_x = 0.0f;
        ctx->delta_time_seconds = pause + 0.5f;
        result = nk_console_marquee_slice(ctx, text, text_len, full_width, avail, speed, pause, &scroll_x, buf, sizeof(buf), &shift);
        assert(result == buf);
        assert(strlen(result) > 0);

        // A zero delta frame keeps the scrolled slice instead of snapping back to
        // the start of the text, so high frame rates don't strobe the marquee.
        float scrolled_x = scroll_x;
        float scrolled_shift = shift;
        char scrolled[256];
        strcpy(scrolled, result);
        ctx->delta_time_seconds = 0.0f;
        result = nk_console_marquee_slice(ctx, text, text_len, full_width, avail, speed, pause, &scroll_x, buf, sizeof(buf), &shift);
        assert(result == buf);
        assert(strcmp(result, scrolled) == 0);
        assert(scroll_x == scrolled_x);
        assert(shift == scrolled_shift);

        // Wrap-around: scroll_x exceeding total_cycle gets wrapped.
        float pause_pixels = pause * speed;
        float total_cycle = full_width + pause_pixels;
        scroll_x = total_cycle - 1.0f;
        ctx->delta_time_seconds = 2.0f / speed;
        result = nk_console_marquee_slice(ctx, text, text_len, full_width, avail, speed, pause, &scroll_x, buf, sizeof(buf), &shift);
        assert(scroll_x < total_cycle);

        // The reported shift is the sub-character remainder of the scroll offset.
        scroll_x = pause_pixels + 1.0f;
        ctx->delta_time_seconds = 0.0f;
        result = nk_console_marquee_slice(ctx, text, text_len, full_width, avail, speed, pause, &scroll_x, buf, sizeof(buf), &shift);
        assert(result == buf);
        assert(shift >= 0.0f);
        assert(shift <= 1.0f); // First glyph hasn't fully scrolled off yet.

        // Small buffer: output is truncated safely.
        char tiny_buf[4];
        scroll_x = pause_pixels + 1.0f;
        ctx->delta_time_seconds = 0.01f;
        result = nk_console_marquee_slice(ctx, text, text_len, full_width, avail, speed, pause, &scroll_x, tiny_buf, sizeof(tiny_buf), &shift);
        assert(strlen(result) <= 3);

        // A NULL shift pointer is allowed.
        scroll_x = pause_pixels + 1.0f;
        result = nk_console_marquee_slice(ctx, text, text_len, full_width, avail, speed, pause, &scroll_x, buf, sizeof(buf), NULL);
        assert(result == buf);

        ctx->delta_time_seconds = saved_dt;
    }

    // nk_console_textedit_set_filter()
    {
        static char filter_buffer[32] = "";
        nk_console* filtered = nk_console_textedit(console, "Filtered", filter_buffer, (int)sizeof(filter_buffer));
        assert(filtered != NULL);

        // ASCII entry is the default.
        assert(nk_console_textedit_get_filter(filtered) == nk_filter_ascii);

        // NULL restores the default.
        nk_console_textedit_set_filter(filtered, nk_filter_hex);
        assert(nk_console_textedit_get_filter(filtered) == nk_filter_hex);
        nk_console_textedit_set_filter(filtered, NULL);
        assert(nk_console_textedit_get_filter(filtered) == nk_filter_ascii);

        // Restrict the widget to decimal digits, then build the on-screen keyboard.
        nk_console_textedit_set_filter(filtered, nk_filter_decimal);
        nk_console_textedit_button_main_click(filtered, NULL);

        nk_console* digit = NULL;
        nk_console* letter = NULL;
        nk_console* shift = NULL;
        for (int i = 0; i < (int)cvector_size(filtered->children); i++) {
            nk_console* row = filtered->children[i];
            if (row->type != NK_CONSOLE_ROW) {
                continue;
            }
            for (int k = 0; k < (int)cvector_size(row->children); k++) {
                nk_console* key = row->children[k];
                if (nk_console_button_get_symbol(key) == NK_SYMBOL_TRIANGLE_UP_OUTLINE) {
                    shift = key;
                }
                else if (key->label != NULL && strcmp(key->label, "5") == 0) {
                    digit = key;
                }
                else if (key->label != NULL && strcmp(key->label, "q") == 0) {
                    letter = key;
                }
            }
        }
        assert(digit != NULL && letter != NULL && shift != NULL);

        // Keys the filter rejects are shown as disabled; allowed keys are not.
        assert(nk_console_is_disabled(digit) == nk_false);
        assert(nk_console_is_disabled(letter) == nk_true);

        // Pressing a rejected key does nothing, while an allowed key is appended.
        nk_console_textedit_key_click(letter, NULL);
        assert(strcmp(filter_buffer, "") == 0);
        nk_console_textedit_key_click(digit, NULL);
        assert(strcmp(filter_buffer, "5") == 0);

        // Toggling shift re-evaluates the filter against the new labels: "5" becomes "%".
        nk_console_textedit_key_click(shift, NULL);
        assert(strcmp(digit->label, "%") == 0);
        assert(nk_console_is_disabled(digit) == nk_true);
        nk_console_textedit_key_click(digit, NULL);
        assert(strcmp(filter_buffer, "5") == 0);

        // Restore the console state for the remaining tests.
        nk_console_free_children(filtered);
        nk_console_set_active_parent(console);
    }

    // nk_console_textedit_masked() edits, driven through real render passes.
    {
        struct nk_console* masked_console = nk_console_init(ctx);
        assert(masked_console != NULL);

        // A masked buffer holding more than 1024 characters isn't truncated by rendering.
        static char big_buffer[2048];
        for (int i = 0; i < 1500; i++) {
            big_buffer[i] = (char)('a' + i % 26);
        }
        big_buffer[1500] = '\0';
        nk_console* big = nk_console_textedit_masked(masked_console, "Big", big_buffer, (int)sizeof(big_buffer));
        assert(big != NULL);
        nk_console_textedit_button_main_click(big, NULL);
        assert(big->children[0]->type == NK_CONSOLE_TEXTEDIT_TEXT);
        nk_console_set_active_widget(big->children[0]);
        for (int frame = 0; frame < 3; frame++) {
            test_render_frame(masked_console, NULL, NK_KEY_NONE);
        }
        assert(strlen(big_buffer) == 1500);
        assert(big_buffer[1499] == (char)('a' + 1499 % 26));
        assert(((nk_console_textedit_data*)big->data)->changed == nk_false);

        // Typing past 1024 characters appends to the real buffer.
        test_render_frame(masked_console, NULL, NK_KEY_TEXT_END);
        test_render_frame(masked_console, "Z", NK_KEY_NONE);
        assert(strlen(big_buffer) == 1501);
        assert(big_buffer[1500] == 'Z');
        assert(((nk_console_textedit_data*)big->data)->changed == nk_true);
        nk_console_free_children(big);
        nk_console_set_active_parent(masked_console);

        // Edits are applied at the cursor, not at the end of the real buffer.
        static char edit_buffer[32] = "abcd";
        nk_console* edit = nk_console_textedit_masked(masked_console, "Edit", edit_buffer, (int)sizeof(edit_buffer));
        assert(edit != NULL);
        nk_console_textedit_button_main_click(edit, NULL);
        nk_console_set_active_widget(edit->children[0]);
        test_render_frame(masked_console, NULL, NK_KEY_NONE);
        assert(strcmp(edit_buffer, "abcd") == 0);
        test_render_frame(masked_console, NULL, NK_KEY_TEXT_END);
        test_render_frame(masked_console, NULL, NK_KEY_LEFT);
        test_render_frame(masked_console, NULL, NK_KEY_LEFT);
        test_render_frame(masked_console, "X", NK_KEY_NONE);
        assert(strcmp(edit_buffer, "abXcd") == 0);

        // Typing '*' is inserted at the cursor too.
        test_render_frame(masked_console, "*", NK_KEY_NONE);
        assert(strcmp(edit_buffer, "abX*cd") == 0);

        // Backspace removes the character before the cursor.
        test_render_frame(masked_console, NULL, NK_KEY_BACKSPACE);
        assert(strcmp(edit_buffer, "abXcd") == 0);
        test_render_frame(masked_console, NULL, NK_KEY_BACKSPACE);
        assert(strcmp(edit_buffer, "abcd") == 0);

        // Delete removes the character after the cursor.
        test_render_frame(masked_console, NULL, NK_KEY_DEL);
        assert(strcmp(edit_buffer, "abd") == 0);

        // Typing at the start inserts at the start.
        test_render_frame(masked_console, NULL, NK_KEY_TEXT_START);
        test_render_frame(masked_console, "Y", NK_KEY_NONE);
        assert(strcmp(edit_buffer, "Yabd") == 0);
        nk_console_free_children(edit);
        nk_console_set_active_parent(masked_console);

        // The selection is kept within the text when it's shortened elsewhere, like by the on-screen keyboard.
        static char shorten_buffer[32];
        for (int i = 0; i < 2; i++) {
            strcpy(shorten_buffer, "abcd");
            nk_console* shorten = i == 0 ? nk_console_textedit(masked_console, "Shorten", shorten_buffer, (int)sizeof(shorten_buffer)) : nk_console_textedit_masked(masked_console, "Shorten", shorten_buffer, (int)sizeof(shorten_buffer));
            nk_console_textedit_button_main_click(shorten, NULL);
            nk_console_set_active_widget(shorten->children[0]);
            test_render_frame(masked_console, NULL, NK_KEY_NONE);
            test_render_frame(masked_console, NULL, NK_KEY_TEXT_SELECT_ALL);
            struct nk_window* shorten_window = nk_window_find(ctx, "masked_test");
            assert(shorten_window != NULL);
            shorten_window->edit.sel_start = 2;
            shorten_window->edit.sel_end = 4;
            shorten_buffer[1] = '\0';
            test_render_frame(masked_console, NULL, NK_KEY_NONE);
            assert(shorten_window->edit.sel_start <= 1 && shorten_window->edit.sel_end <= 1 && shorten_window->edit.cursor <= 1);
            test_render_frame(masked_console, "Z", NK_KEY_NONE);
            assert(strcmp(shorten_buffer, "aZ") == 0);
            nk_console_free_children(shorten);
            nk_console_set_active_parent(masked_console);
        }

        // Multi-byte UTF-8 characters are masked and deleted as whole glyphs.
        static char utf8_buffer[32] = "a\xc3\xa9\xe2\x82\xac"; // "a", U+00E9, U+20AC
        nk_console* utf8 = nk_console_textedit_masked(masked_console, "UTF-8", utf8_buffer, (int)sizeof(utf8_buffer));
        assert(utf8 != NULL);
        nk_console_textedit_set_filter(utf8, nk_filter_default);
        nk_console_textedit_button_main_click(utf8, NULL);
        nk_console_set_active_widget(utf8->children[0]);
        test_render_frame(masked_console, NULL, NK_KEY_NONE);
        assert(strcmp(utf8_buffer, "a\xc3\xa9\xe2\x82\xac") == 0);
        test_render_frame(masked_console, NULL, NK_KEY_TEXT_END);
        test_render_frame(masked_console, NULL, NK_KEY_BACKSPACE);
        assert(strcmp(utf8_buffer, "a\xc3\xa9") == 0);
        test_render_frame(masked_console, "\xc3\xb1", NK_KEY_NONE); // U+00F1
        assert(strcmp(utf8_buffer, "a\xc3\xa9\xc3\xb1") == 0);
        test_render_frame(masked_console, NULL, NK_KEY_LEFT);
        test_render_frame(masked_console, NULL, NK_KEY_BACKSPACE);
        assert(strcmp(utf8_buffer, "a\xc3\xb1") == 0);
        nk_console_free_children(utf8);
        nk_console_set_active_parent(masked_console);

        // A full buffer with multi-byte characters can't overflow through the mask.
        static char full_buffer[6] = "\xc3\xa9\xc3\xa9"; // Two U+00E9, 4 bytes plus terminator.
        nk_console* full = nk_console_textedit_masked(masked_console, "Full", full_buffer, (int)sizeof(full_buffer));
        assert(full != NULL);
        nk_console_textedit_set_filter(full, nk_filter_default);
        nk_console_textedit_button_main_click(full, NULL);
        nk_console_set_active_widget(full->children[0]);
        test_render_frame(masked_console, NULL, NK_KEY_TEXT_END);
        test_render_frame(masked_console, "x\xc3\xb1", NK_KEY_NONE);
        assert(strcmp(full_buffer, "\xc3\xa9\xc3\xa9x") == 0);
        test_render_frame(masked_console, "\xc3\xb1", NK_KEY_NONE);
        assert(strcmp(full_buffer, "\xc3\xa9\xc3\xa9x") == 0);

        nk_console_free(masked_console);
    }

    // nk_console_textedit_text_render() returns its own row's bounds, not the previous row's.
    {
        struct nk_console* bounds_console = nk_console_init(ctx);
        assert(bounds_console != NULL);
        static char bounds_buffer[32] = "bounds";
        nk_console* edit = nk_console_textedit(bounds_console, "Bounds", bounds_buffer, (int)sizeof(bounds_buffer));
        assert(edit != NULL);
        nk_console_textedit_button_main_click(edit, NULL);
        nk_console* text = edit->children[0];
        assert(text->type == NK_CONSOLE_TEXTEDIT_TEXT);
        nk_console_set_height(text, 40);

        if (nk_begin(ctx, "bounds_test", nk_rect(0, 0, 300, 800), 0)) {
            // A tall row above the text field.
            nk_layout_row_dynamic(ctx, 100, 1);
            struct nk_rect tall = nk_widget_bounds(ctx);
            nk_label(ctx, "Tall", NK_TEXT_LEFT);

            struct nk_rect bounds = nk_console_textedit_text_render(text);
            // Nuklear's row height includes the item spacing below it.
            assert(bounds.h == 40 + ctx->style.window.spacing.y);
            assert(bounds.y >= tall.y + tall.h);
        }
        nk_end(ctx);
        test_end_frame(ctx);

        nk_console_free(bounds_console);
    }

    // nk_console_widget_type_name()
    {
        // Known values map to their lowercase names.
        assert(strcmp(nk_console_widget_type_name(NK_CONSOLE_BUTTON), "button") == 0);
        assert(strcmp(nk_console_widget_type_name(NK_CONSOLE_LABEL), "label") == 0);
        assert(strcmp(nk_console_widget_type_name(NK_CONSOLE_UNKNOWN), "unknown") == 0);
        assert(strcmp(nk_console_widget_type_name(NK_CONSOLE_CHART), "chart") == 0);
        assert(strcmp(nk_console_widget_type_name(NK_CONSOLE_TEXT_VIEW), "text_view") == 0);
        assert(strcmp(nk_console_widget_type_name(NK_CONSOLE_CONTEXT_MENU), "context_menu") == 0);

        // Out-of-range values fall back to "unknown".
        assert(strcmp(nk_console_widget_type_name(NK_CONSOLE_LAST), "unknown") == 0);

        // Every widget type has its own name.
        for (int type = NK_CONSOLE_UNKNOWN + 1; type < NK_CONSOLE_LAST; type++) {
            assert(strcmp(nk_console_widget_type_name((nk_console_widget_type)type), "unknown") != 0);
        }
    }

    // nk_console_tabs()
    {
        nk_console* screen = nk_console_button(console, "Tabs Screen");
        nk_console* above = nk_console_button(screen, "Above");
        nk_console* tabs = nk_console_tabs(screen);
        assert(tabs != NULL);
        assert(tabs->type == NK_CONSOLE_TABS);
        assert(strcmp(nk_console_widget_type_name(NK_CONSOLE_TABS), "tabs") == 0);
        nk_console* tab_a = nk_console_tab(tabs, "A");
        nk_console* tab_b = nk_console_tab(tabs, "B");
        nk_console* tab_c = nk_console_tab(tabs, "C");
        assert(tab_a != NULL && tab_b != NULL && tab_c != NULL);
        assert(nk_console_tabs_selected_index(tabs) == 0);

        // Widgets are siblings of the tabs widget, and only the selected tab's are visible.
        nk_console* a1 = nk_console_button(tab_a, "A1");
        nk_console* a2 = nk_console_button(tab_a, "A2");
        nk_console* b1 = nk_console_button(tab_b, "B1");
        nk_console* c1 = nk_console_button(tab_c, "C1");
        nk_console* below = nk_console_button(screen, "Below");
        assert(a1->parent == screen && b1->parent == screen);
        assert(cvector_size(screen->children) == 7);
        assert(nk_console_get_widget_index(tabs) == 1);
        assert(nk_console_get_widget_index(below) == 6);
        assert(nk_console_is_visible(a1) && nk_console_is_visible(a2) && !nk_console_is_visible(b1) && !nk_console_is_visible(c1) && nk_console_is_visible(below));

        // Adding to an earlier tab keeps the tab's widgets before the widgets after the tabs.
        nk_console* a3 = nk_console_button(tab_a, "A3");
        assert(nk_console_get_widget_index(below) == 7);
        assert(nk_console_get_widget_index(a3) < nk_console_get_widget_index(below));

        // Selecting a tab shows its widgets and triggers the changed event.
        int changed = 0;
        nk_console_add_event_handler(tabs, NK_CONSOLE_EVENT_CHANGED, &test_event_counter, &changed, NULL);
        nk_console_tabs_set_selected_index(tabs, 1);
        assert(nk_console_tabs_selected_index(tabs) == 1);
        assert(!nk_console_is_visible(a1) && nk_console_is_visible(b1) && !nk_console_is_visible(c1));
        assert(changed == 1);
        nk_console_tabs_set_selected_index(tabs, 1);
        nk_console_tabs_set_selected_index(tabs, 99);
        assert(nk_console_tabs_selected_index(tabs) == 1);
        assert(changed == 1);
        nk_console_tabs_set_selected_index(tabs, 0);

        // Tabs can be selected and checked directly.
        assert(nk_console_tabs_get_selected_tab(tabs) == tab_a);
        assert(nk_console_tabs_selected(tab_a) && !nk_console_tabs_selected(tab_c));
        nk_console_tabs_set_selected(tab_c);
        assert(nk_console_tabs_selected(tab_c) && !nk_console_tabs_selected(tab_a));
        assert(nk_console_tabs_selected_index(tabs) == 2);
        assert(nk_console_is_visible(c1) && !nk_console_is_visible(a1));
        assert(changed == 3);
        nk_console_tabs_set_selected(tab_a);

        // LB/RB (Shift+Up/Down) switch tabs, wrapping around the ends, and focus follows into the tab.
        nk_console_set_active_parent(screen);
        nk_console_set_active_widget(a2);
        test_tap_key(console, NK_KEY_DOWN, nk_true);
        assert(nk_console_tabs_selected_index(tabs) == 1);
        assert(screen->activeWidget == b1);
        test_tap_key(console, NK_KEY_DOWN, nk_true);
        assert(nk_console_tabs_selected_index(tabs) == 2);
        test_tap_key(console, NK_KEY_DOWN, nk_true);
        assert(nk_console_tabs_selected_index(tabs) == 0);

        // The last active widget in a tab is restored.
        assert(screen->activeWidget == a2);
        test_tap_key(console, NK_KEY_UP, nk_true);
        assert(nk_console_tabs_selected_index(tabs) == 2);
        assert(screen->activeWidget == c1);

        // Ctrl+Tab/Ctrl+Shift+Tab switch tabs too.
        test_tap_ctrl_tab(console, nk_false);
        assert(nk_console_tabs_selected_index(tabs) == 0);
        test_tap_ctrl_tab(console, nk_true);
        assert(nk_console_tabs_selected_index(tabs) == 2);

        // Disabled tabs are skipped.
        nk_console_set_disabled(tab_a, nk_true);
        test_tap_key(console, NK_KEY_DOWN, nk_true);
        assert(nk_console_tabs_selected_index(tabs) == 1);
        nk_console_set_disabled(tab_a, nk_false);

        // LB/RB don't switch a disabled tabs widget, and don't page either.
        nk_console_set_active_widget(b1);
        nk_console_set_disabled(tabs, nk_true);
        test_tap_key(console, NK_KEY_DOWN, nk_true);
        assert(nk_console_tabs_selected_index(tabs) == 1);
        assert(screen->activeWidget == b1);
        nk_console_set_disabled(tabs, nk_false);

        // Left/Right switch tabs while the tab headers are focused, keeping focus on the headers.
        nk_console_set_active_widget(tabs);
        test_tap_key(console, NK_KEY_RIGHT, nk_false);
        assert(nk_console_tabs_selected_index(tabs) == 2);
        assert(screen->activeWidget == tabs);
        test_tap_key(console, NK_KEY_LEFT, nk_false);
        assert(nk_console_tabs_selected_index(tabs) == 1);

        // LB/RB switch tabs while the tab headers are focused too.
        test_tap_key(console, NK_KEY_DOWN, nk_true);
        assert(nk_console_tabs_selected_index(tabs) == 2);
        assert(screen->activeWidget == tabs);
        test_tap_key(console, NK_KEY_UP, nk_true);
        assert(nk_console_tabs_selected_index(tabs) == 1);

        // Outside of the tabs, LB/RB page rather than switching tabs.
        nk_console_set_active_widget(above);
        test_tap_key(console, NK_KEY_DOWN, nk_true);
        assert(nk_console_tabs_selected_index(tabs) == 1);
        assert(screen->activeWidget == below);
        test_tap_key(console, NK_KEY_UP, nk_true);
        assert(nk_console_tabs_selected_index(tabs) == 1);
        assert(screen->activeWidget == above);

        // Without tabs, LB/RB still page.
        nk_console* no_tabs = nk_console_button(console, "No Tabs Screen");
        nk_console* first = nk_console_button(no_tabs, "First");
        nk_console* second = nk_console_button(no_tabs, "Second");
        nk_console_set_active_parent(no_tabs);
        nk_console_set_active_widget(first);
        test_tap_key(console, NK_KEY_DOWN, nk_true);
        assert(no_tabs->activeWidget == second);
        nk_console_set_active_parent(screen);

        nk_console_tabs_set_selected_index(tabs, 2);

        // Freeing a widget within a tab removes it from the tab.
        nk_console_free(a3);
        assert(cvector_size(((nk_console_tab_data*)tab_a->data)->referenced_children) == 2);

        // Freeing the selected tab frees its widgets, and selects the first remaining tab.
        size_t before = cvector_size(screen->children);
        nk_console_free(tab_c);
        assert(cvector_size(screen->children) == before - 1);
        test_render_frame(console, NULL, NK_KEY_NONE);
        assert(nk_console_tabs_selected_index(tabs) == 0);
        assert(nk_console_is_visible(a1) && !nk_console_is_visible(b1));

        // Freeing the tabs widget frees all its tabs' widgets.
        nk_console_free(tabs);
        assert(cvector_size(screen->children) == 2);
        assert(screen->children[0] == above && screen->children[1] == below);
        test_render_frame(console, NULL, NK_KEY_NONE);

        // Freeing an earlier tab keeps the same tab selected.
        nk_console* free_screen = nk_console_button(console, "Tabs Free Screen");
        nk_console* free_tabs = nk_console_tabs(free_screen);
        nk_console* tab_x = nk_console_tab(free_tabs, "X");
        nk_console* tab_y = nk_console_tab(free_tabs, "Y");
        nk_console* tab_z = nk_console_tab(free_tabs, "Z");
        nk_console_button(tab_x, "X1");
        nk_console* y1 = nk_console_button(tab_y, "Y1");
        nk_console* z1 = nk_console_button(tab_z, "Z1");
        nk_console_tabs_set_selected_index(free_tabs, 1);
        nk_console_free(tab_x);
        assert(nk_console_tabs_selected_index(free_tabs) == 0);
        assert(nk_console_is_visible(y1) && !nk_console_is_visible(z1));
        nk_console_set_active_parent(free_screen);
        test_render_frame(console, NULL, NK_KEY_NONE);
        assert(nk_console_tabs_selected_index(free_tabs) == 0);
        assert(nk_console_is_visible(y1) && !nk_console_is_visible(z1));

        // Freeing the selected tab selects the first remaining one.
        nk_console_free(tab_y);
        assert(nk_console_tabs_get_selected_tab(free_tabs) == tab_z);
        assert(nk_console_is_visible(z1));
        nk_console_set_active_parent(console);
        nk_console_free(free_screen);

        // Freeing a screen with tabs frees everything.
        nk_console* tabs2 = nk_console_tabs(screen);
        nk_console_button(nk_console_tab(tabs2, "X"), "X1");
        nk_console_button(nk_console_tab(tabs2, "Y"), "Y1");
        nk_console_set_active_parent(console);
        nk_console_free(screen);
        nk_console_free(no_tabs);
        test_render_frame(console, NULL, NK_KEY_NONE);
    }

    // Containers hide widgets without touching the user's visible flag.
    {
        nk_console* screen = nk_console_button(console, "Container Visibility Screen");
        nk_console_set_active_parent(screen);

        // A widget the user hid within a tab stays hidden through tab switches.
        nk_console* tabs = nk_console_tabs(screen);
        nk_console* tab_a = nk_console_tab(tabs, "A");
        nk_console* tab_b = nk_console_tab(tabs, "B");
        nk_console* a1 = nk_console_button(tab_a, "A1");
        nk_console* a_hidden = nk_console_button(tab_a, "A Hidden");
        nk_console* b1 = nk_console_button(tab_b, "B1");
        a_hidden->visible = nk_false;
        assert(b1->visible && !nk_console_is_visible(b1));
        nk_console_tabs_set_selected_index(tabs, 1);
        assert(a1->visible && !nk_console_is_visible(a1) && nk_console_is_visible(b1));
        nk_console_tabs_set_selected_index(tabs, 0);
        assert(nk_console_is_visible(a1) && !a_hidden->visible && !nk_console_is_visible(a_hidden));
        assert(!nk_console_selectable(a_hidden));
        a_hidden->visible = nk_true;
        assert(nk_console_is_visible(a_hidden));

        // A Tree within a tab hides its children along with the tab.
        nk_console* tree = nk_console_tree(tab_b, "Tree", nk_true);
        nk_console* tree_child = nk_console_button(tree, "Tree Child");
        nk_console* tree_hidden = nk_console_button(tree, "Tree Hidden");
        nk_console* b2 = nk_console_button(tab_b, "B2");
        tree_hidden->visible = nk_false;
        assert(!nk_console_is_visible(tree) && !nk_console_is_visible(tree_child));

        // Widgets added to the tab after the tree sit after the tree's children.
        assert(nk_console_get_widget_index(tree_child) == nk_console_get_widget_index(tree) + 1);
        assert(nk_console_get_widget_index(b2) == nk_console_get_widget_index(tree) + 3);
        nk_console_tabs_set_selected_index(tabs, 1);
        assert(nk_console_is_visible(tree) && nk_console_is_visible(tree_child) && !nk_console_is_visible(tree_hidden));

        // A collapsed tree keeps its children hidden when its tab is selected.
        nk_console_tree_set_expanded(tree, nk_false);
        assert(!nk_console_is_visible(tree_child) && tree_child->visible);
        nk_console_tabs_set_selected_index(tabs, 0);
        nk_console_tabs_set_selected_index(tabs, 1);
        assert(nk_console_is_visible(tree) && !nk_console_is_visible(tree_child));

        // Expanding a tree in an unselected tab keeps its children hidden, and a user-hidden child stays hidden.
        nk_console_tabs_set_selected_index(tabs, 0);
        nk_console_tree_set_expanded(tree, nk_true);
        assert(!nk_console_is_visible(tree_child));
        nk_console_tabs_set_selected_index(tabs, 1);
        assert(nk_console_is_visible(tree_child) && !nk_console_is_visible(tree_hidden));
        assert(!tree_hidden->visible);

        // LB/RB from a tree child within a tab switch tabs, and focus returns to it.
        nk_console_set_active_widget(tree_child);
        test_tap_key(console, NK_KEY_DOWN, nk_true);
        assert(nk_console_tabs_selected_index(tabs) == 0);
        assert(screen->activeWidget == a1);
        test_tap_key(console, NK_KEY_DOWN, nk_true);
        assert(nk_console_tabs_selected_index(tabs) == 1);
        assert(screen->activeWidget == tree_child);

        // Hiding the tree hides its children, and hiding the tabs widget hides all its tabs' widgets.
        tree->visible = nk_false;
        assert(!nk_console_is_visible(tree_child) && nk_console_is_visible(b2));
        tree->visible = nk_true;
        tabs->visible = nk_false;
        assert(!nk_console_is_visible(b2) && !nk_console_is_visible(tree_child));
        tabs->visible = nk_true;
        assert(nk_console_is_visible(b2) && nk_console_is_visible(tree_child));

        // A searchable List View within a tab shows its search field only along with the tab.
        nk_console* list_view = nk_console_list_view(tab_a, "tab_list_view", 3, 5, list_view_get_label);
        nk_console_list_view_set_searchable(list_view, nk_true);
        nk_console* search = ((nk_console_list_view_data*)list_view->data)->search;
        assert(search != NULL);
        assert(nk_console_get_widget_index(search) == nk_console_get_widget_index(list_view) - 1);
        assert(!nk_console_is_visible(list_view) && !nk_console_is_visible(search));
        nk_console_tabs_set_selected_index(tabs, 0);
        assert(nk_console_is_visible(list_view) && nk_console_is_visible(search));
        test_render_frame(console, NULL, NK_KEY_NONE);

        // Freeing the tab with the tree frees the tree's children too.
        size_t before = cvector_size(screen->children);
        nk_console_free(tab_b);
        assert(cvector_size(screen->children) == before - 5);
        test_render_frame(console, NULL, NK_KEY_NONE);

        nk_console_set_active_parent(console);
        nk_console_free(screen);
        test_render_frame(console, NULL, NK_KEY_NONE);
    }

    // A widget the user hid within a tree stays hidden through expanding and collapsing.
    {
        nk_console* tree = nk_console_tree(console, "User Hidden Tree", nk_false);
        nk_console* shown = nk_console_label(tree, "Shown");
        nk_console* hidden = nk_console_label(tree, "Hidden");
        hidden->visible = nk_false;
        assert(shown->visible && !nk_console_is_visible(shown) && !nk_console_is_visible(hidden));
        nk_console_tree_set_expanded(tree, nk_true);
        assert(nk_console_is_visible(shown) && !nk_console_is_visible(hidden) && !hidden->visible);
        nk_console_tree_set_expanded(tree, nk_false);
        nk_console_tree_set_expanded(tree, nk_true);
        assert(!nk_console_is_visible(hidden) && !hidden->visible);
        nk_console_free(tree);
    }

    // Accordion trees collapse their expanded accordion siblings.
    {
        nk_console* screen = nk_console_button(console, "Accordion Screen");
        nk_console* first = nk_console_tree(screen, "First", nk_true);
        nk_console* first_child = nk_console_button(first, "First Child");
        nk_console* second = nk_console_tree(screen, "Second", nk_false);
        nk_console* second_child = nk_console_button(second, "Second Child");
        nk_console* third = nk_console_tree(screen, "Third", nk_true);
        nk_console_label(third, "Third Child");
        nk_console* plain = nk_console_tree(screen, "Plain", nk_true);
        nk_console_label(plain, "Plain Child");

        // Accordion is off by default, and can be toggled.
        assert(!nk_console_tree_get_accordion(first));
        nk_console_tree_set_accordion(first, nk_true);
        nk_console_tree_set_accordion(second, nk_true);
        nk_console_tree_set_accordion(third, nk_true);
        assert(nk_console_tree_get_accordion(first) && !nk_console_tree_get_accordion(plain));

        // Enabling accordion doesn't collapse anything by itself.
        assert(nk_console_tree_expanded(first) && nk_console_tree_expanded(third));

        // Expanding one collapses the accordion siblings, firing their change events, but leaves non-accordion trees alone.
        int first_changed = 0, second_changed = 0;
        nk_console_add_event_handler(first, NK_CONSOLE_EVENT_CHANGED, test_event_counter, &first_changed, NULL);
        nk_console_add_event_handler(second, NK_CONSOLE_EVENT_CHANGED, test_event_counter, &second_changed, NULL);
        nk_console_tree_set_expanded(second, nk_true);
        assert(nk_console_tree_expanded(second) && nk_console_is_visible(second_child));
        assert(!nk_console_tree_expanded(first) && !nk_console_is_visible(first_child));
        assert(!nk_console_tree_expanded(third));
        assert(nk_console_tree_expanded(plain));
        assert(first_changed == 1 && second_changed == 1);

        // Expanding a non-accordion tree leaves accordion trees alone.
        nk_console_tree_set_expanded(plain, nk_false);
        nk_console_tree_set_expanded(plain, nk_true);
        assert(nk_console_tree_expanded(second));

        // Collapsing a tree whose child has focus moves focus to the newly expanded tree.
        nk_console_set_active_parent(screen);
        nk_console_set_active_widget(second_child);
        nk_console_tree_set_expanded(first, nk_true);
        assert(!nk_console_tree_expanded(second) && screen->activeWidget == first);

        // Pressing Right on a collapsed accordion tree expands it and collapses the others.
        nk_console_set_active_widget(second);
        test_tap_key(console, NK_KEY_RIGHT, nk_false);
        assert(nk_console_tree_expanded(second) && !nk_console_tree_expanded(first));
        assert(screen->activeWidget == second);

        // Clicking through the console (Enter) toggles with the accordion too.
        nk_console_set_active_widget(first);
        test_tap_key(console, NK_KEY_ENTER, nk_false);
        assert(nk_console_tree_expanded(first) && !nk_console_tree_expanded(second));

        // Collapsing a tree directly moves focus from its hidden child onto the tree.
        nk_console_set_active_widget(first_child);
        nk_console_tree_set_expanded(first, nk_false);
        assert(screen->activeWidget == first);

        // Trees in a different container aren't siblings.
        nk_console* nested = nk_console_tree(second, "Nested", nk_false);
        nk_console_tree_set_accordion(nested, nk_true);
        nk_console_tree_set_expanded(second, nk_true);
        nk_console_tree_set_expanded(nested, nk_true);
        assert(nk_console_tree_expanded(second) && nk_console_tree_expanded(nested));

        // Freeing accordion trees cleans up after them.
        nk_console_free(second);
        nk_console_tree_set_expanded(first, nk_true);
        assert(nk_console_tree_expanded(first));
        test_render_frame(console, NULL, NK_KEY_NONE);

        nk_console_set_active_parent(console);
        nk_console_free(screen);
        test_render_frame(console, NULL, NK_KEY_NONE);
    }

    // A sibling's change event can add widgets while the accordion collapses it.
    {
        nk_console* screen = nk_console_button(console, "Accordion Events");
        nk_console* trees[3];
        for (int i = 0; i < 3; i++) {
            trees[i] = nk_console_tree(screen, "Tree", nk_true);
            nk_console_tree_set_accordion(trees[i], nk_true);
        }
        nk_console_add_event(trees[0], NK_CONSOLE_EVENT_CHANGED, &test_event_add_siblings);
        nk_console_tree_set_expanded(trees[2], nk_true);
        assert(!nk_console_tree_expanded(trees[0]) && !nk_console_tree_expanded(trees[1]));
        assert(nk_console_tree_expanded(trees[2]));
        nk_console_free(screen);
    }

    // Freeing a tree's child stops the tree from referencing it.
    {
        size_t before = cvector_size(console->children);
        nk_console* tree = nk_console_tree(console, "Freed Child Tree", nk_true);
        nk_console* kid = nk_console_label(tree, "Freed Kid");
        nk_console* kept = nk_console_label(tree, "Kept Kid");
        nk_console_free(kid);
        assert(cvector_size(((nk_console_tree_data*)tree->data)->referenced_children) == 1);

        // Collapsing and expanding the tree only touches the remaining child.
        nk_console_tree_set_expanded(tree, nk_false);
        assert(!nk_console_is_visible(kept));
        nk_console_tree_set_expanded(tree, nk_true);
        assert(nk_console_is_visible(kept));

        // Freeing the tree frees the remaining child, without touching the freed one.
        nk_console_free(tree);
        assert(cvector_size(console->children) == before);
    }

    // nk_console_free_children() on a tree frees the widgets it shows, keeping the tree and its siblings.
    {
        nk_console* screen = nk_console_button(console, "Free Tree Children Screen");
        nk_console* above = nk_console_button(screen, "Above");
        nk_console* tree = nk_console_tree(screen, "Tree", nk_true);
        nk_console* first = nk_console_button(tree, "One");
        nk_console_button(tree, "Two");
        nk_console_button(tree, "Three");
        nk_console* below = nk_console_button(screen, "Below");
        assert(cvector_size(screen->children) == 6);
        nk_console_set_active_parent(screen);
        nk_console_set_active_widget(first);

        nk_console_free_children(tree);
        assert(cvector_size(screen->children) == 3);
        assert(screen->children[0] == above && screen->children[1] == tree && screen->children[2] == below);
        assert(cvector_size(((nk_console_tree_data*)tree->data)->referenced_children) == 0);
        assert(screen->activeWidget == below);
        test_render_frame(console, NULL, NK_KEY_NONE);

        // New children are added after the tree, and follow it.
        nk_console* again = nk_console_button(tree, "Again");
        assert(cvector_size(screen->children) == 4 && screen->children[2] == again);
        nk_console_tree_set_expanded(tree, nk_false);
        assert(!nk_console_is_visible(again));

        // Freeing the tree afterwards is still safe.
        nk_console_free(tree);
        assert(cvector_size(screen->children) == 2);
        assert(screen->children[0] == above && screen->children[1] == below);
        test_render_frame(console, NULL, NK_KEY_NONE);
        nk_console_set_active_parent(console);
        nk_console_free(screen);
    }

    // Switching back to a tab whose last focused widget was freed from a tree within the tab.
    {
        nk_console* screen = nk_console_button(console, "Freed Tab Focus Screen");
        nk_console* tabs = nk_console_tabs(screen);
        nk_console* tab_a = nk_console_tab(tabs, "A");
        nk_console* tab_b = nk_console_tab(tabs, "B");
        nk_console* tree = nk_console_tree(tab_a, "Tree", nk_true);
        nk_console* leaf = nk_console_button(tree, "Leaf");
        nk_console* b1 = nk_console_button(tab_b, "B1");
        nk_console_set_active_widget(leaf);
        nk_console_tabs_set_selected(tab_b);
        assert(screen->activeWidget == b1);
        nk_console_free_children(tree);
        nk_console_tabs_set_selected(tab_a);
        assert(screen->activeWidget == tree);
        nk_console_free(screen);
    }

    // nk_console_free_children() on a tab frees the widgets it shows, keeping the tab, its siblings and other tabs.
    {
        nk_console* screen = nk_console_button(console, "Free Tab Children Screen");
        nk_console* tabs = nk_console_tabs(screen);
        nk_console* tab_a = nk_console_tab(tabs, "A");
        nk_console* tab_b = nk_console_tab(tabs, "B");
        nk_console_button(tab_a, "A1");
        nk_console* a2 = nk_console_button(tab_a, "A2");
        nk_console_button(tab_a, "A3");
        nk_console* b1 = nk_console_button(tab_b, "B1");
        nk_console* below = nk_console_button(screen, "Below");
        assert(cvector_size(screen->children) == 6);
        nk_console_set_active_parent(screen);
        nk_console_set_active_widget(a2);

        nk_console_free_children(tab_a);
        assert(cvector_size(screen->children) == 3);
        assert(screen->children[0] == tabs && screen->children[1] == b1 && screen->children[2] == below);
        assert(cvector_size(tabs->children) == 2 && nk_console_tabs_get_selected_tab(tabs) == tab_a);
        assert(cvector_size(((nk_console_tab_data*)tab_a->data)->referenced_children) == 0);
        assert(screen->activeWidget == below);
        test_render_frame(console, NULL, NK_KEY_NONE);

        // New widgets are added to the tab, and follow its selection.
        nk_console* again = nk_console_button(tab_a, "Again");
        assert(cvector_size(screen->children) == 4 && again->container == tab_a);
        assert(nk_console_is_visible(again) && !nk_console_is_visible(b1));
        nk_console_tabs_set_selected(tab_b);
        assert(!nk_console_is_visible(again) && nk_console_is_visible(b1));

        // Freeing the tab afterwards is still safe.
        nk_console_free(tab_a);
        assert(cvector_size(screen->children) == 3);
        assert(screen->children[0] == tabs && screen->children[1] == b1 && screen->children[2] == below);

        // On the Tabs widget, it frees all the tabs along with their widgets.
        nk_console_free_children(tabs);
        assert(cvector_size(tabs->children) == 0 && nk_console_tabs_get_selected_tab(tabs) == NULL);
        assert(cvector_size(screen->children) == 2);
        assert(screen->children[0] == tabs && screen->children[1] == below);
        test_render_frame(console, NULL, NK_KEY_NONE);
        nk_console_set_active_parent(console);
        nk_console_free(screen);
    }

    // nk_console_remove_event_handler()
    {
        nk_console* label = nk_console_label(console, "Remove Event Handler");
        int count_a = 0;
        int count_b = 0;
        nk_console_add_event_handler(label, NK_CONSOLE_EVENT_CLICKED, &test_event_counter, &count_a, NULL);
        nk_console_add_event_handler(label, NK_CONSOLE_EVENT_CLICKED, &test_event_counter, &count_b, NULL);
        nk_console_trigger_event(label, NK_CONSOLE_EVENT_CLICKED);
        assert(count_a == 1 && count_b == 1);

        // Only the handler matching the user data is removed.
        nk_console_remove_event_handler(label, NK_CONSOLE_EVENT_CLICKED, &test_event_counter, &count_a);
        nk_console_trigger_event(label, NK_CONSOLE_EVENT_CLICKED);
        assert(count_a == 1 && count_b == 2);

        // Handlers for other event types are left alone.
        nk_console_remove_event_handler(label, NK_CONSOLE_EVENT_CHANGED, &test_event_counter, &count_b);
        nk_console_trigger_event(label, NK_CONSOLE_EVENT_CLICKED);
        assert(count_b == 3);
        nk_console_free(label);
    }

    // NK_CONSOLE_EVENT_POST_RENDER_ONCE
    {
        nk_console* label = nk_console_label(console, "Post Render Once");
        test_post_render_once_data data = {label, 0, 0};
        nk_console_add_event_handler(label, NK_CONSOLE_EVENT_POST_RENDER_ONCE, test_post_render_once_callback, &data, test_post_render_once_destructor);

        // The handler receives the widget and the caller's user_data, then is destroyed.
        nk_console_render_window(console, "post_render_once_1", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
        assert(data.callback_count == 1);
        assert(data.destructor_count == 1);

        // It only runs once.
        nk_console_render_window(console, "post_render_once_2", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
        assert(data.callback_count == 1);
        assert(data.destructor_count == 1);
    }

    #ifdef NK_CONSOLE_TINTED
    // nk_console_theme()
    {
        static const tinted_scheme* const schemes[] = {&base16_dracula, &base16_catppuccin_latte, NULL};
        static int selected = 1;
        static int changed = 0;
        nk_console* theme = nk_console_theme(console, "Theme", schemes, 3, &selected);
        assert(theme != NULL);

        // Back, then one option per scheme, named after it.
        assert(cvector_size(theme->children) == 4);
        assert(strcmp(theme->children[1]->label, base16_dracula.name) == 0);
        assert(nk_strlen(theme->children[3]->label) == nk_strlen(NK_CONSOLE_THEME_DEFAULT_LABEL));

        // The given selection is kept, and applies right away.
        assert(selected == 1);
        assert(strcmp(theme->label, base16_catppuccin_latte.name) == 0);
        assert(test_color_is(console->ctx->style.window.background, base16_catppuccin_latte.base[0]));

        // Choosing another scheme applies it before the caller's handlers run.
        nk_console_add_event_handler(theme, NK_CONSOLE_EVENT_CHANGED, test_event_counter, &changed, NULL);
        nk_console_set_active_parent(theme);
        nk_console_trigger_event(theme->children[1], NK_CONSOLE_EVENT_CLICKED);
        assert(selected == 0);
        assert(changed == 1);
        assert(test_color_is(console->ctx->style.window.background, base16_dracula.base[0]));

        // NULL applies Nuklear's default style.
        nk_console_set_active_parent(theme);
        nk_console_trigger_event(theme->children[3], NK_CONSOLE_EVENT_CLICKED);
        assert(selected == 2);
        assert(changed == 2);
        struct nk_color window = console->ctx->style.window.background;
        assert(window.r == nk_default_color_style[NK_COLOR_WINDOW].r && window.g == nk_default_color_style[NK_COLOR_WINDOW].g && window.b == nk_default_color_style[NK_COLOR_WINDOW].b);

        // An out of range selection is clamped.
        static int out_of_range = 99;
        assert(nk_console_theme(console, "Clamped", schemes, 3, &out_of_range) != NULL);
        assert(out_of_range == 2);
        out_of_range = -5;
        assert(nk_console_theme(console, "Clamped Low", schemes, 3, &out_of_range) != NULL);
        assert(out_of_range == 0);

        // Without a selection pointer, nothing is chosen, so nothing applies.
        assert(nk_console_theme(console, "Unselected", schemes, 3, NULL) != NULL);
        assert(test_color_is(console->ctx->style.window.background, base16_dracula.base[0]));

        nk_style_default(console->ctx);
    }

    // nk_console_theme_tinted8()
    {
        static const tinted8_scheme* const schemes8[] = {&tinted8_nord, NULL};
        static int selected8 = 0;
        nk_console* theme8 = nk_console_theme_tinted8(console, "Tinted8 Theme", schemes8, 2, &selected8);
        assert(theme8 != NULL);
        assert(cvector_size(theme8->children) == 3);
        assert(strcmp(theme8->children[1]->label, tinted8_nord.name) == 0);

        // The chosen scheme applies right away, with its own ui colors.
        assert(test_color_is(console->ctx->style.window.background, tinted8_nord.ui.global.normal.background));

        // NULL applies Nuklear's default style.
        nk_console_set_active_parent(theme8);
        nk_console_trigger_event(theme8->children[2], NK_CONSOLE_EVENT_CLICKED);
        assert(selected8 == 1);
        struct nk_color window8 = console->ctx->style.window.background;
        assert(window8.r == nk_default_color_style[NK_COLOR_WINDOW].r && window8.g == nk_default_color_style[NK_COLOR_WINDOW].g && window8.b == nk_default_color_style[NK_COLOR_WINDOW].b);

        nk_style_default(console->ctx);
    }
    #else
    // Without nuklear_tinted, the theme widgets are stubs that add nothing.
    {
        static int stub_selected = 3;
        size_t children = cvector_size(console->children);
        assert(nk_console_theme(console, "Theme", NULL, 0, &stub_selected) == NULL);
        assert(nk_console_theme_tinted8(console, "Theme", NULL, 0, &stub_selected) == NULL);
        assert(stub_selected == 3);
        assert(cvector_size(console->children) == children);
    }
    #endif

    // An overflowing window scrolls without leaving room at the bottom for a horizontal scrollbar.
    {
        nk_console* nav = nk_console_init(ctx);
        struct nk_window* window;
        int i;
        for (i = 0; i < 50; i++) {
            nk_console_button(nav, "Button");
        }
        for (i = 0; i < 2; i++) {
            nk_console_render_window(nav, "footer_test", nk_rect(0, 0, 300, 200), NK_WINDOW_TITLE | NK_WINDOW_SCROLL_AUTO_HIDE);
            window = nk_window_find(ctx, "footer_test");
            assert((window->layout->flags & NK_WINDOW_NO_SCROLLBAR) == 0);
            assert(window->layout->footer_height == 0.0f);
            test_end_frame(ctx);
        }
        assert(ctx->style.window.scrollbar_size.y > 0.0f);

        // A scalable window keeps it for its scaler.
        nk_console_render_window(nav, "footer_scalable_test", nk_rect(0, 0, 300, 200), NK_WINDOW_TITLE | NK_WINDOW_SCALABLE);
        window = nk_window_find(ctx, "footer_scalable_test");
        assert(window->layout->footer_height == ctx->style.window.scrollbar_size.y);
        test_end_frame(ctx);
        nk_console_free(nav);
    }

    // Labels and tooltips are copied.
    {
        nk_console* nav = nk_console_init(ctx);
        char text[32] = "Label";
        nk_console* button = nk_console_button(nav, text);
        nk_console_set_tooltip(button, text);
        text[0] = 'X';
        assert(strcmp(nk_console_get_label(button), "Label") == 0);
        assert(strcmp(button->tooltip, "Label") == 0);

        // Setting the same text keeps the copy, so that the tooltip doesn't start scrolling over.
        const char* label = button->label;
        const char* tooltip = button->tooltip;
        nk_console_set_label(button, "Label", -1);
        nk_console_set_tooltip(button, "Label");
        assert(button->label == label);
        assert(button->tooltip == tooltip);

        // The new label can be part of the current one.
        nk_console_set_label(button, nk_console_get_label(button) + 2, 0);
        assert(strcmp(button->label, "bel") == 0);

        // The length limits how much is copied, without reading past the end.
        nk_console_set_label(button, "One;Two", 3);
        assert(strcmp(button->label, "One") == 0);
        assert(button->label_length == 3);
        nk_console_set_label(button, "One", 10);
        assert(button->label_length == 3);

        // Static labels aren't copied, and neither are the ones assigned directly.
        nk_console_set_label_static(button, text, 0);
        text[0] = 'L';
        assert(button->label == text);
        nk_console_set_label(button, text, 0);
        assert(button->label != text);
        button->label = text;
        button->tooltip = text;
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_set_label(button, NULL, 0);
        nk_console_set_tooltip(button, NULL);
        assert(button->label == NULL);
        assert(button->tooltip == NULL);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_free(nav);
    }

    // Widgets can be renamed while they're clicked.
    {
        nk_console* nav = nk_console_init(ctx);
        char buffer[16] = "text";
        char path[64] = "path";
        struct nk_colorf color = {1.0f, 0.0f, 0.0f, 1.0f};
        nk_rune key = 0;
        int selected = 0;
        char name[] = "Name";
        nk_console* widgets[6];
        widgets[0] = nk_console_button(nav, name);
        widgets[1] = nk_console_textedit(nav, name, buffer, sizeof(buffer));
        widgets[2] = nk_console_color(nav, name, &color, NK_RGBA);
        widgets[3] = nk_console_file(nav, name, path, sizeof(path));
        widgets[4] = nk_console_input_key(nav, name, &key);
        widgets[5] = nk_console_combobox(nav, name, "A;B", ';', &selected);
        for (int i = 0; i < 6; i++) {
            nk_console_set_tooltip(widgets[i], name);
            nk_console_add_event(widgets[i], NK_CONSOLE_EVENT_CLICKED, &test_rename_on_click);
        }
        for (int i = 0; i < 6; i++) {
            nk_console_set_active_parent(nav);
            nk_console_set_active_widget(widgets[i]);
            test_render_frame(nav, NULL, NK_KEY_NONE);
            test_tap_key(nav, NK_KEY_ENTER, nk_false);
            assert(strcmp(widgets[i]->tooltip, "Renamed tooltip") == 0);
            if (i < 5) {
                assert(strcmp(widgets[i]->label, "Renamed") == 0);
            }
            test_render_frame(nav, NULL, NK_KEY_NONE);
        }
        nk_console_free(nav);
    }

    // Combobox labels and items are copied.
    {
        nk_console* nav = nk_console_init(ctx);
        char label[] = "Label";
        char items[] = "One;;Three";
        int selected = 0;
        nk_console* combo = nk_console_combobox(nav, label, items, ';', &selected);
        label[0] = 'X';
        items[0] = 'X';
        assert(strcmp(((nk_console_combobox_data*)combo->data)->label, "Label") == 0);
        assert(strcmp(combo->label, "One") == 0);

        // Empty items don't use the rest of the items as their label.
        assert(strcmp(combo->children[2]->label, "") == 0);
        assert(strcmp(combo->children[3]->label, "Three") == 0);
        test_render_frame(nav, NULL, NK_KEY_NONE);

        // Renaming the chosen option also applies to the combobox.
        nk_console_set_label(combo->children[1], "First", 0);
        assert(strcmp(combo->label, "First") == 0);

        // Freeing the chosen option doesn't leave its label behind.
        nk_console_free(combo->children[1]);
        assert(strcmp(combo->label, "Label") == 0);
        test_render_frame(nav, NULL, NK_KEY_NONE);

        // The label can be the one it's showing.
        selected = 1;
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_combobox_update(combo, nk_console_get_label(combo), "A;B", ';', &selected);
        assert(strcmp(((nk_console_combobox_data*)combo->data)->label, "Three") == 0);
        assert(strcmp(combo->label, "B") == 0);
        nk_console_free_children(combo);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_free(nav);
    }

    // nk_console_key_value()
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* above = nk_console_button(nav, "Above");
        nk_console* version = nk_console_key_value(nav, "Version", "1.2.0");
        nk_console* below = nk_console_button(nav, "Below");
        assert(cvector_size(version->children) == 2);
        assert(strcmp(nk_console_get_label(version->children[0]), "Version") == 0);
        assert(strcmp(nk_console_get_label(version->children[1]), "1.2.0") == 0);
        assert((version->children[1]->alignment & NK_TEXT_ALIGN_RIGHT) != 0);

        // Keys and values can be replaced.
        nk_console_key_value_set_key(version, "Playtime");
        assert(strcmp(nk_console_get_label(version->children[0]), "Playtime") == 0);
        nk_console_key_value_set_value(version, "14h");
        assert(strcmp(nk_console_get_label(version->children[1]), "14h") == 0);

        // NULL keys and values render.
        nk_console* empty = nk_console_key_value(nav, NULL, NULL);
        nk_console_key_value_set_key(version, NULL);
        assert(strcmp(nk_console_get_label(version->children[0]), " ") == 0);
        test_render_frame(nav, NULL, NK_KEY_NONE);

        // Display only, so focus skips it.
        assert(!nk_console_selectable(version));
        assert(!nk_console_selectable(empty));
        nk_console_set_active_widget(above);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nav->activeWidget == below);
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(nav->activeWidget == above);

        // Freeing removes it from its parent.
        nk_console_free(version);
        assert(nk_console_get_widget_index(below) == 1);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_free(nav);
    }

    // A submenu with only labels still lets Back leave it.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* sub = nk_console_button(nav, "Sub");
        nk_console_label(sub, "Just a label");
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_set_active_parent(sub);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(nk_console_active_parent(nav) == sub);
        assert(sub->activeWidget == NULL);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nk_console_active_parent(nav) == sub);
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == sub);
        nk_console_free(nav);
    }

    // A submenu with only disabled widgets still lets Back leave it.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* sub = nk_console_button(nav, "Sub");
        nk_console* disabled = nk_console_button(sub, "Disabled");
        nk_console_set_disabled(disabled, nk_true);
        nk_console_set_active_parent(sub);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(sub->activeWidget == NULL);
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == sub);
        nk_console_free(nav);
    }

    // Tabs without any tabs don't take focus, so they don't trap Up/Down.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* tabs = nk_console_tabs(nav);
        nk_console* after = nk_console_button(nav, "After");
        assert(!nk_console_selectable(tabs));
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(nav->activeWidget == after);
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(nav->activeWidget == after);

        // Adding a tab makes the headers focusable again.
        nk_console_tab(tabs, "Tab");
        assert(nk_console_selectable(tabs));
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(nav->activeWidget == tabs);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nav->activeWidget == after);
        nk_console_free(nav);
    }

    // Disabling the focused widget moves focus to the nearest selectable widget, preferring the next one.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* a = nk_console_button(nav, "A");
        nk_console* b = nk_console_button(nav, "B");
        nk_console* c = nk_console_button(nav, "C");
        nk_console* d = nk_console_button(nav, "D");
        nk_console_set_active_widget(c);
        nk_console_set_disabled(c, nk_true);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(nav->activeWidget == d);
        nk_console_set_disabled(d, nk_true);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(nav->activeWidget == b);
        nk_console_set_disabled(a, nk_true);
        nk_console_set_disabled(b, nk_true);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(nav->activeWidget == NULL);
        nk_console_free(nav);
    }

    // A row whose children are all disabled is skipped, and becomes focusable again when a child is enabled.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* top_button = nk_console_button(nav, "Top");
        nk_console* row = nk_console_row_begin(nav);
        nk_console* r1 = nk_console_button(row, "R1");
        nk_console* r2 = nk_console_button(row, "R2");
        nk_console_row_end(row);
        nk_console* bottom = nk_console_button(nav, "Bottom");
        nk_console_set_disabled(r1, nk_true);
        nk_console_set_disabled(r2, nk_true);
        assert(!nk_console_selectable(row));
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(nav->activeWidget == top_button);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nav->activeWidget == bottom);

        nk_console_set_disabled(r2, nk_false);
        assert(nk_console_selectable(row));
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(nav->activeWidget == row);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(((nk_console_row_data*)row->data)->activeChild == 1);
        nk_console_free(nav);
    }

    // nk_console_date_is_leap_year(), nk_console_date_days_in_month() and nk_console_date_clamp()
    {
        assert(nk_console_date_is_leap_year(2024));
        assert(!nk_console_date_is_leap_year(2026));
        assert(!nk_console_date_is_leap_year(1900));
        assert(nk_console_date_is_leap_year(2000));

        assert(nk_console_date_days_in_month(2026, 1) == 31);
        assert(nk_console_date_days_in_month(2026, 2) == 28);
        assert(nk_console_date_days_in_month(2024, 2) == 29);
        assert(nk_console_date_days_in_month(2026, 4) == 30);
        assert(nk_console_date_days_in_month(2026, 12) == 31);
        assert(nk_console_date_days_in_month(2026, 0) == 0);
        assert(nk_console_date_days_in_month(2026, 13) == 0);

        // The day is limited to the length of the month.
        int year = 2026;
        int month = 2;
        int day = 31;
        nk_console_date_clamp(&year, &month, &day);
        assert(year == 2026 && month == 2 && day == 28);

        // Out of range values are brought into range.
        year = 0;
        month = 13;
        day = 0;
        nk_console_date_clamp(&year, &month, &day);
        assert(year == NK_CONSOLE_DATE_YEAR_MIN && month == 12 && day == 1);

        // NULL fields are ignored.
        nk_console_date_clamp(NULL, NULL, NULL);
        day = 40;
        nk_console_date_clamp(NULL, NULL, &day);
        assert(day == 31);
    }

    // nk_console_date()
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* screen = nk_console_button(nav, "Screen");
        nk_console* above = nk_console_button(screen, "Above");
        int year = 2024;
        int month = 2;
        int day = 30;
        nk_console* date = nk_console_date(screen, "Date", &year, &month, &day);
        nk_console* below = nk_console_button(screen, "Below");
        assert(date != NULL);
        assert(date->type == NK_CONSOLE_DATE);
        assert(strcmp(nk_console_widget_type_name(NK_CONSOLE_DATE), "date") == 0);
        assert(nk_console_selectable(date));

        // An invalid date is clamped on creation.
        assert(year == 2024 && month == 2 && day == 29);

        nk_console_datetime_data* data = (nk_console_datetime_data*)date->data;
        assert(data->count == 3);
        assert(!data->editing);

        int changed = 0;
        nk_console_add_event_handler(date, NK_CONSOLE_EVENT_CHANGED, &test_event_counter, &changed, NULL);

        nk_console_set_active_parent(screen);
        nk_console_set_active_widget(date);
        test_render_frame(nav, NULL, NK_KEY_NONE);

        // Up/Down move focus while not editing.
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(screen->activeWidget == below);
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(screen->activeWidget == date);
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(screen->activeWidget == above);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(screen->activeWidget == date);
        assert(changed == 0);

        // A enters edit mode, starting on the year.
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(data->editing);
        assert(data->selected == 0);

        // Up/Down change the year rather than moving focus, and Feb 29 clamps to Feb 28.
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(screen->activeWidget == date);
        assert(year == 2025 && month == 2 && day == 28);
        assert(changed == 1);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(screen->activeWidget == date);
        assert(year == 2024 && month == 2 && day == 28);
        assert(changed == 2);

        // Right selects the month, which wraps from January to December.
        test_tap_key(nav, NK_KEY_RIGHT, nk_false);
        assert(data->selected == 1);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(month == 1);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(year == 2024 && month == 12 && day == 28);
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(year == 2024 && month == 1);
        assert(changed == 5);

        // Right selects the day, which wraps within the month's length.
        test_tap_key(nav, NK_KEY_RIGHT, nk_false);
        assert(data->selected == 2);
        for (int i = 0; i < 3; i++) {
            test_tap_key(nav, NK_KEY_UP, nk_false);
        }
        assert(day == 31);
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(day == 1);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(day == 31);

        // Field selection wraps around.
        test_tap_key(nav, NK_KEY_RIGHT, nk_false);
        assert(data->selected == 0);
        test_tap_key(nav, NK_KEY_LEFT, nk_false);
        assert(data->selected == 2);

        // Moving to a shorter month clamps the day.
        test_tap_key(nav, NK_KEY_LEFT, nk_false);
        assert(data->selected == 1);
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(year == 2024 && month == 2 && day == 29);

        // The year wraps around at its limits.
        test_tap_key(nav, NK_KEY_LEFT, nk_false);
        year = NK_CONSOLE_DATE_YEAR_MAX;
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(year == NK_CONSOLE_DATE_YEAR_MIN);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(year == NK_CONSOLE_DATE_YEAR_MAX);
        year = 2026;

        // Back leaves edit mode without leaving the screen.
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(!data->editing);
        assert(nk_console_active_parent(nav) == screen);
        assert(screen->activeWidget == date);

        // A enters and leaves edit mode, remembering the selected field.
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(data->editing);
        assert(data->selected == 0);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(!data->editing);

        // Left/Right do nothing while not editing.
        int changed_before = changed;
        test_tap_key(nav, NK_KEY_RIGHT, nk_false);
        assert(data->selected == 0);
        assert(changed == changed_before);

        // Losing focus leaves edit mode.
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(data->editing);
        nk_console_set_active_widget(below);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(!data->editing);

        // A disabled date can't be edited.
        nk_console_set_disabled(date, nk_true);
        nk_console_set_active_widget(date);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(!data->editing);
        nk_console_set_disabled(date, nk_false);

        // Freeing the date removes it from its parent.
        nk_console_free(date);
        assert(cvector_size(screen->children) == 2);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_free(nav);
    }

    // nk_console_time()
    {
        nk_console* nav = nk_console_init(ctx);
        int hour = 23;
        int minute = 75;
        int second = 59;
        nk_console* time_short = nk_console_time(nav, "Time", &hour, &minute, NULL);
        nk_console* time_long = nk_console_time(nav, NULL, &hour, &minute, &second);
        assert(time_short != NULL && time_long != NULL);
        assert(time_short->type == NK_CONSOLE_TIME);
        assert(strcmp(nk_console_widget_type_name(NK_CONSOLE_TIME), "time") == 0);
        assert(time_short->columns == 2);
        assert(time_long->columns == 1);

        // Values are clamped on creation.
        assert(hour == 23 && minute == 59);

        nk_console_datetime_data* data = (nk_console_datetime_data*)time_short->data;
        assert(data->count == 2);
        assert(((nk_console_datetime_data*)time_long->data)->count == 3);

        int changed = 0;
        nk_console_add_event_handler(time_short, NK_CONSOLE_EVENT_CHANGED, &test_event_counter, &changed, NULL);

        nk_console_set_active_widget(time_short);
        test_render_frame(nav, NULL, NK_KEY_NONE);

        // The hour wraps from 23 to 0.
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(data->editing);
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(hour == 0);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(hour == 23);

        // Without seconds, field selection wraps between the hour and minute.
        test_tap_key(nav, NK_KEY_RIGHT, nk_false);
        assert(data->selected == 1);
        test_tap_key(nav, NK_KEY_RIGHT, nk_false);
        assert(data->selected == 0);
        test_tap_key(nav, NK_KEY_LEFT, nk_false);
        assert(data->selected == 1);

        // The minute wraps from 59 to 0.
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(hour == 23 && minute == 0);
        assert(nav->activeWidget == time_short);
        assert(changed == 3);

        // Leave edit mode, and move to the time with seconds.
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(!data->editing);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nav->activeWidget == time_long);

        // The seconds wrap from 0 to 59.
        data = (nk_console_datetime_data*)time_long->data;
        second = 0;
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        test_tap_key(nav, NK_KEY_LEFT, nk_false);
        assert(data->selected == 2);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(second == 59);
        assert(changed == 3);
        nk_console_free(nav);
    }

    // nk_console_action_bar()
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* first = nk_console_button(nav, "First");
        nk_console* bar = nk_console_action_bar(nav);
        assert(bar != NULL);
        assert(bar->type == NK_CONSOLE_ROW);
        assert(bar->parent == nav);

        // Each parent has one action bar, which isn't focusable until it has buttons.
        assert(nk_console_action_bar(nav) == bar);
        assert(!nk_console_selectable(bar));
        int save_count = 0;
        int cancel_count = 0;
        nk_console* save = nk_console_button_onclick_handler(bar, "Save", &test_event_counter, &save_count, NULL);
        assert(nk_console_selectable(bar));
        nk_console_button_onclick_handler(bar, "Cancel", &test_event_counter, &cancel_count, NULL);
        nk_console_button(bar, "Reset");
        assert(save->parent == bar);
        assert(bar->columns == 3);
        assert(nk_console_selectable(bar));

        // Widgets added after the bar stay above it, overflowing the window.
        nk_console* last = NULL;
        for (int i = 0; i < 80; i++) {
            last = nk_console_button(nav, "Content");
        }
        assert(nav->children[cvector_size(nav->children) - 1] == bar);
        nk_console_action_bar_data* bar_data = (nk_console_action_bar_data*)bar->data;

        // Down from the last widget moves into the bar.
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(nav->activeWidget == first);
        nk_console_set_active_widget(last);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nav->activeWidget == bar);
        assert(bar_data->row.activeChild == 0);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nav->activeWidget == bar);

        // Left and Right move between the bar's buttons.
        test_tap_key(nav, NK_KEY_RIGHT, nk_false);
        assert(bar_data->row.activeChild == 1);
        test_tap_key(nav, NK_KEY_RIGHT, nk_false);
        test_tap_key(nav, NK_KEY_RIGHT, nk_false);
        assert(bar_data->row.activeChild == 2);
        test_tap_key(nav, NK_KEY_LEFT, nk_false);
        assert(bar_data->row.activeChild == 1);

        // The bar's buttons can be found and focused directly.
        assert(nk_console_get_focused(nav) == bar->children[1]);
        nk_console_set_active_widget(save);
        assert(nav->activeWidget == bar && nk_console_get_focused(nav) == save);
        nk_console_set_active_widget(bar->children[1]);

        // Clicking a bar button.
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(cancel_count == 1);
        assert(save_count == 0);

        // Up returns to the widget focused before the bar, even when it's not the last one.
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(nav->activeWidget == last);
        nk_console_set_active_widget(first);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_set_active_widget(bar);
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(nav->activeWidget == first);

        // The bar stays pinned at the bottom of the window while the content is scrolled to the top.
        struct nk_rect clip = test_mouse_frame_at(nav, 0, 0, -1);
        float bar_y = clip.y + clip.h - ctx->style.window.spacing.y - 4.0f;
        test_mouse_frame_at(nav, clip.x + clip.w * 0.1f, bar_y, -1);
        assert(nav->activeWidget == bar);
        assert(bar_data->row.activeChild == 0);

        // A tooltip is shown above the bar, rather than covering it.
        nk_console_set_tooltip(first, "Tooltip");
        nk_console_set_active_widget(first);
        nk_input_begin(ctx);
        nk_input_motion(ctx, 0, 0);
        nk_input_end(ctx);
        nk_console_render_window(nav, "tap_test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
        const struct nk_window* win = nk_window_find(ctx, "tap_test");
        const struct nk_window* tooltip = win->popup.win;
        assert(tooltip != NULL);
        assert(tooltip->bounds.y + ctx->style.font->height <= clip.y + clip.h - ctx->style.window.spacing.y - win->layout->row.min_height);
        test_end_frame(ctx);
        test_mouse_frame_at(nav, clip.x + clip.w * 0.1f, bar_y, -1);

        // Clicking a bar button with the mouse, rather than the content scrolled behind it.
        test_mouse_frame_at(nav, clip.x + clip.w * 0.1f, bar_y, 1);
        test_mouse_frame_at(nav, clip.x + clip.w * 0.1f, bar_y, 0);
        assert(save_count == 1);
        assert(nav->activeWidget == bar);

        // ... and while the content is scrolled to the bottom.
        nk_console_set_active_widget(last);
        nk_console_set_active_parent(nav);
        test_mouse_frame_at(nav, 0, 0, -1);
        assert(nav->activeWidget == last);
        assert(nk_window_find(ctx, "tap_test")->scrollbar.y > 0);
        test_mouse_frame_at(nav, clip.x + clip.w * 0.9f, bar_y, -1);
        assert(nav->activeWidget == bar);
        assert(bar_data->row.activeChild == 2);

        // Mouse focus over the content still works.
        test_mouse_frame_at(nav, clip.x + clip.w * 0.5f, clip.y + 10.0f, -1);
        assert(nav->activeWidget != bar);

        // A gamepad button jumps straight to the bar.
        #ifndef NK_CONSOLE_NO_GAMEPAD
        nk_console_set_gamepads(nav, &gamepads);
        nk_gamepad_set_available(&gamepads, 0, nk_true);
        nk_console_set_active_widget(first);
        nk_gamepad_button(&gamepads, 0, NK_CONSOLE_ACTION_BAR_BUTTON, nk_true);
        nk_gamepad_update(&gamepads);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(nav->activeWidget == bar);
        nk_gamepad_update(&gamepads);
        nk_gamepad_set_available(&gamepads, 0, nk_false);
        #endif

        // A hidden bar isn't pinned or focusable.
        nk_console_set_active_widget(last);
        bar->visible = nk_false;
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nav->activeWidget == last);
        bar->visible = nk_true;

        // Freeing a bar button keeps the bar's focus on the same button, and freeing the bar lets a new one be made.
        bar_data->row.activeChild = 2;
        nk_console_free(save);
        assert(bar_data->row.activeChild == 1);
        nk_console_free(bar);
        assert(nav->children[cvector_size(nav->children) - 1] == last);
        nk_console* new_bar = nk_console_action_bar(nav);
        nk_console_button(new_bar, "OK");
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_free(nav);
    }

    // An action bar keeps the height it's given, and stays the last child when a list view adds its search field.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* bar = nk_console_action_bar(nav);
        nk_console_set_height(bar, 60);
        nk_console_button(bar, "OK");
        nk_console* list_view = nk_console_list_view(nav, "action_bar_lv", 3, 5, list_view_get_label);
        nk_console_button(nav, "After");
        nk_console_list_view_set_searchable(list_view, nk_true);
        assert(cvector_size(nav->children) == 4);
        assert(nav->children[0]->type == NK_CONSOLE_TEXTEDIT);
        assert(nav->children[1] == list_view);
        assert(nav->children[3] == bar);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(nk_console_height(bar) == 60);
        nk_console_list_view_set_searchable(list_view, nk_false);
        assert(cvector_size(nav->children) == 3);
        assert(nav->children[2] == bar);
        nk_console_free(nav);
    }

    // An action bar's Back button, and the Back key, leave its parent.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* sub = nk_console_button(nav, "Sub");
        nk_console_button(sub, "Content");
        nk_console* bar = nk_console_action_bar(sub);
        nk_console_button_onclick(bar, "Back", &nk_console_button_back);
        nk_console_set_active_parent(sub);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(sub->activeWidget == bar);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == sub);

        nk_console_set_active_parent(sub);
        nk_console_set_active_widget(bar);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == sub);
        nk_console_free(nav);
    }
    // Home/End/PageUp/PageDown move through a menu, skipping disabled widgets.
    {
        nk_console* menu = nk_console_init(ctx);
        nk_console_set_disabled(nk_console_button(menu, "Disabled First"), nk_true);
        nk_console* items[40];
        for (int i = 0; i < 40; i++) {
            items[i] = nk_console_button(menu, "Item");
        }
        nk_console_set_disabled(items[3], nk_true);
        nk_console_set_disabled(nk_console_button(menu, "Disabled Last"), nk_true);
        nk_console_set_active_widget(items[5]);
        test_tap_key(menu, NK_KEY_NONE, nk_false);

        test_tap_key(menu, NK_KEY_SCROLL_END, nk_false);
        assert(menu->activeWidget == items[39]);
        test_tap_key(menu, NK_KEY_NONE, nk_false);
        assert(nk_window_find(ctx, "tap_test")->scrollbar.y > 0);
        test_tap_key(menu, NK_KEY_SCROLL_START, nk_false);
        assert(menu->activeWidget == items[0]);
        test_tap_key(menu, NK_KEY_NONE, nk_false);
        assert(nk_window_find(ctx, "tap_test")->scrollbar.y == 0);

        // Backends that only send the text or line keys for Home/End work too.
        test_tap_key(menu, NK_KEY_TEXT_END, nk_false);
        assert(menu->activeWidget == items[39]);
        test_tap_key(menu, NK_KEY_TEXT_START, nk_false);
        assert(menu->activeWidget == items[0]);
        test_tap_key(menu, NK_KEY_TEXT_LINE_END, nk_false);
        assert(menu->activeWidget == items[39]);
        test_tap_key(menu, NK_KEY_TEXT_LINE_START, nk_false);
        assert(menu->activeWidget == items[0]);

        // Pages are 5 selectable widgets, stopping at the ends.
        test_tap_key(menu, NK_KEY_SCROLL_DOWN, nk_false);
        assert(menu->activeWidget == items[6]);
        test_tap_key(menu, NK_KEY_SCROLL_UP, nk_false);
        assert(menu->activeWidget == items[0]);
        test_tap_key(menu, NK_KEY_SCROLL_UP, nk_false);
        assert(menu->activeWidget == items[0]);
        nk_console_set_active_widget(items[37]);
        test_tap_key(menu, NK_KEY_SCROLL_DOWN, nk_false);
        assert(menu->activeWidget == items[39]);

        // Wrapping is off by default.
        assert(nk_console_get_wrap(menu) == nk_false);
        test_tap_key(menu, NK_KEY_DOWN, nk_false);
        assert(menu->activeWidget == items[39]);
        nk_console_set_active_widget(items[0]);
        test_tap_key(menu, NK_KEY_UP, nk_false);
        assert(menu->activeWidget == items[0]);

        // With wrapping, Up on the first goes to the last, and Down on the last goes to the first.
        nk_console_set_wrap(items[0], nk_true);
        assert(nk_console_get_wrap(menu) == nk_true);
        test_tap_key(menu, NK_KEY_UP, nk_false);
        assert(menu->activeWidget == items[39]);
        test_tap_key(menu, NK_KEY_NONE, nk_false);
        assert(nk_window_find(ctx, "tap_test")->scrollbar.y > 0);
        test_tap_key(menu, NK_KEY_DOWN, nk_false);
        assert(menu->activeWidget == items[0]);
        test_tap_key(menu, NK_KEY_DOWN, nk_false);
        assert(menu->activeWidget == items[1]);

        // Wrapping applies to the other windows too.
        nk_console* popup = nk_console_window(menu, "Popup", nk_rect(0, 0, 200, 200), NK_WINDOW_TITLE);
        nk_console* popup_first = nk_console_button(popup, "First");
        nk_console* popup_last = nk_console_button(popup, "Last");
        test_tap_key(menu, NK_KEY_NONE, nk_false);
        test_tap_key(menu, NK_KEY_UP, nk_false);
        assert(popup->activeWidget == popup_last);
        test_tap_key(menu, NK_KEY_DOWN, nk_false);
        assert(popup->activeWidget == popup_first);
        nk_console_free(popup);
        test_tap_key(menu, NK_KEY_NONE, nk_false);
        nk_console_set_active_widget(items[1]);

        // Holding Up stops at the first, without wrapping when it's released.
        float saved_dt = ctx->delta_time_seconds;
        ctx->delta_time_seconds = 1.0f;
        nk_input_begin(ctx);
        nk_input_key(ctx, NK_KEY_UP, nk_true);
        nk_input_end(ctx);
        for (int i = 0; i < 3; i++) {
            nk_console_render_window(menu, "tap_test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
            test_end_frame(ctx);
            assert(menu->activeWidget == items[0]);
            nk_input_begin(ctx);
            nk_input_end(ctx);
        }
        nk_input_begin(ctx);
        nk_input_key(ctx, NK_KEY_UP, nk_false);
        nk_input_end(ctx);
        nk_console_render_window(menu, "tap_test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
        test_end_frame(ctx);
        assert(menu->activeWidget == items[0]);

        #ifndef NK_CONSOLE_NO_GAMEPAD
        // Holding the stick wraps when it's first pushed, but not when it repeats.
        nk_console_set_gamepads(menu, &gamepads);
        nk_bool saved_available = gamepads.gamepads[0].available;
        gamepads.gamepads[0].available = nk_true;
        nk_gamepad_axis(&gamepads, 0, NK_GAMEPAD_AXIS_LEFT_Y, -1.0f);
        test_tap_key(menu, NK_KEY_NONE, nk_false);
        assert(menu->activeWidget == items[39]);
        nk_console_set_active_widget(items[1]);
        for (int i = 0; i < 3; i++) {
            test_tap_key(menu, NK_KEY_NONE, nk_false);
            assert(menu->activeWidget == items[0]);
        }
        nk_gamepad_axis(&gamepads, 0, NK_GAMEPAD_AXIS_LEFT_Y, 0.0f);
        gamepads.gamepads[0].available = saved_available;
        nk_console_set_gamepads(menu, NULL);
        #endif

        ctx->delta_time_seconds = saved_dt;
        nk_console_set_active_widget(items[1]);
        test_tap_key(menu, NK_KEY_NONE, nk_false);

        // Home/End/PageUp/PageDown are left to a focused text edit.
        static char text_buffer[64] = "Hello";
        nk_console* textedit = nk_console_textedit(menu, "Text", text_buffer, (int)sizeof(text_buffer));
        nk_console_textedit_button_main_click(textedit, NULL);
        nk_console* text = textedit->children[0];
        assert(text->type == NK_CONSOLE_TEXTEDIT_TEXT);
        nk_console_set_active_widget(text);
        test_tap_key(menu, NK_KEY_NONE, nk_false);
        enum nk_keys text_keys[] = {NK_KEY_SCROLL_START, NK_KEY_TEXT_START, NK_KEY_TEXT_LINE_START, NK_KEY_SCROLL_END, NK_KEY_TEXT_END, NK_KEY_TEXT_LINE_END, NK_KEY_SCROLL_UP, NK_KEY_SCROLL_DOWN};
        for (size_t i = 0; i < sizeof(text_keys) / sizeof(text_keys[0]); i++) {
            test_tap_key(menu, text_keys[i], nk_false);
            assert(textedit->activeWidget == text);
            assert(nk_console_active_parent(menu) == textedit);
        }
        assert(strcmp(text_buffer, "Hello") == 0);

        // Once out of the text edit, Home moves again.
        nk_console_set_active_widget(textedit->children[1]);
        test_tap_key(menu, NK_KEY_NONE, nk_false);
        test_tap_key(menu, NK_KEY_SCROLL_START, nk_false);
        assert(textedit->activeWidget == text);

        nk_console_free(menu);
    }

    // A button can free itself from its own click handler while rendering.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* first = nk_console_button(nav, "First");
        nk_console* self_free = nk_console_button_onclick(nav, "Free Me", &test_free_self);
        nk_console* last = nk_console_button(nav, "Last");
        nk_console_set_active_widget(self_free);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(cvector_size(nav->children) == 2);
        assert(nav->children[0] == first);
        assert(nav->children[1] == last);
        assert(nav->activeWidget == last);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_free(nav);
    }

    // A button within a row can free itself, or the row, from its click handler while rendering.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* row = nk_console_row_begin(nav);
        nk_console* self_free = nk_console_button_onclick(row, "Free Me", &test_free_self);
        nk_console_button(row, "Other");
        nk_console_row_end(row);
        nk_console* row_free = nk_console_row_begin(nav);
        nk_console* parent_free = nk_console_button_onclick(row_free, "Free Row", &test_free_parent);
        nk_console_row_end(row_free);
        nk_console* both_free = nk_console_row_begin(nav);
        nk_console* self_parent_free = nk_console_button_onclick(both_free, "Free Both", &test_free_self_then_parent);
        nk_console_row_end(both_free);
        nk_console* after = nk_console_button(nav, "After");

        nk_console_set_active_widget(row);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(((nk_console_row_data*)row->data)->activeChild == nk_console_get_widget_index(self_free));
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(cvector_size(row->children) == 1);
        test_render_frame(nav, NULL, NK_KEY_NONE);

        nk_console_set_active_widget(row_free);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(((nk_console_row_data*)row_free->data)->activeChild == nk_console_get_widget_index(parent_free));
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(cvector_size(nav->children) == 3);
        test_render_frame(nav, NULL, NK_KEY_NONE);

        nk_console_set_active_widget(both_free);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(((nk_console_row_data*)both_free->data)->activeChild == nk_console_get_widget_index(self_parent_free));
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(cvector_size(nav->children) == 2);
        assert(nav->children[1] == after);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_free(nav);
    }

    // A row can free its children when it loses focus to another row, or gains it from the mouse, while rendering.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* rows[2];
        for (int i = 0; i < 2; ++i) {
            rows[i] = nk_console_row_begin(nav);
            nk_console_button(rows[i], "One");
            nk_console_button(rows[i], "Two");
            nk_console_row_end(rows[i]);
        }
        nk_console_add_event(rows[0], NK_CONSOLE_EVENT_BLUR, &test_free_children);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_KEY_RIGHT, nk_false);
        assert(((nk_console_row_data*)rows[0]->data)->activeChild == 1);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nav->activeWidget == rows[1]);
        assert(cvector_size(rows[0]->children) == 0);

        nk_console* other = nk_console_button(nav, "Other");
        nk_console_set_active_widget(other);
        nk_console_add_event(rows[1], NK_CONSOLE_EVENT_FOCUS, &test_free_children);
        for (int y = 0; y < 400; y += 5) {
            nk_input_begin(ctx);
            nk_input_motion(ctx, 100, y);
            nk_input_end(ctx);
            nk_console_render_window(nav, "tap_test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
            test_end_frame(ctx);
        }
        assert(cvector_size(rows[1]->children) == 0);
        nk_input_begin(ctx);
        nk_input_motion(ctx, 0, 0);
        nk_input_end(ctx);
        nk_console_free(nav);
    }

    // A text view handles its own input, and still opens its context menu.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* text_view = nk_console_text_view(nav, "One\nTwo\nThree", 2);
        nk_console* menu = nk_console_context_menu(text_view);
        nk_console_button(menu, "Copy");
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
        assert(nk_console_active_parent(nav) == menu);
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == text_view);
        nk_console_free(nav);
    }

    // Freeing a list view along with its search field and a deeper widget while rendering releases each one once.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* list_view = nk_console_list_view(nav, "pending_list", 3, 5, &list_view_get_label);
        nk_console_list_view_set_searchable(list_view, nk_true);
        nk_console* row = nk_console_row_begin(nav);
        nk_console* button = nk_console_button(row, "Free All");
        nk_console_add_event_handler(button, NK_CONSOLE_EVENT_CLICKED, &test_free_siblings_then_self, nav, NULL);
        nk_console_row_end(row);
        nk_console_set_active_widget(row);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(cvector_size(nav->children) == 0);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_free(nav);
    }

    // Freeing a tab along with a widget nested in its content releases the widget before its parent.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* tab = nk_console_tab(nk_console_tabs(nav), "Tab");
        nk_console* row = nk_console_row_begin(tab);
        nk_console_button_onclick_handler(row, "Free Both", &test_free_siblings_then_self, tab->parent, NULL);
        nk_console_row_end(row);
        nk_console_set_active_widget(row);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(cvector_size(nav->children) == 1);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_free(nav);
    }

    // Freeing a tree, tabs or a tab while rendering also detaches the widgets they show, so they don't render again.
    for (int i = 0; i < 3; ++i) {
        nk_console* nav = nk_console_init(ctx);
        nk_console* button = nk_console_button(nav, "Free");
        nk_console* freed = i == 0 ? nk_console_tree(nav, "Tree", nk_true) : nk_console_tabs(nav);
        nk_console* parent = i == 0 ? freed : nk_console_tab(freed, "Tab");
        nk_console_button(parent, "Shown");
        nk_console_add_event_handler(button, NK_CONSOLE_EVENT_CLICKED, &test_free_container, i == 2 ? parent : freed, NULL);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(cvector_size(nav->children) == (i == 2 ? 2 : 1));
        nk_console_free(nav);
    }

    // A slider that's freed while it's dragged leaves the style as it was.
    {
        nk_console* nav = nk_console_init(ctx);
        int slider_value = 5;
        nk_console* slider = nk_console_slider_int(nav, NULL, 0, &slider_value, 10, 1);
        nk_console_button(nav, "Other");
        nk_console_add_event(slider, NK_CONSOLE_EVENT_CHANGED, &test_free_self);
        struct nk_style style = ctx->style;
        for (int y = 0; y < 200 && slider_value == 5; y += 5) {
            test_mouse_frame(nav, 150, y, nk_false);
            test_mouse_frame(nav, 150, y, nk_true);
            test_mouse_frame(nav, 250, y, nk_true);
            test_mouse_frame(nav, 250, y, nk_false);
        }
        assert(slider_value != 5);
        assert(cvector_size(nav->children) == 1);
        assert(memcmp(&style.slider, &ctx->style.slider, sizeof(style.slider)) == 0);
        nk_console_free(nav);
    }

    // A window can be freed from its own event handlers, or another window's, while rendering.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console_button(nav, "Main");
        nk_console_top_data* nav_data = (nk_console_top_data*)nav->data;
        nk_console* window = nk_console_window(nav, "Self", nk_rect(50, 300, 200, 200), NK_WINDOW_TITLE);
        nk_console_button_onclick(window, "Free Window", &test_free_top);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(cvector_size(nav_data->windows) == 0);
        assert(nk_console_focused_window(nav) == nav);

        // The window after the freed one keeps rendering.
        nk_console* first = nk_console_window(nav, "First", nk_rect(0, 0, 100, 100), NK_WINDOW_TITLE);
        window = nk_console_window(nav, "Second", nk_rect(50, 300, 200, 200), NK_WINDOW_TITLE);
        nk_console* last = nk_console_window(nav, "Last", nk_rect(0, 500, 100, 100), NK_WINDOW_TITLE);
        nk_console_button_onclick_handler(window, "Free First", &test_free_siblings_then_self, window, NULL);
        nk_console_add_event_handler(window->children[0], NK_CONSOLE_EVENT_CLICKED, &test_free_user_data, first, NULL);
        nk_console_window_focus(window);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        struct nk_window* last_win = nk_console_window_find(last);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(cvector_size(nav_data->windows) == 2);
        assert(cvector_size(window->children) == 0);
        assert(nk_console_window_find(last) == last_win);
        nk_console_free(nav);
    }

    // Freeing the last window between frames leaves the main window clickable, whether or not the freed one had focus.
    for (int i = 0; i < 2; ++i) {
        nk_console* nav = nk_console_init(ctx);
        int clicks = 0;
        nk_console_button_onclick_handler(nav, "Main", &test_event_counter, &clicks, NULL);
        nk_console* window = nk_console_window(nav, "Window", nk_rect(50, 300, 200, 200), NK_WINDOW_TITLE);
        nk_console_button(window, "Button");
        test_mouse_frame(nav, 0, 0, nk_false);
        if (i == 1) {
            nk_console_window_focus(nav);
            test_mouse_frame(nav, 0, 0, nk_false);
        }
        nk_console_free(window);
        test_mouse_frame(nav, 0, 0, nk_false);
        for (int y = 0; y < 200 && clicks == 0; y += 5) {
            test_click(nav, 150, y);
        }
        assert(clicks == 1);
        nk_console_free(nav);
    }

    // Freeing a widget drops its queued post-render events, but still destroys them.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* button = nk_console_button(nav, "Queued");
        test_post_render_once_data queued = {button, 0, 0};
        nk_console_add_event_handler(button, NK_CONSOLE_EVENT_POST_RENDER_ONCE, &test_post_render_once_callback, &queued, &test_post_render_once_destructor);
        nk_console_free(button);
        assert(queued.destructor_count == 1);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(queued.callback_count == 0);
        assert(queued.destructor_count == 1);
        nk_console_free(nav);
    }

    // Updating a combobox from its change handler, after clicking one of its items, is safe.
    {
        nk_console* nav = nk_console_init(ctx);
        static int combobox_selected = 0;
        int changed = 0;
        nk_console* combobox = nk_console_combobox(nav, "Combo", "A;B;C", ';', &combobox_selected);
        nk_console_add_event_handler(combobox, NK_CONSOLE_EVENT_CHANGED, &test_combobox_update_on_change, &changed, NULL);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(nav->activeWidget == combobox);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(nk_console_active_parent(nav) == combobox);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(changed == 1);
        assert(combobox_selected == 1);
        assert(nk_console_active_parent(nav) == nav);
        assert(cvector_size(combobox->children) == 5);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_free(nav);
    }

    // nk_console_text_view()
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* above = nk_console_button(nav, "Above");
        nk_console* text_view = nk_console_text_view(nav, "Line 1\nLine 2\nLine 3\nLine 4\nLine 5\nLine 6\nLine 7\nLine 8\n\nLine 10\r\nLine 11\nLine 12\n", 3);
        nk_console* below = nk_console_button(nav, "Below");
        assert(text_view != NULL);
        assert(text_view->type == NK_CONSOLE_TEXT_VIEW);
        assert(nk_console_selectable(text_view));
        nk_console_text_view_data* tv_data = (nk_console_text_view_data*)text_view->data;

        // Twelve lines don't fit in three, so it can scroll.
        nk_console_set_active_widget(text_view);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(tv_data->scroll_y == 0);
        assert(tv_data->max_scroll > 0);

        // Up at the top leaves for the previous widget, and Down comes back without scrolling.
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(nav->activeWidget == above);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nav->activeWidget == text_view);
        assert(tv_data->scroll_y == 0);

        // Down and Up scroll a line at a time while focused.
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nav->activeWidget == text_view);
        nk_uint line_step = tv_data->scroll_y;
        assert(line_step > 0);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(tv_data->scroll_y == line_step * 2);
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(tv_data->scroll_y == line_step);
        assert(nav->activeWidget == text_view);

        // Left and Right leave for the previous and next widgets, without scrolling.
        test_tap_key(nav, NK_KEY_LEFT, nk_false);
        assert(nav->activeWidget == above);
        nk_console_set_active_widget(text_view);
        test_tap_key(nav, NK_KEY_RIGHT, nk_false);
        assert(nav->activeWidget == below);
        nk_console_set_active_widget(text_view);
        assert(tv_data->scroll_y == line_step);

        // Home and End jump to the top and bottom.
        test_render_frame(nav, NULL, NK_KEY_TEXT_END);
        assert(tv_data->scroll_y == tv_data->max_scroll);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(tv_data->scroll_y == tv_data->max_scroll);

        // Down at the bottom leaves for the next widget, and Up comes back without scrolling.
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nav->activeWidget == below);
        test_tap_key(nav, NK_KEY_UP, nk_false);
        assert(nav->activeWidget == text_view);
        assert(tv_data->scroll_y == tv_data->max_scroll);
        test_render_frame(nav, NULL, NK_KEY_TEXT_START);
        assert(tv_data->scroll_y == 0);

        // LB/RB (Shift+Up/Down) and Page Up/Down scroll a page, keeping one line in view.
        test_tap_key(nav, NK_KEY_DOWN, nk_true);
        assert(tv_data->scroll_y == line_step * 2);
        assert(nav->activeWidget == text_view);
        test_render_frame(nav, NULL, NK_KEY_SCROLL_DOWN);
        assert(tv_data->scroll_y == line_step * 4);
        test_tap_key(nav, NK_KEY_UP, nk_true);
        assert(tv_data->scroll_y == line_step * 2);
        test_render_frame(nav, NULL, NK_KEY_SCROLL_UP);
        assert(tv_data->scroll_y == 0);

        // Long paragraphs are word-wrapped into more lines than fit.
        static const char* long_text = "The quick brown fox jumps over the lazy dog. The quick brown fox jumps over the lazy dog. The quick brown fox jumps over the lazy dog.";
        nk_console_text_view_set_text(text_view, long_text);
        assert(tv_data->scroll_y == 0);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(tv_data->max_scroll > 0);

        // Wrapping breaks at the last space that fits, or mid-word when a word doesn't fit.
        const struct nk_user_font* font = ctx->style.font;
        float word_width = font->width(font->userdata, font->height, "quick", 5);
        int consumed = 0;
        assert(nk_console_text_view_wrap(font, "quick brown", 11, word_width * 1.5f, &consumed) == 5);
        assert(consumed == 6);
        assert(nk_console_text_view_wrap(font, "quick brown", 11, word_width, &consumed) == 5);
        assert(consumed == 6);
        assert(nk_console_text_view_wrap(font, "the quick brown", 15, word_width * 1.9f, &consumed) == 9);
        assert(consumed == 10);
        assert(nk_console_text_view_wrap(font, "quick", 5, word_width * 0.5f, &consumed) < 5);
        assert(consumed > 0 && consumed < 5);
        assert(nk_console_text_view_wrap(font, "quick", 5, 0.0f, &consumed) == 1);
        assert(consumed == 1);
        assert(nk_console_text_view_wrap(font, "quick", 5, word_width * 2.0f, &consumed) == 5);
        assert(consumed == 5);

        // The text is copied, so the string can be reused.
        char short_text[] = "Short";
        nk_console_text_view_set_text(text_view, short_text);
        short_text[0] = 'x';
        assert(strcmp(tv_data->text, "Short") == 0);

        // Text that fits doesn't scroll, so Down moves straight on.
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(tv_data->max_scroll == 0);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nav->activeWidget == below);
        assert(tv_data->scroll_y == 0);

        // NULL text renders nothing.
        nk_console_text_view_set_text(text_view, NULL);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(tv_data->max_scroll == 0);

        // Filling the remaining height shows at least one line.
        nk_console* fill = nk_console_text_view(nav, long_text, 0);
        assert(((nk_console_text_view_data*)fill->data)->rows_visible == 0);
        test_render_frame(nav, NULL, NK_KEY_NONE);

        // Freeing the focused text view moves focus to its neighbour.
        nk_console_set_active_widget(text_view);
        int before = (int)cvector_size(nav->children);
        nk_console_free(text_view);
        assert((int)cvector_size(nav->children) == before - 1);
        assert(nav->activeWidget == below);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_free(nav);
    }

    // A text view that is scrolled out of the window doesn't take focus from the mouse.
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* text_view = nk_console_text_view(nav, "Text", 3);
        for (int i = 0; i < 80; i++) {
            nk_console_label(nav, "Label");
        }
        nk_console* last = nk_console_button(nav, "Last");
        nk_console_set_active_widget(last);
        nk_console_set_active_parent(nav);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        for (int i = 0; i < 2; i++) {
            nk_input_begin(ctx);
            nk_input_motion(ctx, 100, 60 + i);
            nk_input_end(ctx);
            nk_console_render_window(nav, "masked_test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
            assert(nk_window_find(ctx, "masked_test")->scrollbar.y > 0);
            test_end_frame(ctx);
        }
        assert(nav->activeWidget == last);

        // It does when the mouse moves over it.
        nk_console_set_active_widget(text_view);
        nk_console_set_active_parent(nav);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_set_active_widget(last);
        nk_input_begin(ctx);
        nk_input_motion(ctx, 100, 60);
        nk_input_end(ctx);
        nk_console_render_window(nav, "masked_test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
        test_end_frame(ctx);
        assert(nav->activeWidget == text_view);
        nk_console_free(nav);
    }

    // Wrapping applies at the ends of a list view, but not while Down is held.
    {
        nk_console* menu = nk_console_init(ctx);
        nk_console_set_wrap(menu, nk_true);
        nk_console* first = nk_console_button(menu, "First");
        nk_console* list_view = nk_console_list_view(menu, "wrap_list", 3, 2, &list_view_get_label);
        test_tap_key(menu, NK_KEY_NONE, nk_false);
        test_tap_key(menu, NK_KEY_UP, nk_false);
        assert(menu->activeWidget == list_view);
        test_tap_key(menu, NK_KEY_DOWN, nk_false);
        test_tap_key(menu, NK_KEY_DOWN, nk_false);
        assert(menu->activeWidget == first);

        // Home and End move through the list, whichever keys the backend sends for them.
        nk_console_set_active_widget(list_view);
        nk_console_list_view_data* wrap_data = (nk_console_list_view_data*)list_view->data;
        enum nk_keys home_keys[] = {NK_KEY_TEXT_LINE_START, NK_KEY_TEXT_START, NK_KEY_SCROLL_START};
        enum nk_keys end_keys[] = {NK_KEY_TEXT_LINE_END, NK_KEY_TEXT_END, NK_KEY_SCROLL_END};
        for (int i = 0; i < 3; i++) {
            test_tap_key(menu, home_keys[i], nk_false);
            assert(wrap_data->selected == 0);
            test_tap_key(menu, end_keys[i], nk_false);
            assert(wrap_data->selected == 1);
            assert(menu->activeWidget == list_view);
        }

        float saved_dt = ctx->delta_time_seconds;
        ctx->delta_time_seconds = 1.0f;
        nk_input_begin(ctx);
        nk_input_key(ctx, NK_KEY_DOWN, nk_true);
        nk_input_end(ctx);
        for (int i = 0; i < 3; i++) {
            test_tap_key(menu, NK_KEY_NONE, nk_false);
        }
        test_tap_key(menu, NK_KEY_DOWN, nk_false);
        assert(menu->activeWidget == list_view);
        ctx->delta_time_seconds = saved_dt;
        nk_console_free(menu);
    }

    // Up and Down wrap out of a text view, from the top and bottom of its text.
    {
        nk_console* menu = nk_console_init(ctx);
        nk_console_set_wrap(menu, nk_true);
        nk_console* first = nk_console_button(menu, "First");
        nk_console* text_view = nk_console_text_view(menu, "One\nTwo\nThree", 2);
        test_tap_key(menu, NK_KEY_NONE, nk_false);
        test_tap_key(menu, NK_KEY_UP, nk_false);
        assert(menu->activeWidget == text_view);
        nk_console_text_view_data* text_data = (nk_console_text_view_data*)text_view->data;
        test_tap_key(menu, NK_KEY_TEXT_LINE_END, nk_false);
        assert(text_data->max_scroll > 0 && text_data->scroll_y == text_data->max_scroll);
        test_tap_key(menu, NK_KEY_TEXT_LINE_START, nk_false);
        assert(text_data->scroll_y == 0);
        test_tap_key(menu, NK_KEY_TEXT_LINE_END, nk_false);
        assert(menu->activeWidget == text_view);
        test_tap_key(menu, NK_KEY_DOWN, nk_false);
        assert(menu->activeWidget == first);
        nk_console_free(menu);
    }

    // Home/End are left to a property that's being typed into.
    {
        nk_console* menu = nk_console_init(ctx);
        int property_value = 5;
        nk_console* property = nk_console_property_int(menu, NULL, 0, &property_value, 10, 1, 1);
        nk_console* last = nk_console_button(menu, "Last");
        test_tap_key(menu, NK_KEY_NONE, nk_false);
        struct nk_window* win = nk_window_find(ctx, "tap_test");
        win->flags &= ~(nk_flags)NK_WINDOW_ROM; // Left behind by the window freed between frames above.
        for (int x = 240; x < 280 && !win->property.active; x += 4) {
            test_click(menu, x, 40);
        }
        assert(win->property.active);
        test_tap_key(menu, NK_KEY_TEXT_END, nk_false);
        assert(menu->activeWidget == property);
        assert(win->property.active);

        // Once done typing, End moves again.
        test_tap_key(menu, NK_KEY_ENTER, nk_false);
        test_tap_key(menu, NK_KEY_NONE, nk_false);
        assert(!win->property.active);
        test_tap_key(menu, NK_KEY_TEXT_END, nk_false);
        assert(menu->activeWidget == last);
        nk_input_begin(ctx);
        nk_input_motion(ctx, 0, 0);
        nk_input_end(ctx);
        nk_console_free(menu);
    }

    // nk_console_context_menu()
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* first = nk_console_button(nav, "First");
        nk_console* item = nk_console_button(nav, "Item");
        int renamed = 0;

        // The context menu is created on the first call, and isn't one of the widget's children.
        assert(item->context_menu == NULL);
        nk_console* menu = nk_console_context_menu(item);
        assert(menu != NULL);
        assert(item->context_menu == menu);
        assert(nk_console_context_menu(item) == menu);
        assert(menu->type == NK_CONSOLE_CONTEXT_MENU);
        assert(item->children == NULL);
        assert(nk_console_context_menu_get_target(menu) == item);
        assert(nk_console_context_menu_get_target(item) == NULL);

        // A context menu without actions doesn't open.
        nk_console_set_active_widget(item);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
        assert(nk_console_active_parent(nav) == nav);

        nk_console* rename = nk_console_button_onclick_handler(menu, "Rename", &test_context_menu_closed, &renamed, NULL);
        nk_console* delete_action = nk_console_button_onclick(menu, "Delete", &test_context_menu_delete);
        assert(nk_console_context_menu_get_target(rename) == item);

        // A widget without a context menu ignores the key.
        nk_console_set_active_widget(first);
        test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == first);

        // The key opens the focused widget's context menu, focusing its first action.
        nk_console_set_active_widget(item);
        test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
        assert(nk_console_active_parent(nav) == menu);
        assert(menu->activeWidget == rename);

        // Back closes the menu and returns focus to the widget.
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == item);

        // Choosing an action closes the menu and triggers it.
        test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
        assert(nk_console_active_parent(nav) == menu);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(renamed == 1);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == item);

        // Reopening focuses the first action again.
        test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
        assert(nk_console_active_parent(nav) == menu);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(menu->activeWidget == delete_action);
        nk_console_navigate_back(menu);
        assert(nk_console_active_parent(nav) == nav);
        assert(nk_console_context_menu_open(item) == nk_true);
        assert(menu->activeWidget == rename);
        nk_console_navigate_back(menu);

        // Right-clicking outside of the widget doesn't open its context menu.
        test_mouse_frame(nav, 150, 700, nk_false);
        test_right_click(nav, 150, 700);
        assert(nk_console_active_parent(nav) == nav);

        // Right-clicking the widget focuses it and opens its context menu, even when the focus moved away from the mouse.
        int item_y = 0;
        for (int y = 30; y < 200 && item_y == 0; y += 5) {
            nk_console_set_active_widget(first);
            test_mouse_frame(nav, 150, y, nk_false);
            item_y = nav->activeWidget == item ? y + 5 : 0;
        }
        assert(item_y != 0);
        test_mouse_frame(nav, 150, item_y, nk_false);
        nk_console_set_active_widget(first);
        test_right_click(nav, 150, item_y);
        assert(nk_console_active_parent(nav) == menu);

        // An action may delete the widget once rendering is done, which frees the menu along with it.
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(menu->activeWidget == delete_action);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(nk_console_active_parent(nav) == nav);
        assert(cvector_size(nav->children) == 1);
        assert(nav->activeWidget == first);
        test_render_frame(nav, NULL, NK_KEY_NONE);

        // Freeing a widget while its context menu is open switches back to the widget's parent.
        nk_console* other = nk_console_button(nav, "Other");
        nk_console* other_menu = nk_console_context_menu(other);
        nk_console_button(other_menu, "Copy");
        nk_console_set_active_widget(other);
        assert(nk_console_context_menu_open(other) == nk_true);
        assert(nk_console_active_parent(nav) == other_menu);
        nk_console_free(other);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == first);

        // Freeing an open context menu directly switches back to the widget's parent, and detaches it.
        nk_console* direct = nk_console_button(nav, "Direct");
        nk_console* direct_menu = nk_console_context_menu(direct);
        nk_console_button(direct_menu, "Copy");
        assert(nk_console_context_menu_open(direct) == nk_true);
        nk_console_free(direct_menu);
        assert(direct->context_menu == NULL);
        assert(nk_console_active_parent(nav) == nav);
        test_render_frame(nav, NULL, NK_KEY_NONE);

        // Within a row, Back returns focus to the row, which keeps the widget as its active child.
        nk_console* row = nk_console_row_begin(nav);
        nk_console_button(row, "Left");
        nk_console* right = nk_console_button(row, "Right");
        nk_console_row_end(row);
        nk_console_button(nk_console_context_menu(right), "Copy");
        nk_console_set_active_widget(row);
        ((nk_console_row_data*)row->data)->activeChild = 1;
        test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
        assert(nk_console_active_parent(nav) == right->context_menu);
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == row);
        assert(((nk_console_row_data*)row->data)->activeChild == 1);

        // Opening the menu of a widget that isn't focused returns to that widget too.
        ((nk_console_row_data*)row->data)->activeChild = 0;
        nk_console_context_menu_open(right);
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(nk_console_get_focused(nav) == right);

        // A tab's menu returns to the tabs, whether it's left or freed.
        nk_console* tabs = nk_console_tabs(nav);
        nk_console* tab = nk_console_tab(tabs, "Tab");
        nk_console_button(nk_console_context_menu(tab), "Close");
        nk_console_context_menu_open(tab);
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(nk_console_active_parent(nav) == nav);
        assert(nk_console_get_focused(nav) == tab);
        nk_console_context_menu_open(tab);
        nk_console_free(tab->context_menu);
        assert(nk_console_active_parent(nav) == nav);
        nk_console_free(tabs);

        // Disabled widgets don't open their context menu.
        nk_console_set_disabled(right, nk_true);
        assert(nk_console_context_menu_check(right) == nk_false);

        // Expanding a tree within the menu isn't an action, so the menu stays open.
        nk_console* holder = nk_console_button(nav, "Holder");
        nk_console* holder_menu = nk_console_context_menu(holder);
        nk_console* tree = nk_console_tree(holder_menu, "More", nk_false);
        nk_console_button(tree, "Nested");
        nk_console_set_active_widget(holder);
        assert(nk_console_context_menu_open(holder) == nk_true);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(nk_console_tree_expanded(tree));
        assert(nk_console_active_parent(nav) == holder_menu);
        nk_console_navigate_back(holder_menu);

        // List views handle their own input, but still open their context menu.
        nk_console* list = nk_console_list_view(nav, "context_list", 3, 5, &list_view_get_label);
        nk_console_button(nk_console_context_menu(list), "Copy");
        nk_console_set_active_widget(list);
        test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
        assert(nk_console_active_parent(nav) == list->context_menu);
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(nav->activeWidget == list);

        // Buttons within a row of the menu are actions too.
        nk_console* menu_row = nk_console_row_begin(nk_console_context_menu(first));
        nk_console_button(menu_row, "Cut");
        nk_console_button(menu_row, "Paste");
        nk_console_row_end(menu_row);
        nk_console_set_active_widget(first);
        test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
        assert(nk_console_active_parent(nav) == first->context_menu);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == first);

        // A Back button within the row closes the menu too.
        nk_console* menu_back = nk_console_button_onclick(menu_row, "Back", &nk_console_button_back);
        nk_console_button_back(menu_back, NULL);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == first);
        nk_console_context_menu_open(first);
        nk_console_button_back(menu_back, NULL);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == first);

        // Right-clicking another window on top leaves the focused window's menu closed.
        nk_console* window = nk_console_window(nav, "Top", nk_rect(100, 100, 150, 150), NK_WINDOW_BORDER);
        nk_console* window_button = nk_console_button(window, "In Window");
        nk_console_button(nk_console_context_menu(window_button), "Copy");
        test_mouse_frame(nav, 150, 700, nk_false);
        nk_console_window_focus(nav);
        test_mouse_frame(nav, 150, 700, nk_false);
        nk_console_set_active_widget(first);
        nk_input_begin(ctx);
        nk_input_motion(ctx, 150, 200);
        nk_input_end(ctx);
        test_right_click(nav, 150, 200);
        assert(nk_console_focused_window(nav) == nav);
        assert(nk_console_active_parent(nav) == nav);

        // Each window has its own menus.
        nk_console_window_focus(window);
        test_mouse_frame(nav, 150, 700, nk_false);
        test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
        assert(nk_console_active_parent(window) == window_button->context_menu);
        assert(nk_console_active_parent(nav) == nav);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(nk_console_active_parent(window) == window);

        nk_console_free(nav);
    }

    // NK_CONSOLE_EVENT_CONTEXT_MENU
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console* item = nk_console_button(nav, "Item");
        int built = 0;
        nk_console_add_event_handler(item, NK_CONSOLE_EVENT_CONTEXT_MENU, &test_context_menu_build, &built, NULL);
        test_mouse_frame(nav, 0, 0, nk_false);

        // The event may create the menu, and rebuild it each time.
        for (int i = 1; i <= 2; i++) {
            test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
            assert(built == i);
            assert(nk_console_active_parent(nav) == item->context_menu);
            assert(cvector_size(item->context_menu->children) == 2);
            assert(item->context_menu->activeWidget == item->context_menu->children[1]);
            test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
            assert(nav->activeWidget == item);
        }

        // Opening the menu from code doesn't trigger the event.
        assert(nk_console_context_menu_open(item) == nk_true);
        assert(built == 2);
        nk_console_navigate_back(item->context_menu);

        // The event is triggered without a menu too, for the focused widget of a row before the row itself.
        nk_console* row = nk_console_row_begin(nav);
        nk_console* left = nk_console_button(row, "Left");
        nk_console* right = nk_console_button(row, "Right");
        nk_console_row_end(row);
        int row_count = 0;
        int right_count = 0;
        nk_console_add_event_handler(row, NK_CONSOLE_EVENT_CONTEXT_MENU, &test_event_counter, &row_count, NULL);
        nk_console_add_event_handler(right, NK_CONSOLE_EVENT_CONTEXT_MENU, &test_event_counter, &right_count, NULL);
        nk_console_set_active_widget(right);
        test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
        assert(right_count == 1 && row_count == 0);
        nk_console_set_active_widget(left);
        test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
        assert(right_count == 1 && row_count == 1);
        assert(nk_console_active_parent(nav) == nav);

        // Right-clicking within the row picks the widget under the mouse.
        int row_y = 0;
        for (int y = 30; y < 200 && row_y == 0; y += 5) {
            nk_console_set_active_widget(item);
            test_mouse_frame(nav, 220, y, nk_false);
            row_y = nav->activeWidget == row ? y + 5 : 0;
        }
        assert(row_y != 0);
        test_mouse_frame(nav, 220, row_y, nk_false);
        nk_console_set_active_widget(item);
        test_right_click(nav, 220, row_y);
        assert(right_count == 2 && row_count == 1);
        assert(nk_console_get_focused(nav) == right);
        test_mouse_frame(nav, 80, row_y, nk_false);
        test_right_click(nav, 80, row_y);
        assert(right_count == 2 && row_count == 2);

        // The event may free the widget, or what it's in, and then its menu doesn't open.
        nk_console_button(nk_console_context_menu(left), "Copy");
        nk_console_add_event(left, NK_CONSOLE_EVENT_CONTEXT_MENU, &test_context_menu_free_parent);
        test_right_click(nav, 80, row_y);
        assert(nk_console_active_parent(nav) == nav);
        assert(cvector_size(nav->children) == 1);
        nk_console* freed = nk_console_button(nav, "Freed");
        nk_console_button(nk_console_context_menu(freed), "Copy");
        nk_console_add_event(freed, NK_CONSOLE_EVENT_CONTEXT_MENU, &test_free_self);
        nk_console_set_active_widget(freed);
        test_mouse_frame(nav, 0, 0, nk_false);
        test_tap_key(nav, NK_CONSOLE_KEY_CONTEXT_MENU, nk_false);
        assert(nk_console_active_parent(nav) == nav);
        assert(nav->activeWidget == item);

        // Right-clicking a list view selects the item under the mouse.
        nk_console_free(item);
        nk_console* list = nk_console_list_view(nav, "right_click_list", 3, 5, &list_view_get_label);
        nk_console_button(nk_console_context_menu(list), "Copy");
        nk_console_list_view_data* list_data = (nk_console_list_view_data*)list->data;
        int list_y = 0;
        for (int y = 30; y < 300 && list_y == 0; y += 5) {
            test_mouse_frame(nav, 100, y, nk_false);
            list_y = list_data->selected == 1 ? y + 5 : 0;
        }
        assert(list_y != 0);
        test_mouse_frame(nav, 100, list_y, nk_false);
        assert(list_data->selected == 1);
        list_data->selected = 0;
        test_right_click(nav, 100, list_y);
        assert(list_data->selected == 1);
        assert(nk_console_active_parent(nav) == list->context_menu);

        test_mouse_frame(nav, 0, 0, nk_false);
        nk_console_free(nav);
    }

    // Hovering a row picks the widget under the mouse, even when the window is scrolled.
    {
        nk_console* nav = nk_console_init(ctx);
        for (int i = 0; i < 40; i++) {
            nk_console_button(nav, "Filler");
        }
        nk_console* row = nk_console_row_begin(nav);
        nk_console* left = nk_console_button(row, "Left");
        nk_console* right = nk_console_button(row, "Right");
        nk_console_row_end(row);
        test_mouse_frame(nav, 0, 0, nk_false);

        // Focus the row with the keyboard to scroll it into view.
        nk_console_set_active_widget(nav->children[39]);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        test_mouse_frame(nav, 0, 0, nk_false);
        assert(nk_console_get_focused(nav) == left);

        int row_y = 0;
        for (int y = 795; y > 30 && row_y == 0; y -= 5) {
            nk_console_set_active_widget(nav->children[0]);
            test_mouse_frame(nav, 220, y, nk_false);
            row_y = nav->activeWidget == row ? y : 0;
        }
        assert(row_y != 0);
        assert(nk_console_get_focused(nav) == right);
        test_mouse_frame(nav, 80, row_y, nk_false);
        assert(nk_console_get_focused(nav) == left);

        test_mouse_frame(nav, 0, 0, nk_false);
        nk_console_free(nav);
    }

    // Right-clicking a button in an action bar opens its context menu, rather than one scrolled behind the bar.
    {
        nk_console* nav = nk_console_init(ctx);
        for (int i = 0; i < 80; i++) {
            nk_console_button(nk_console_context_menu(nk_console_button(nav, "Content")), "Copy");
        }
        nk_console* bar = nk_console_action_bar(nav);
        nk_console_button(bar, "Save");
        nk_console* cancel = nk_console_button(bar, "Cancel");
        nk_console_button(nk_console_context_menu(cancel), "Help");
        test_mouse_frame(nav, 0, 0, nk_false);
        test_mouse_frame(nav, 220, 780, nk_false);
        assert(nav->activeWidget == bar);
        nk_console_set_active_widget(nav->children[0]);
        test_right_click(nav, 220, 780);
        assert(nk_console_active_parent(nav) == cancel->context_menu);
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(nk_console_get_focused(nav) == cancel);

        // A button without a menu doesn't open one either.
        test_mouse_frame(nav, 80, 780, nk_false);
        test_right_click(nav, 80, 780);
        assert(nk_console_active_parent(nav) == nav);
        test_mouse_frame(nav, 0, 0, nk_false);
        nk_console_free(nav);
    }

    // nk_console_window()
    {
        nk_console* nav = nk_console_init(ctx);
        nk_console_top_data* nav_data = (nk_console_top_data*)nav->data;
        int clicks = 0;
        int main_clicks = 0;
        int destroyed = 0;
        nk_console* open = nk_console_button_onclick_handler(nav, "Open", &test_window_open, &clicks, NULL);
        nk_console* main_button = nk_console_button_onclick_handler(nav, "Main", &test_event_counter, &main_clicks, NULL);
        nk_console_set_user_data(nav, &clicks);
        assert(strcmp(nk_console_widget_type_name(NK_CONSOLE_WINDOW), "window") == 0);
        assert(nk_console_focused_window(nav) == nav);
        test_render_frame(nav, NULL, NK_KEY_NONE);

        // Opening a window from an event focuses it, without the same input also acting on it.
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(cvector_size(nav_data->windows) == 1);
        nk_console* window = nav_data->windows[0];
        assert(window->type == NK_CONSOLE_WINDOW);
        assert(nk_console_focused_window(nav) == window);
        assert(clicks == 0);

        // Only unfocused titles are dimmed, unless the style already tells them apart.
        struct nk_style_window_header header = ctx->style.window.header;
        header.label_normal = header.label_active;
        nk_console_window_header_style(window, &header);
        assert(nk_color_u32(header.label_active) == nk_color_u32(ctx->style.window.header.label_active));
        nk_console_window_header_style(nav, &header);
        assert(nk_color_u32(header.label_active) != nk_color_u32(ctx->style.window.header.label_active));
        header.label_active = nk_rgb(1, 2, 3);
        header.label_normal = nk_rgb(4, 5, 6);
        nk_console_window_header_style(nav, &header);
        assert(nk_color_u32(header.label_active) == nk_color_u32(nk_rgb(4, 5, 6)));

        // Widgets belong to their window, while the user data and gamepads are shared.
        assert(nk_console_get_top(window->children[0]) == window);
        assert(nk_console_user_data(window->children[0]) == &clicks);
        assert(nk_console_get_gamepads(window) == nk_console_get_gamepads(nav));

        // Only the focused window receives input.
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(clicks == 1);
        assert(cvector_size(nav_data->windows) == 1);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(window->activeWidget == window->children[1]);
        assert(nav->activeWidget == open);
        assert(nk_console_is_active_widget(window->children[1]));
        assert(!nk_console_is_active_widget(open));

        // LB/RB switch between the windows, wrapping around.
        test_tap_key(nav, NK_KEY_DOWN, nk_true);
        assert(nk_console_focused_window(window) == nav);
        assert(nk_console_is_active_widget(open));
        assert(nav->activeWidget == open);
        test_tap_key(nav, NK_KEY_DOWN, nk_false);
        assert(nav->activeWidget == main_button);
        assert(window->activeWidget == window->children[1]);
        test_tap_key(nav, NK_KEY_UP, nk_true);
        assert(nk_console_focused_window(nav) == window);
        assert(nav->activeWidget == main_button);
        assert(window->activeWidget == window->children[1]);

        // Ctrl+Tab/Ctrl+Shift+Tab do too, but Tab alone doesn't.
        test_tap_ctrl_tab(nav, nk_false);
        assert(nk_console_focused_window(nav) == nav);
        test_tap_ctrl_tab(nav, nk_true);
        assert(nk_console_focused_window(nav) == window);
        test_tap_key(nav, NK_KEY_TAB, nk_false);
        assert(nk_console_focused_window(nav) == window);

        // The order follows the direction, and a window without anything to select can still be left.
        nk_console* empty = nk_console_window(nav, "Empty", nk_rect(0, 0, 100, 100), NK_WINDOW_TITLE);
        nk_console_label(empty, "Label");
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_KEY_DOWN, nk_true);
        assert(nk_console_focused_window(nav) == nav);
        test_tap_ctrl_tab(nav, nk_true);
        assert(nk_console_focused_window(nav) == empty);
        test_tap_key(nav, NK_KEY_UP, nk_true);
        assert(nk_console_focused_window(nav) == window);

        // Within tabs, LB/RB switch tabs, unless there's no other tab to switch to.
        nk_console* window_tabs = nk_console_tabs(empty);
        nk_console_button(nk_console_tab(window_tabs, "A"), "A");
        nk_console* tab_b = nk_console_tab(window_tabs, "B");
        nk_console_button(tab_b, "B");
        nk_console_set_active_widget(window_tabs);
        nk_console_window_focus(empty);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_KEY_DOWN, nk_true);
        assert(nk_console_focused_window(nav) == empty);
        assert(nk_console_tabs_selected_index(window_tabs) == 1);
        test_tap_key(nav, NK_KEY_UP, nk_true);
        assert(nk_console_tabs_selected_index(window_tabs) == 0);
        test_tap_ctrl_tab(nav, nk_false);
        assert(nk_console_focused_window(nav) == empty);
        assert(nk_console_tabs_selected_index(window_tabs) == 1);
        test_tap_ctrl_tab(nav, nk_true);
        assert(nk_console_tabs_selected_index(window_tabs) == 0);
        nk_console_set_disabled(tab_b, nk_true);
        test_tap_key(nav, NK_KEY_UP, nk_true);
        assert(nk_console_focused_window(nav) == window);

        // Past the last or first tab, both move on to the next or previous window, keeping the selected tab.
        nk_console_set_disabled(tab_b, nk_false);
        for (int i = 0; i < 2; i++) {
            nk_console_tabs_set_selected_index(window_tabs, 1);
            nk_console_window_focus(empty);
            test_render_frame(nav, NULL, NK_KEY_NONE);
            i == 0 ? test_tap_key(nav, NK_KEY_DOWN, nk_true) : test_tap_ctrl_tab(nav, nk_false);
            assert(nk_console_focused_window(nav) == nav);
            assert(nk_console_tabs_selected_index(window_tabs) == 1);

            nk_console_tabs_set_selected_index(window_tabs, 0);
            nk_console_window_focus(empty);
            test_render_frame(nav, NULL, NK_KEY_NONE);
            i == 0 ? test_tap_key(nav, NK_KEY_UP, nk_true) : test_tap_ctrl_tab(nav, nk_true);
            assert(nk_console_focused_window(nav) == window);
            assert(nk_console_tabs_selected_index(window_tabs) == 0);
        }

        // Text views keep LB/RB too, while Ctrl+Tab switches windows.
        nk_console* text = nk_console_text_view(empty, "One\nTwo\nThree\nFour\nFive\nSix", 2);
        nk_console_window_set_bounds(empty, nk_rect(0, 0, 200, 300));
        nk_console_set_active_widget(text);
        nk_console_window_focus(empty);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_KEY_DOWN, nk_true);
        assert(nk_console_focused_window(nav) == empty);

        // Paging past the end stays in the text view.
        nk_console_text_view_data* text_data = (nk_console_text_view_data*)text->data;
        for (int i = 0; i < 8; i++) {
            test_tap_key(nav, NK_KEY_DOWN, nk_true);
        }
        assert(text_data->scroll_y > 0 && text_data->scroll_y == text_data->max_scroll);
        assert(nk_console_focused_window(nav) == empty);
        test_tap_ctrl_tab(nav, nk_true);
        assert(nk_console_focused_window(nav) == window);

        // List views page with LB/RB, and Ctrl+Tab switches windows.
        nk_console* list = nk_console_list_view(empty, "List", 2, 5, list_view_get_label);
        nk_console_set_active_widget(list);
        nk_console_window_focus(empty);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_KEY_DOWN, nk_true);
        assert(nk_console_focused_window(nav) == empty);
        assert(nk_console_list_view_selected(list) == 2);
        test_tap_ctrl_tab(nav, nk_true);
        assert(nk_console_focused_window(nav) == window);
        assert(nk_console_list_view_selected(list) == 2);
        nk_console_free(empty);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(nk_console_focused_window(nav) == window);

    #ifndef NK_CONSOLE_NO_GAMEPAD
        // The gamepad switches windows too.
        nk_console_set_gamepads(nav, &gamepads);
        nk_bool available = gamepads.gamepads[0].available;
        gamepads.gamepads[0].available = nk_true;
        for (int i = 0; i < 2; i++) {
            enum nk_gamepad_button button = i == 0 ? NK_GAMEPAD_BUTTON_RB : NK_GAMEPAD_BUTTON_LB;
            for (int down = 1; down >= 0; down--) {
                nk_gamepad_update(&gamepads);
                nk_gamepad_button(&gamepads, 0, button, down);
                test_render_frame(nav, NULL, NK_KEY_NONE);
            }
            assert(nk_console_focused_window(nav) == (i == 0 ? nav : window));
        }
        nk_gamepad_update(&gamepads);
        gamepads.gamepads[0].available = available;
        nk_console_set_gamepads(nav, NULL);
    #endif

        // Messages show in the window they're from.
        nk_console_show_message(window->children[0], "Window message");
        assert(cvector_size(((nk_console_top_data*)window->data)->messages) == 1);
        assert(cvector_size(nav_data->messages) == 0);

        // A window can close itself from an event, returning focus.
        nk_console_add_event_handler(window, NK_CONSOLE_EVENT_DESTROYED, &test_event_counter, &destroyed, NULL);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(destroyed == 1);
        assert(cvector_size(nav_data->windows) == 0);
        assert(nk_console_focused_window(nav) == nav);
        assert(main_clicks == 0);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(main_clicks == 1);

        // Clicking focuses the window under the mouse, and the main window stays behind the others.
        test_window_open(open, &clicks);
        window = nav_data->windows[0];
        clicks = 0;
        test_render_frame(nav, NULL, NK_KEY_NONE);
        struct nk_window* nk_win = nk_console_window_find(window);
        assert(nk_win != NULL);
        assert(ctx->end == nk_win);
        test_click(nav, 20, 790);
        assert(nk_console_focused_window(nav) == nav);
        assert(ctx->end == nk_win);
        test_click(nav, 150, 345);
        assert(nk_console_focused_window(nav) == window);
        assert(clicks == 1);

        // Moving the mouse over a window leaves the widgets below it alone.
        for (int i = 0; i < 20; i++) {
            nk_console_label(nav, "Label")->selectable = nk_true;
        }
        nk_console_window_focus(nav);
        test_mouse_frame(nav, 150, 100, nk_false);
        nk_console* before = nav->activeWidget;
        test_mouse_frame(nav, 150, 400, nk_false);
        test_mouse_frame(nav, 151, 401, nk_false);
        assert(nav->activeWidget == before);

        // Back returns from a window's submenu first, and then closes it.
        nk_console_window_focus(window);
        nk_console* submenu = nk_console_button(window, "Submenu");
        nk_console_button(submenu, "Item");
        nk_console_set_active_parent(submenu);
        assert(nk_console_active_parent(window) == submenu);
        assert(nk_console_active_parent(nav) == nav);
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(nk_console_active_parent(window) == window);
        assert(cvector_size(nav_data->windows) == 1);
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(cvector_size(nav_data->windows) == 0);

        // Without NK_WINDOW_CLOSABLE, Back leaves the window open. Windows can share a title.
        nk_console* first = nk_console_window(nav, "Same", nk_rect(0, 0, 100, 100), NK_WINDOW_TITLE);
        nk_console* second = nk_console_window(first, "Same", nk_rect(100, 0, 100, 100), NK_WINDOW_TITLE | NK_WINDOW_MOVABLE);
        nk_console* first_button = nk_console_button(first, "First");
        nk_console_button(second, "Second");
        test_render_frame(nav, NULL, NK_KEY_NONE);
        test_tap_key(nav, NK_CONSOLE_KEY_BACK, nk_false);
        assert(cvector_size(nav_data->windows) == 2);

        // Windows can be moved.
        nk_console_window_set_bounds(second, nk_rect(150, 10, 120, 110));
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(nk_console_window_find(second)->bounds.x == 150.0f);

        // Styles are inherited from the main console.
        struct nk_style style = ctx->style;
        nk_console_set_style(nav, &style);
        assert(nk_console_get_style(first_button) == &style);
        nk_console_set_style(nav, NULL);

        // A hidden window is skipped, and gives up its focus.
        assert(nk_console_focused_window(nav) == second);
        second->visible = nk_false;
        test_render_frame(nav, NULL, NK_KEY_NONE);
        assert(nk_console_focused_window(nav) == nav);
        test_tap_key(nav, NK_KEY_DOWN, nk_true);
        assert(nk_console_focused_window(nav) == first);
        test_tap_key(nav, NK_KEY_DOWN, nk_true);
        assert(nk_console_focused_window(nav) == nav);
        second->visible = nk_true;

        // Freeing the windows directly gives the main window its input back.
        nk_console_window_focus(second);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_free(first);
        nk_console_free(second);
        test_render_frame(nav, NULL, NK_KEY_NONE);
        nk_console_set_active_widget(main_button);
        test_tap_key(nav, NK_KEY_ENTER, nk_false);
        assert(main_clicks == 2);

        // Windows are also rendered with nk_console_render() and nk_console_render_windows().
        test_window_open(open, &clicks);
        clicks = 0;
        for (int i = 0; i < 2; i++) {
            nk_input_begin(ctx);
            nk_input_key(ctx, NK_KEY_ENTER, i == 0);
            nk_input_end(ctx);
            if (nk_begin(ctx, "own_window", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE)) {
                nk_console_render(nav);
            }
            nk_end(ctx);
            nk_console_render_windows(nav);
            test_end_frame(ctx);
        }
        assert(clicks == 1);

        // Freeing the console frees its windows.
        nk_console_free(nav);
    }

    // Unload
    nk_console_free(console);
    #ifndef NK_CONSOLE_NO_GAMEPAD
    nk_gamepad_free(&gamepads);
    #endif
    pntr_unload_image(image_value);
    pntr_unload_nuklear(ctx);
    pntr_unload_image(screen);
    pntr_unload_font(font);

    printf("nuklear_console_test: Tests passed.\n");

    return 0;
}
