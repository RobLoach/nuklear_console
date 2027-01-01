# nuklear_console

Console-like user interface for [Nuklear](https://github.com/Immediate-Mode-UI/Nuklear) with [gamepad](https://github.com/robloach/nuklear_gamepad), keyboard, and mouse support.

![nuklear_console_demo Screenshot](demo/common/nuklear_console_demo.gif)

## Usage

``` c
#define NK_IMPLEMENTATION
#include "nuklear.h"

// Gamepad support https://github.com/robloach/nuklear_gamepad
#define NK_GAMEPAD_IMPLEMENTATION
#include "nuklear_gamepad.h"

#define NK_CONSOLE_IMPLEMENTATION
#include "nuklear_console.h"

int main() {
    // Set up the console within the Nuklear context
    nk_console* console = nk_console_init(ctx);

    // Add some widgets
    nk_console_button(console, "New Game");
    nk_console* options = nk_console_button(console, "Options");
    {
        nk_console_button(options, "Some cool option!");
        nk_console_button(options, "Option #2");
        nk_console_button_onclick(options, "Back", &nk_console_button_back);
    }
    nk_console_button(console, "Load Game");
    nk_console_button(console, "Save Game");

    // Render the console in a window
    nk_console_render_window(console, "nuklear_console", nk_rect(0, 0, 400, 300), NK_WINDOW_SCROLL_AUTO_HIDE | NK_WINDOW_TITLE);

    // Clean it up
    nk_console_free(console);

    return 0;
}
```

## Widgets

Buttons, Charts, Checkboxes, Color Select, Comboboxes, Context Menus, Date and Time Pickers, Files, Directories, Input (Gamepad, Keyboard, Mouse), Key/Value, Labels, Properties, Sliders, Knobs, Radio Options, Images, Rows, Spacing, Tabs, TextEdit, Text View, Tree, Rule Horizontal, List View, Messages, Progress Bars, Themes, Windows.

Labels, tooltips and combobox items are copied, so you can free or reuse the strings afterwards. To display a string that changes in place, use `nk_console_set_label_static()`.

### Context Menus

`nk_console_context_menu()` attaches a list of actions to any widget. It opens when the user presses Y on the gamepad or F10 on the keyboard while the widget is focused, or right-clicks it. Choosing an action closes the menu and triggers it, while Back returns to the widget.

``` c
nk_console* menu = nk_console_context_menu(widget);
nk_console_button_onclick(menu, "Rename", &on_rename);
nk_console_button_onclick(menu, "Delete", &on_delete);
```

Use `nk_console_context_menu_get_target(action)` within a callback to get the widget the menu was opened from.

`NK_CONSOLE_EVENT_CONTEXT_MENU` is triggered on the widget right before its menu opens, to update the actions, or add them once they're needed:

``` c
void on_context_menu(nk_console* widget, void* user_data) {
    nk_console* menu = nk_console_context_menu(widget);
    nk_console_free_children(menu);
    nk_console_button_onclick(menu, "Paste", &on_paste)->disabled = !can_paste();
    nk_console_button_onclick(menu, "Delete", &on_delete);
}

nk_console_add_event(widget, NK_CONSOLE_EVENT_CONTEXT_MENU, &on_context_menu);
```

### Windows

`nk_console_window()` opens another window on top of the main one. Add widgets to it like any other parent. `nk_console_render_window()` renders every window, and you can create or close them at any time.

``` c
void close_popup(nk_console* button, void* user_data) {
    nk_console_window_close(button);
}

void open_popup(nk_console* button, void* user_data) {
    nk_console* popup = nk_console_window(button, "Popup", nk_rect(50, 50, 200, 150), NK_WINDOW_TITLE | NK_WINDOW_BORDER | NK_WINDOW_CLOSABLE);
    nk_console_label(popup, "Hello!");
    nk_console_button_onclick(popup, "Close", &close_popup);
}

nk_console_button_onclick(console, "Open Popup", &open_popup);
```

Each window has its own menus and messages, and only the focused one receives input. Switch between them with LB/RB, Ctrl+Tab/Ctrl+Shift+Tab, or the mouse. Within tabs, these switch tabs first, moving on to the next window after the last tab. Within list views, LB/RB page through the list. Going back from the top menu of an `NK_WINDOW_CLOSABLE` window closes it.

When using `nk_begin()` with `nk_console_render()`, call `nk_console_render_windows()` after `nk_end()`.

### Themes

`nk_console_theme()` adds a combobox that applies [Base16 and Base24](https://github.com/tinted-theming/home) color schemes through [nuklear_tinted](https://github.com/RobLoach/nuklear_tinted). Include `nuklear_tinted.h` before `nuklear_console.h` to use it. Without nuklear_tinted, it adds nothing and returns `NULL`. With CMake, `NUKLEAR_CONSOLE_TINTED=ON` fetches nuklear_tinted.

``` c
#define NK_TINTED_IMPLEMENTATION
#include "nuklear_tinted.h"
#define TINTED_IMPLEMENTATION
#include "base16-dracula.h"
#include "base16-catppuccin-latte.h"

#define NK_CONSOLE_IMPLEMENTATION
#include "nuklear_console.h"

// A NULL scheme applies Nuklear's default style.
static const tinted_scheme* const schemes[] = {&base16_dracula, &base16_catppuccin_latte, NULL};
static int theme = 0;
nk_console_theme(console, "Theme", schemes, 3, &theme);
```

`nk_console_theme_tinted8()` does the same for Tinted8 schemes, applying their own UI colors.

## Controls

| Action | Keyboard | Gamepad |
| --- | --- | --- |
| Previous / next widget | Up / Down | D-Pad Up / Down, Left Stick |
| Change a value, or move within a row | Left / Right | D-Pad Left / Right, Left Stick |
| Move by 5 widgets | Page Up / Page Down, Shift+Up / Shift+Down | LB / RB |
| First / last widget | Home / End | |
| Switch tabs or windows | Ctrl+Tab / Ctrl+Shift+Tab, Shift+Down / Shift+Up | RB / LB |
| Select | Enter | A |
| Back | Escape | B |
| Open a context menu | F10, right-click | Y |

Movement skips disabled and hidden widgets. LB/RB (Shift+Up/Shift+Down) only move by 5 widgets when there are no tabs or other windows to switch to. A focused List View, Text View or text edit keeps Home/End/Page Up/Page Down to itself. Call `nk_console_set_wrap(console, nk_true)` to have Up on the first widget move to the last, and Down on the last move to the first.

## API

See the [API Reference](https://github.com/RobLoach/nuklear_console/wiki) for how to use nuklear_console in your application.

``` c
// Console
nk_console* nk_console_init(struct nk_context* context);
void nk_console_free(nk_console* console);
void nk_console_free_children(nk_console* console);
void nk_console_render(nk_console* console);
struct nk_rect nk_console_render_window(nk_console* console, const char* title, struct nk_rect bounds, nk_uint flags);
void nk_console_render_windows(nk_console* console);

// Widgets
nk_console* nk_console_button(nk_console* parent, const char* text);
nk_console* nk_console_button_onclick(nk_console* parent, const char* text, nk_console_event onclick);
nk_console* nk_console_button_onclick_handler(nk_console* parent, const char* text, nk_console_event callback, void* data, nk_console_event destructor);
nk_console* nk_console_chart(nk_console* parent, const char* label, enum nk_chart_type type, const float* values, int count, float min_value, float max_value);
nk_console* nk_console_checkbox(nk_console* parent, const char* text, nk_bool* active);
nk_console* nk_console_color(nk_console* parent, const char* label, struct nk_colorf* color, enum nk_color_format format);
nk_console* nk_console_combobox(nk_console* parent, const char* label, const char* items_separated_by_separator, int separator, int* selected);
nk_console* nk_console_context_menu(nk_console* widget);
nk_console* nk_console_date(nk_console* parent, const char* label, int* year, int* month, int* day);
nk_console* nk_console_dir(nk_console* parent, const char* label, char* dir_buffer, int dir_buffer_size);
nk_console* nk_console_dir_action(nk_console* parent, const char* label, char* dir_buffer, int dir_buffer_size);
nk_console* nk_console_file(nk_console* parent, const char* label, char* file_path_buffer, int file_path_buffer_size);
nk_console* nk_console_file_action(nk_console* parent, const char* label, char* file_path_buffer, int file_path_buffer_size);
nk_console* nk_console_file_add_entry(nk_console* parent, const char* path, nk_bool is_directory);
nk_console* nk_console_image(nk_console* parent, struct nk_image image);
nk_console* nk_console_image_color(nk_console* parent, struct nk_image image, struct nk_color color);
nk_console* nk_console_input(nk_console* parent, const char* label, int gamepad_number, int* out_gamepad_number, enum nk_gamepad_button* out_gamepad_button, nk_rune* out_key, enum nk_buttons* out_mouse_button);
nk_console* nk_console_input_gamepad(nk_console* parent, const char* label, int gamepad_number, int* out_gamepad_number, enum nk_gamepad_button* out_gamepad_button);
nk_console* nk_console_input_key(nk_console* parent, const char* label, nk_rune* out_key);
nk_console* nk_console_input_mouse(nk_console* parent, const char* label, enum nk_buttons* out_mouse_button);
nk_console* nk_console_key_value(nk_console* parent, const char* key, const char* value);
void nk_console_key_value_set_key(nk_console* widget, const char* key);
void nk_console_key_value_set_value(nk_console* widget, const char* value);
nk_console* nk_console_knob_int(nk_console* parent, const char* label, int min, int* val, int max, int step, float inc_per_pixel);
nk_console* nk_console_knob_float(nk_console* parent, const char* label, float min, float* val, float max, float step, float inc_per_pixel);
nk_console* nk_console_label(nk_console* parent, const char* text);
nk_console* nk_console_list_view(nk_console* parent, const char* id, int rows_visible, nk_uint item_count, nk_console_list_view_get_label get_label_callback);
nk_console* nk_console_progress(nk_console* parent, const char* text, nk_size* current, nk_size max);
nk_console* nk_console_property_int(nk_console* parent, const char* label, int min, int* val, int max, int step, float inc_per_pixel);
nk_console* nk_console_property_float(nk_console* parent, const char* label, float min, float* val, float max, float step, float inc_per_pixel);
nk_console* nk_console_radio(nk_console* parent, const char* label, int* selected);
nk_console* nk_console_row_begin(nk_console* parent);
void nk_console_row_end(nk_console* row);
nk_console* nk_console_rule_horizontal(nk_console* parent, struct nk_color color, nk_bool rounding);
void nk_console_show_message(nk_console* console, const char* text);
nk_console* nk_console_slider_int(nk_console* parent, const char* label, int min, int* val, int max, int step);
nk_console* nk_console_slider_float(nk_console* parent, const char* label, float min, float* val, float max, float step);
nk_console* nk_console_spacing(nk_console* parent, int cols);
nk_console* nk_console_tabs(nk_console* parent);
nk_console* nk_console_tab(nk_console* tabs, const char* label);
nk_console* nk_console_text_view(nk_console* parent, const char* text, int rows_visible);
void nk_console_text_view_set_text(nk_console* text_view, const char* text);
nk_console* nk_console_textedit(nk_console* parent, const char* label, char* buffer, int buffer_size);
nk_console* nk_console_textedit_action(nk_console* parent, const char* label, char* buffer, int buffer_size);
nk_console* nk_console_textedit_masked(nk_console* parent, const char* label, char* buffer, int buffer_size);
nk_console* nk_console_theme(nk_console* parent, const char* label, const struct tinted_scheme* const* schemes, int count, int* selected);
nk_console* nk_console_theme_tinted8(nk_console* parent, const char* label, const struct tinted8_scheme* const* schemes, int count, int* selected);
nk_console* nk_console_time(nk_console* parent, const char* label, int* hour, int* minute, int* second);
nk_console* nk_console_tree(nk_console* parent, const char* label, nk_bool expanded);
nk_bool nk_console_tree_get_accordion(nk_console* tree);
void nk_console_tree_set_accordion(nk_console* tree, nk_bool accordion);
nk_console* nk_console_window(nk_console* console, const char* title, struct nk_rect bounds, nk_flags flags);

// Utilities
void nk_console_button_back(nk_console* button, void* user_data);
nk_console* nk_console_context_menu_get_target(nk_console* widget);
nk_bool nk_console_context_menu_open(nk_console* widget);
nk_console* nk_console_get_top(nk_console* widget);
int nk_console_get_widget_index(nk_console* widget);
int nk_console_height(nk_console* widget);
void nk_console_set_height(nk_console* widget, int height);
const struct nk_style* nk_console_get_style(nk_console* widget);
void nk_console_set_style(nk_console* widget, const struct nk_style* style);
nk_bool nk_console_get_style_inherits(nk_console* widget);
void nk_console_set_style_inherits(nk_console* widget, nk_bool inherits);
nk_bool nk_console_is_active_widget(nk_console* widget);
nk_bool nk_console_selectable(nk_console* widget);
nk_bool nk_console_is_visible(nk_console* widget);
void nk_console_set_active_parent(nk_console* new_parent);
void nk_console_set_active_widget(nk_console* widget);
nk_console* nk_console_active_parent(nk_console* console);
nk_console* nk_console_get_active_widget(nk_console* widget);
nk_console* nk_console_get_focused(nk_console* console);
void nk_console_set_gamepads(nk_console* console, struct nk_gamepads* gamepads);
void nk_console_set_wrap(nk_console* console, nk_bool wrap);
nk_bool nk_console_get_wrap(nk_console* console);
void nk_console_set_tooltip(nk_console* widget, const char* tooltip);
void nk_console_set_user_data(nk_console* console, void* user_data);
void* nk_console_user_data(nk_console* console);
const char* nk_console_get_label(nk_console* widget);
void nk_console_set_label(nk_console* widget, const char* label, int label_length);
void nk_console_set_label_static(nk_console* widget, const char* label, int label_length);
nk_bool nk_console_navigate_to_path(nk_console* console, const char* path);
nk_console* nk_console_find_by_path(nk_console* console, const char* path);
nk_bool nk_console_trigger_event(nk_console* widget, nk_console_event_type type);
void nk_console_check_tooltip(nk_console* console);
void nk_console_check_up_down(nk_console* widget);
nk_console* nk_console_focused_window(nk_console* widget);
void nk_console_window_close(nk_console* widget);
void nk_console_window_focus(nk_console* widget);
void nk_console_window_set_bounds(nk_console* window, struct nk_rect bounds);
```

### Helpers

- `nuklear_console_sdl.h`: Optional SDL2/SDL3 helper. Include it after SDL and `nuklear_console.h`, and call `nk_console_sdl_update_text_input(console, window)` once per frame to start SDL text input while a text-edit widget is active, and stop it otherwise.
- `nuklear_console.hpp`: C++ helpers, included automatically when compiling as C++. Adds `nk_console_add_event_handler()` and `nk_console_button_onclick_handler()` overloads that accept lambdas or other callables.
- `nuklear_console_tcl.h`: Builds and tests the console with [Tcl scripts](#tcl).

### Tcl

`nuklear_console_tcl.h` adds a `console` command to [MicroTCL](https://github.com/RobLoach/MicroTCL). Include it after `nuklear_console.h`, with `MicroTCL.h` on the include path or included before it:

``` c
#define NK_CONSOLE_IMPLEMENTATION
#include "nuklear_console.h"

#define MICROTCL_IMPLEMENTATION
#include "nuklear_console_tcl.h"

TCL* tcl = TCL_Init();
nk_console* console = nk_console_init(ctx);
nk_console_tcl(console, tcl);
TCL_Eval(tcl, script);
```

Widgets keep a global variable up to date, and follow when a script changes it:

``` tcl
set volume 50
console menu "Options" {
    console slider "Volume" volume 0 100
    console checkbox "Fullscreen" fullscreen -command { puts "Fullscreen: $fullscreen" }
    console combobox "Difficulty" difficulty {Easy Normal Hard}
    console back
}
console button "Say Hello" { console message "Hello!" }
```

Tests can check where the focus is and open menus. The [demo's](demo/README.md#tests) run with [pntr_tcl](https://github.com/RobLoach/pntr_tcl), which adds `assert`:

``` tcl
console navigate "Options"
assert {[console page] eq "Options"}
assert {[console focus] eq "Volume"}
```

See the top of [nuklear_console_tcl.h](nuklear_console_tcl.h) for all of the commands and options.

## Dependencies

- C99+
- [Nuklear](https://github.com/Immediate-Mode-UI/Nuklear)
- [nuklear_gamepad](https://github.com/robloach/nuklear_gamepad)
- [c-vector](https://github.com/eteran/c-vector/)
- [nuklear_tinted](https://github.com/RobLoach/nuklear_tinted) (optional, for `nuklear_console_theme.h`)
- [MicroTCL](https://github.com/RobLoach/MicroTCL) (optional, for `nuklear_console_tcl.h`)

## Configuration

- `NK_BUTTON_TRIGGER_ON_RELEASE`: Required in order to ensure Nuklear events are triggered in the correct order
- `NK_CONSOLE_KEY_BACK`: The `nk_keys` enumeration that will be used to go back in the menu hierarchy. Defaults to ESC.
- `NK_CONSOLE_KEY_CONTEXT_MENU`: The `nk_keys` enumeration that opens the focused widget's context menu. Defaults to `NK_KEY_F10`.
- `NK_CONSOLE_CONTEXT_MENU_BUTTON`: The `nk_gamepad_button` that opens the focused widget's context menu. Defaults to `NK_GAMEPAD_BUTTON_Y`.
- `NK_CONSOLE_DRAG_THRESHOLD`: The amount of threshold mouse movement needed to consider it a scroll
- `NK_CONSOLE_AXIS_DEADZONE`: The amount of movement the gamepad axis needs prior to moving the cursor
- `NK_CONSOLE_AXIS_REPEAT_INTERVAL`: When using the gamepad axis to move, how frequently the cursor will move
- `NK_CONSOLE_MALLOC`: Memory allocation function used internally
- `NK_CONSOLE_FREE`: Memory free function used internally
- `NK_CONSOLE_IGNORE_BUTTON_TRIGGER_ON_RELEASE`: Define to suppress the `NK_BUTTON_TRIGGER_ON_RELEASE` warning
- `NK_CONSOLE_FILE_PATH_MAX`: Maximum file path length used by the file widget
- `NK_CONSOLE_FILE_ADD_FILES`: The function callback used to enumerate files; see `nk_console_file_add_files_tinydir()`
- `NK_CONSOLE_ENABLE_TINYDIR`: Define to use tinydir for file enumeration; corresponds to CMake option `NUKLEAR_CONSOLE_ENABLE_TINYDIR=ON` (default: OFF)
- `NK_CONSOLE_FILE_ADD_FILES_TINYDIR_H`: Path to the tinydir header when using the tinydir file backend
- `NK_CONSOLE_FILE_ADD_FILES_TINYDIR_SKIP`: Define to skip the tinydir header include (provide your own include before)
- `NK_CONSOLE_TCL_ERROR`: What to do with the error when a widget's Tcl script fails. Shows it as a message by default
- `NK_CONSOLE_TCL_TEXT_SIZE`: The most bytes a textedit added with Tcl can hold (default: 256)
- `NK_CONSOLE_INPUT_TIMER`: Seconds to wait for input before timing out in the input widget
- `NK_CONSOLE_TEXTEDIT_MASKED_LENGTH`: Number of `*` characters shown when the text-edit widget is in masked/password mode
- `NK_CONSOLE_TEXTEDIT_PREVIEW_LENGTH`: Maximum preview character count shown in a collapsed text-edit widget
- `NK_CONSOLE_TEXTEDIT_KEYBOARD_ALPHABETICAL`: Define to order the text-edit on-screen keyboard's letters alphabetically (ABCDEF) instead of the default QWERTY
- `NK_CONSOLE_MESSAGE_DURATION`: Seconds a message widget is displayed before auto-dismissal
- `NK_CONSOLE_MARQUEE_SCROLL_SPEED`: Pixels per second at which text too long to fit scrolls horizontally. Defaults to `60.0f`.
- `NK_CONSOLE_MARQUEE_SCROLL_PAUSE`: Seconds to pause at the start and end of scrolling text. Defaults to `1.5f`.
- `NK_CONSOLE_MESSAGE_SCROLL_SPEED`: Pixels per second at which a long message scrolls horizontally. Defaults to `NK_CONSOLE_MARQUEE_SCROLL_SPEED`.
- `NK_CONSOLE_MESSAGE_SCROLL_PAUSE`: Seconds to pause at the start and end of a scrolling message. Defaults to `NK_CONSOLE_MARQUEE_SCROLL_PAUSE`.
- `NK_CONSOLE_TOOLTIP_SCROLL_SPEED`: Pixels per second at which a long tooltip scrolls horizontally. Defaults to `NK_CONSOLE_MARQUEE_SCROLL_SPEED`.
- `NK_CONSOLE_TOOLTIP_SCROLL_PAUSE`: Seconds to pause at the start and end of a scrolling tooltip. Defaults to `NK_CONSOLE_MARQUEE_SCROLL_PAUSE`.
- `NK_CONSOLE_FILE_SDL_NATIVE_DIALOG`: In SDL3, will enable file widgets to use native file dialogs. Widgets activated with a gamepad, or whose dialog fails to open, use the built-in file browser instead
- `NK_CONSOLE_GAMEPAD`: Defined automatically when [nuklear_gamepad](https://github.com/robloach/nuklear_gamepad) is included before nuklear_console; enables gamepad input support
- `NK_CONSOLE_TINTED`: Defined automatically when [nuklear_tinted](https://github.com/robloach/nuklear_tinted) is included before nuklear_console; enables the theme widgets
- `NK_CONSOLE_NO_TINTED`: Define to stub out the theme widgets even when nuklear_tinted is present
- `NK_CONSOLE_THEME_DEFAULT_LABEL`: The theme widget's label for a NULL scheme, which applies Nuklear's default style. Defaults to `"Default"`.
- `NK_CONSOLE_NO_GAMEPAD`: Define to force-disable gamepad support even when nuklear_gamepad is present; corresponds to CMake option `NUKLEAR_CONSOLE_GAMEPAD=OFF`

## Development

Run the tests with CMake and CTest.
``` sh
make test
```

Use [clang-format](https://clang.llvm.org/docs/ClangFormat.html) to apply coding standards.
``` sh
clang-format -i *.h
```

The demos' Theme option uses nuklear_tinted's own tinted-c submodule, so fetch the submodules recursively. Without it, the demos build without the Theme option.
```sh
git submodule update --init --recursive
```

To build the web demo...
```bash
cd demo/raylib
mkdir build
cd build
emcmake cmake .. -DPLATFORM=Web -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXECUTABLE_SUFFIX=".html"
emmake make
```

## License

[MIT](LICENSE)
