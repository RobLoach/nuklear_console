#include <string.h> // strcmp
#include <stdio.h> // snprintf

// The Theme option uses nuklear_tinted, when its tinted-c submodule is fetched with:
//     git submodule update --init --recursive
#if defined(__has_include)
#if __has_include("../../vendor/nuklear_tinted/vendor/tinted-c/include/tinted_types.h")
#define NK_CONSOLE_DEMO_TINTED
#endif
#endif
#ifdef NK_CONSOLE_DEMO_TINTED
#define NK_TINTED_IMPLEMENTATION
#include "../../vendor/nuklear_tinted/nuklear_tinted.h"
#define TINTED_IMPLEMENTATION
#include "../../vendor/nuklear_tinted/vendor/tinted-c/include/base16-dracula.h"
#include "../../vendor/nuklear_tinted/vendor/tinted-c/include/base16-catppuccin-mocha.h"
#include "../../vendor/nuklear_tinted/vendor/tinted-c/include/base16-catppuccin-latte.h"
#include "../../vendor/nuklear_tinted/vendor/tinted-c/include/base16-gruvbox-dark.h"
#include "../../vendor/nuklear_tinted/vendor/tinted-c/include/base16-nord.h"
#include "../../vendor/nuklear_tinted/vendor/tinted-c/include/base16-solarized-light.h"
#include "../../vendor/nuklear_tinted/vendor/tinted-c/include/base16-tokyo-night-dark.h"
#else
#pragma message("Building without the Theme option; fetch it with: git submodule update --init --recursive")
#endif

// To build without nuklear_gamepad, remove the following two lines:
#define NK_GAMEPAD_IMPLEMENTATION
#include "../../vendor/nuklear_gamepad/nuklear_gamepad.h"

#define NK_CONSOLE_IMPLEMENTATION
#include "../../nuklear_console.h"

// Demo
static struct nk_console* console = NULL;
static struct nk_gamepads gamepads;
static nk_bool shouldClose = nk_false;

// Theme: the schemes to pick from, where NULL is Nuklear's default style.
#ifdef NK_CONSOLE_TINTED
static const tinted_scheme* const themes[] = {
    &base16_dracula,
    &base16_catppuccin_mocha,
    &base16_catppuccin_latte,
    &base16_gruvbox_dark,
    &base16_nord,
    &base16_solarized_light,
    &base16_tokyo_night_dark,
    NULL,
};
static int theme = 0;
#endif

// Options: each widget reads and writes one of these plain variables directly.
static nk_bool options_fullscreen = nk_false;
static nk_bool options_vsync = nk_true;
static int options_resolution = 1;
static float options_brightness = 1.0f;
static int options_master_volume = 80;
static int options_music_volume = 60;
static int options_sfx_volume = 70;
static nk_bool options_mute = nk_false;
static int options_jump_gamepad_number = 0;
static enum nk_gamepad_button options_jump_gamepad_button = NK_GAMEPAD_BUTTON_A;
static nk_rune options_jump_key = NK_CONSOLE_KEY_SPACE;
static nk_rune options_fire_key = NK_CONSOLE_KEY_ENTER;
static enum nk_buttons options_fire_mouse_button = NK_BUTTON_LEFT;
static nk_bool options_invert_y = nk_false;
static nk_bool options_wrap = nk_false;
static float options_sensitivity = 1.0f;
static int options_difficulty = 1;
static nk_bool options_subtitles = nk_true;
static int options_language = 0;

// Progress
static nk_size progressValue = 50;

// Combobox
static int weapon = 1;

// Date and Time
static int date_year = 2026;
static int date_month = 12;
static int date_day = 18;
static int time_hour = 14;
static int time_minute = 5;
static int time_second = 30;

// Property
static int property_int_test = 20;
static float property_float_test = 0.4f;

// Slider
static int slider_int_test = 20;
static float slider_float_test = 0.4f;

// Knob
static int knob_int_test = 20;
static float knob_float_test = 0.4f;

// Radio
static int radio_option = 1;
static int radio_option2 = 0;

// Tree
static int tree_option1 = 0;
static int tree_option2 = 0;
static int tree_option3 = 0;

// List View
#define NK_CONSOLE_DEMO_LIST_VIEW_COUNT 200
char list_view_labels[NK_CONSOLE_DEMO_LIST_VIEW_COUNT][32];

const char* list_view_event_get_label(struct nk_console* list_view, nk_uint index) {
    NK_UNUSED(list_view);
    if (index >= NK_CONSOLE_DEMO_LIST_VIEW_COUNT) {
        return NULL;
    }
    return list_view_labels[index];
}

// Checkbox
static nk_bool checkbox1 = nk_false;
static nk_bool checkbox2 = nk_false;
static nk_bool checkbox3 = nk_false;
static nk_bool checkbox4 = nk_false;
static nk_bool checkbox5 = nk_false;
static nk_bool checkbox6 = nk_true;

// Chart
static const float chart_line_values[] = {0.1f, 0.5f, 0.3f, 0.9f, 0.4f, 0.7f, 0.2f, 0.8f};
static const float chart_col_values[] = {0.6f, 0.3f, 0.8f, 0.1f, 0.5f, 0.9f, 0.4f, 0.7f};
static const float chart_cpu_values[] = {12.0f, 25.0f, 18.0f, 42.0f, 65.0f, 38.0f, 55.0f, 30.0f};
static const float chart_fps_values[] = {60.0f, 58.0f, 59.0f, 45.0f, 52.0f, 60.0f, 57.0f, 60.0f};

// Messages
static int message_count = 0;
static nk_console_message_position message_positions[] = {
    NK_CONSOLE_MESSAGE_POSITION_BOTTOM,
    NK_CONSOLE_MESSAGE_POSITION_TOP,
    NK_CONSOLE_MESSAGE_POSITION_LEFT,
    NK_CONSOLE_MESSAGE_POSITION_RIGHT,
};

// File
static char file_path_buffer[4096] = {0};
static int file_path_buffer_size = 4096;

// Directory
static char dir_buffer[4096] = {0};
static int dir_buffer_size = 4096;

// Textedit
static const int textedit_buffer_size = 256;
static char textedit_buffer[256] = "vurtun";
static char textedit_password_buffer[256] = "12345";
static char textedit_action_buffer[256] = {0};
static char textedit_pin_buffer[256] = "1234";
static char textedit_hex_buffer[256] = "FF00FF";

// Input
static int gamepad_number = 0;
static enum nk_gamepad_button gamepad_button = NK_GAMEPAD_BUTTON_A;
static nk_rune input_key_binding = NK_CONSOLE_KEY_ENTER;
static enum nk_buttons input_mouse_button = NK_BUTTON_LEFT;

// Input: Combination (accepts gamepad, keyboard, and mouse)
static int input_combo_gamepad_number = 0;
static enum nk_gamepad_button input_combo_gamepad_button = NK_GAMEPAD_BUTTON_A;
static nk_rune input_combo_key = NK_CONSOLE_KEY_ENTER;
static enum nk_buttons input_combo_mouse_button = NK_BUTTON_LEFT;

// Input: Combination (gamepad button or keyboard key)
static int input_gamepad_key_number = 0;
static enum nk_gamepad_button input_gamepad_key_gamepad_button = NK_GAMEPAD_BUTTON_A;
static nk_rune input_gamepad_key_key = NK_CONSOLE_KEY_ENTER;

// Input: Combination (keyboard key or mouse button)
static nk_rune input_keyboard_mouse_key = NK_CONSOLE_KEY_ENTER;
static enum nk_buttons input_keyboard_mouse_button = NK_BUTTON_LEFT;

// Color
static struct nk_colorf color = {0.31f, 1.0f, 0.48f, 1.0f};

// Styles: copies of the live context style, shared across widgets by pointer.
static struct nk_user_font font_large;
static struct nk_user_font font_small;
static struct nk_style style_large;
static struct nk_style style_small;
static struct nk_style style_orange;

void button_clicked(struct nk_console* button, void* user_data) {
    NK_UNUSED(user_data);
    if (strcmp(nk_console_get_label(button), "Quit Game") == 0) {
        shouldClose = nk_true;
    }
}

void exclude_other_checkbox(struct nk_console* unused, void* user_data) {
    NK_UNUSED(unused);
    nk_console* other = (nk_console*)user_data;
    other->disabled = !other->disabled;
}

void toggle_visibility(struct nk_console* unused, void* user_data) {
    NK_UNUSED(unused);
    struct nk_console* other = (nk_console*)user_data;
    other->visible = !other->visible;
}

void nk_console_password_back(struct nk_console* widget, void* user_data) {
    NK_UNUSED(user_data);
    char message[512];
    snprintf(message, sizeof(message), "Password: %s", textedit_password_buffer);
    nk_console_show_message(widget, message);
}

void nk_console_demo_show_message(struct nk_console* button, void* user_data) {
    NK_UNUSED(user_data);
    char message[128];
    snprintf(message, 128, "This is message #%d!", ++message_count);
    nk_console_show_message(button, message);
}

/**
 * Event handler: Have Up and Down wrap around the ends of the menus.
 */
static void nk_console_demo_wrap_changed(struct nk_console* checkbox, void* user_data) {
    NK_UNUSED(user_data);
    nk_console_set_wrap(checkbox, options_wrap);
}

void nk_console_demo_show_marquee_message(struct nk_console* button, void* user_data) {
    NK_UNUSED(user_data);
    nk_console_show_message(button, "This is a very long marquee message that scrolls across the screen because it is too wide to fit!");
}

void nk_console_demo_show_message_from(struct nk_console* button, void* user_data) {
    // The desired edge is passed through as user_data.
    nk_console_set_message_position(button, *(nk_console_message_position*)user_data);
    nk_console_show_message(button, nk_console_get_label(button));
}

void nk_console_quit_button_focused(struct nk_console* widget, void* user_data) {
    NK_UNUSED(user_data);
    nk_console_show_message(widget, "Are you sure you want to quit?");
}

void nk_console_file_action_changed(struct nk_console* widget, void* user_data) {
    NK_UNUSED(user_data);
    nk_console_file_data* data = (nk_console_file_data*)widget->data;
    char message[NK_CONSOLE_FILE_PATH_MAX + 32];
    snprintf(message, sizeof(message), "Selected: %s", data->file_path_buffer);
    nk_console_show_message(widget, message);
}

void nk_console_textedit_action_changed(struct nk_console* widget, void* user_data) {
    const char* buffer = (const char*)user_data;
    char message[288];
    snprintf(message, sizeof(message), "Selected: %s", buffer);
    nk_console_show_message(widget, message);
}

void nk_console_radio_changed(struct nk_console* radio, void* user_data) {
    NK_UNUSED(user_data);
    nk_console_show_message(radio, radio->label);
}

void nk_console_demo_list_view_item_clicked(struct nk_console* widget, void* user_data) {
    NK_UNUSED(user_data);
    char message[64];
    const char* label = nk_console_list_view_selected_label(widget);
    snprintf(message, sizeof(message), "Selected: %s", label);
    nk_console_show_message(widget, message);
}

void nk_console_demo_navigate_to_path(struct nk_console* button, void* user_data) {
    NK_UNUSED(button);
    nk_console_navigate_to_path(button, (const char*)user_data);
}

void nk_console_demo_context_menu_action(struct nk_console* action, void* user_data) {
    NK_UNUSED(user_data);
    char message[128];
    snprintf(message, sizeof(message), "%s: %s", nk_console_get_label(action), nk_console_get_label(nk_console_context_menu_get_target(action)));
    nk_console_show_message(action, message);
}

void nk_console_demo_context_menu_delete(struct nk_console* action, void* user_data) {
    NK_UNUSED(user_data);
    nk_console_free(nk_console_context_menu_get_target(action));
}

/**
 * Adds a Back button with a left arrow, to return to the parent menu.
 */
static struct nk_console* nk_console_demo_back(struct nk_console* parent) {
    struct nk_console* back = nk_console_button_onclick(parent, "Back", &nk_console_button_back);
    nk_console_button_set_symbol(back, NK_SYMBOL_TRIANGLE_LEFT);
    return back;
}

/**
 * A typical game settings screen: the kind of menu nuklear_console is built for.
 */
static void nuklear_console_demo_options(struct nk_console* parent) {
    struct nk_console* options = nk_console_button(parent, "Options");
    nk_console_set_tooltip(options, "A game settings screen, navigable with a gamepad, keyboard, or mouse.");

    nk_console_label(options, "Press LB/RB or Ctrl+Tab to switch tabs");
    struct nk_console* tabs = nk_console_tabs(options);

    struct nk_console* video = nk_console_tab(tabs, "Video");
    nk_console_checkbox(video, "Fullscreen", &options_fullscreen);
    nk_console_checkbox(video, "VSync", &options_vsync);
    nk_console_combobox(video, "Resolution", "1280x720;1920x1080;2560x1440;3840x2160", ';', &options_resolution);
    nk_console_slider_float(video, "Brightness", 0.5f, &options_brightness, 1.5f, 0.05f);

    struct nk_console* audio = nk_console_tab(tabs, "Audio");
    nk_console_slider_int(audio, "Master Volume", 0, &options_master_volume, 100, 1);
    nk_console_slider_int(audio, "Music Volume", 0, &options_music_volume, 100, 1);
    nk_console_slider_int(audio, "Effects Volume", 0, &options_sfx_volume, 100, 1);
    nk_console_checkbox(audio, "Mute", &options_mute);

    struct nk_console* controls = nk_console_tab(tabs, "Controls");
    nk_console_set_tooltip(
        nk_console_input(controls, "Jump", -1, &options_jump_gamepad_number, &options_jump_gamepad_button, &options_jump_key, NULL),
        "Press a gamepad button or key to rebind.");
    nk_console_set_tooltip(
        nk_console_input(controls, "Fire", -1, NULL, NULL, &options_fire_key, &options_fire_mouse_button),
        "Press a key or mouse button to rebind.");
    nk_console_checkbox(controls, "Invert Y Axis", &options_invert_y);
    nk_console_property_float(controls, "Sensitivity", 0.1f, &options_sensitivity, 5.0f, 0.1f, 0.05f);
    struct nk_console* wrap = nk_console_checkbox(controls, "Wrap Menus", &options_wrap);
    nk_console_set_tooltip(wrap, "Up on the first widget moves to the last, and Down on the last to the first.");
    nk_console_add_event(wrap, NK_CONSOLE_EVENT_CHANGED, &nk_console_demo_wrap_changed);

    struct nk_console* gameplay = nk_console_tab(tabs, "Gameplay");
    nk_console_radio(gameplay, "Easy", &options_difficulty);
    nk_console_radio(gameplay, "Normal", &options_difficulty);
    nk_console_radio(gameplay, "Hard", &options_difficulty);
    nk_console_checkbox(gameplay, "Subtitles", &options_subtitles);
    nk_console_combobox(gameplay, "Language", "English;Spanish;French;German;Ukrainian", ';', &options_language);
#ifdef NK_CONSOLE_TINTED
    nk_console_set_tooltip(
        nk_console_theme(gameplay, "Theme", themes, (int)(sizeof(themes) / sizeof(themes[0])), &theme),
        "Change the theme of the console!");
#endif

    nk_console_demo_back(options);
}

/**
 * Basics: labels, buttons, checkboxes, and radios.
 */
static void nuklear_console_demo_basics(struct nk_console* gallery, struct nk_image image) {
    struct nk_console* basics = nk_console_button(gallery, "Basics");
    nk_console_set_tooltip(basics, "Labels, buttons, checkboxes, and radios.");

    struct nk_console* label_button = nk_console_button(basics, "Labels");
    {
        nk_console_label(label_button, "Simple label.");
        struct nk_console* label1 = nk_console_label(label_button, "Selectable label #1");
        label1->selectable = nk_true;
        nk_console_add_event(label1, NK_CONSOLE_EVENT_CLICKED, &nk_console_demo_show_message);

        nk_console_label(label_button, "Selectable label #2.")
            ->selectable = nk_true;
        nk_console_label(label_button, "This is a label that will wrap across multiple lines.")
            ->height = 128;
        nk_console_label(label_button, "This is a disabled label")
            ->disabled = nk_true;
        nk_console_label(label_button, "Center Aligned Label!")
            ->alignment = NK_TEXT_CENTERED;
        nk_console_label(label_button, "Right Aligned Label!")
            ->alignment = NK_TEXT_RIGHT;
        nk_console_demo_back(label_button);
    }

    struct nk_console* buttons = nk_console_button(basics, "Buttons");
    {
        nk_console_button(buttons, "Button");
        nk_console_button(buttons, "Button #2");
        nk_console_button(buttons, "Disabled Button")
            ->disabled = nk_true;

        // Image Button
        struct nk_console* image_button = nk_console_button(buttons, "Image");
        nk_console_button_set_image(image_button, image);
        image_button->height = 128;

        // Long tooltip
        nk_console_button_onclick(buttons, "Long Tooltip Button", NULL)
            ->tooltip = "This is a very long tooltip that will marquee scroll across the bottom of the screen because it is too wide to fit!";

        // Context Menu
        struct nk_console* context_button = nk_console_button(buttons, "Context Menu");
        nk_console_set_tooltip(context_button, "Press Y, F10 or right-click for actions");
        struct nk_console* context_menu = nk_console_context_menu(context_button);
        nk_console_button_onclick(context_menu, "Rename", &nk_console_demo_context_menu_action);
        nk_console_button_onclick(context_menu, "Copy", &nk_console_demo_context_menu_action);
        nk_console_button_onclick(context_menu, "Delete", &nk_console_demo_context_menu_delete);

        nk_console_demo_back(buttons);
    }

    struct nk_console* checkbox_button = nk_console_button(basics, "Checkboxes");
    {
        nk_console_checkbox(checkbox_button, "Checkbox", &checkbox1)
            ->tooltip = "This is a checkbox!";
        nk_console_checkbox(checkbox_button, "Right aligned", &checkbox3)
            ->alignment = NK_TEXT_RIGHT;
        nk_console_checkbox(checkbox_button, "Disabled Checkbox", &checkbox2)
            ->disabled = nk_true;

        // Onchange callbacks can be used to implement custom logic.
        // These two checkboxes disable each other when checked.
        struct nk_console* exclude_a = nk_console_checkbox(checkbox_button, "Exclusive A (disables B)", &checkbox4);
        struct nk_console* exclude_b = nk_console_checkbox(checkbox_button, "Exclusive B (disables A)", &checkbox5);
        nk_console_add_event_handler(exclude_a, NK_CONSOLE_EVENT_CHANGED, &exclude_other_checkbox, exclude_b, NULL);
        nk_console_add_event_handler(exclude_b, NK_CONSOLE_EVENT_CHANGED, &exclude_other_checkbox, exclude_a, NULL);

        // Checkbox that will show/hide the below label.
        struct nk_console* checkbox_show_label = nk_console_checkbox(checkbox_button, "Show Label", &checkbox6);
        struct nk_console* label_to_show = nk_console_label(checkbox_button, "This label is only shown when the checkbox is checked.");
        nk_console_add_event_handler(checkbox_show_label, NK_CONSOLE_EVENT_CHANGED, &toggle_visibility, label_to_show, NULL);

        nk_console_demo_back(checkbox_button);
    }

    struct nk_console* radios = nk_console_button(basics, "Radios");
    {
        nk_console_label(radios, "Option A:");
        nk_console_radio(radios, "Radio #1", &radio_option);
        nk_console_radio(radios, "Radio #2", &radio_option);
        nk_console_radio(radios, "Radio #3", &radio_option);
        nk_console_radio(radios, "Radio #4", &radio_option);

        nk_console_label(radios, "Option B:");
        nk_console_radio(radios, "Left Aligned #1", &radio_option2)->alignment = NK_TEXT_LEFT;
        nk_console_radio(radios, "Left Aligned #2", &radio_option2)->alignment = NK_TEXT_LEFT;
        nk_console_radio(radios, "Center Aligned #1", &radio_option2)->alignment = NK_TEXT_CENTERED;
        nk_console_radio(radios, "Center Aligned #2", &radio_option2)->alignment = NK_TEXT_CENTERED;
        nk_console_radio(radios, "Right Aligned #1", &radio_option2)->alignment = NK_TEXT_RIGHT;
        nk_console_radio(radios, "Right Aligned #2", &radio_option2)->alignment = NK_TEXT_RIGHT;
        nk_console_radio(radios, "Disabled", &radio_option2)->disabled = nk_true;

        nk_console_demo_back(radios);
    }

    nk_console_demo_back(basics);
}

/**
 * Values: sliders, properties, knobs, progress bars, comboboxes, dates, times, and colors.
 */
static void nuklear_console_demo_values(struct nk_console* gallery) {
    struct nk_console* values = nk_console_button(gallery, "Values");
    nk_console_set_tooltip(values, "Sliders, properties, knobs, progress bars, comboboxes, dates, times, and colors.");

    struct nk_console* sliders = nk_console_button(values, "Sliders");
    {
        nk_console_slider_float(sliders, "Slider Float", 0.0f, &slider_float_test, 2.0f, 0.1f)->tooltip = "Slider float is cool! It's what you want to use.";
        nk_console_slider_int(sliders, "Slider Int", 0, &slider_int_test, 20, 1);
        nk_console_slider_int(sliders, "Slider Disabled", 0, &slider_int_test, 20, 1)
            ->disabled = nk_true;
        nk_console_demo_back(sliders);
    }

    struct nk_console* properties = nk_console_button(values, "Properties and Knobs");
    {
        nk_console_property_int(properties, "Property Int", 10, &property_int_test, 30, 1, 1);
        nk_console_property_float(properties, "Property Float", 0.0f, &property_float_test, 2.0f, 0.1f, 1);
        nk_console_knob_int(properties, "Knob Int", 0, &knob_int_test, 30, 1, 1);
        nk_console_knob_float(properties, "Knob Float", 0.0f, &knob_float_test, 2.0f, 0.1f, 1);
        nk_console_demo_back(properties);
    }

    struct nk_console* progressbar = nk_console_button(values, "Progress Bar");
    {
        nk_console_progress(progressbar, "Progress", &progressValue, 100);
        nk_console_progress(progressbar, "Progress (Disabled)", &progressValue, 100)
            ->disabled = nk_true;
        nk_console_demo_back(progressbar);
    }

    nk_console_combobox(values, "ComboBox", "Fists;Chainsaw;Pistol;Shotgun;Chaingun", ';', &weapon)
        ->tooltip = "Choose a weapon! The chainsaw is the best!";

    struct nk_console* datetime = nk_console_button(values, "Date and Time");
    {
        nk_console_date(datetime, "Date", &date_year, &date_month, &date_day)
            ->tooltip = "Press A to edit, Left/Right to pick a field, and Up/Down to change it.";
        nk_console_time(datetime, "Time", &time_hour, &time_minute, NULL);
        nk_console_time(datetime, "Time (Seconds)", &time_hour, &time_minute, &time_second);
        nk_console_demo_back(datetime);
    }

    nk_console_color(values, "Select Color", &color, NK_RGBA);

    nk_console_demo_back(values);
}

/**
 * Text and Input: text editing, and gamepad, keyboard, and mouse bindings.
 */
static void nuklear_console_demo_text_input(struct nk_console* gallery) {
    struct nk_console* text_input = nk_console_button(gallery, "Text & Input");
    nk_console_set_tooltip(text_input, "Text editing, and gamepad, keyboard, and mouse bindings.");

    struct nk_console* textedits = nk_console_button(text_input, "Textedit");
    {
        struct nk_console* textedit = nk_console_textedit(textedits, "Username", textedit_buffer, textedit_buffer_size);
        nk_console_set_tooltip(textedit, "Enter your username!");
        struct nk_console* password = nk_console_textedit_masked(textedits, "Password", textedit_password_buffer, textedit_buffer_size);
        nk_console_add_event(password, NK_CONSOLE_EVENT_BACK, &nk_console_password_back);
        struct nk_console* textedit_action = nk_console_textedit_action(textedits, "Enter Text", textedit_action_buffer, textedit_buffer_size);
        nk_console_add_event_handler(textedit_action, NK_CONSOLE_EVENT_CHANGED, &nk_console_textedit_action_changed, textedit_action_buffer, NULL);
        struct nk_console* textedit_pin = nk_console_textedit(textedits, "PIN", textedit_pin_buffer, textedit_buffer_size);
        nk_console_textedit_set_filter(textedit_pin, nk_filter_decimal);
        nk_console_set_tooltip(textedit_pin, "Digits only!");
        struct nk_console* textedit_hex = nk_console_textedit(textedits, "Hex Color", textedit_hex_buffer, textedit_buffer_size);
        nk_console_textedit_set_filter(textedit_hex, nk_filter_hex);
        nk_console_set_tooltip(textedit_hex, "Hexadecimal digits only!");
        nk_console_demo_back(textedits);
    }

    struct nk_console* input = nk_console_button(text_input, "Input");
    {
        // Input: From any gamepad (-1)
        nk_console* input_button = nk_console_input_gamepad(input, "Input Button", -1, &gamepad_number, &gamepad_button);
        nk_console_input_set_gamepad_default(input_button, NK_GAMEPAD_BUTTON_INVALID);

        // Input: keyboard binding (a typed character or special key, stored as nk_console_key)
        nk_console_input_key(input, "Key Input", &input_key_binding);

        // Input: mouse-only binding
        nk_console_input_mouse(input, "Mouse Input", &input_mouse_button);

        // Input: Combination — accepts any gamepad, keyboard, or mouse input
        nk_console_input(input, "Combination", -1, &input_combo_gamepad_number, &input_combo_gamepad_button, &input_combo_key, &input_combo_mouse_button);

        // Input: Combination — gamepad button or keyboard key
        nk_console_input(input, "Gamepad or Key", -1, &input_gamepad_key_number, &input_gamepad_key_gamepad_button, &input_gamepad_key_key, NULL);

        // Input: Combination — keyboard key or mouse button
        nk_console_input(input, "Keyboard or Mouse", -1, NULL, NULL, &input_keyboard_mouse_key, &input_keyboard_mouse_button);

        nk_console_demo_back(input);
    }

    nk_console_demo_back(text_input);
}

/**
 * Close the window that the button is in.
 */
static void nk_console_demo_window_close(struct nk_console* button, void* user_data) {
    NK_UNUSED(user_data);
    nk_console_window_close(button);
}

/**
 * Open a new window, offset from the previous one.
 */
static void nk_console_demo_window_open(struct nk_console* button, void* user_data) {
    NK_UNUSED(user_data);
    static int count = 0;
    float offset = (float)(count++ % 5) * 30.0f;
    struct nk_console* window = nk_console_window(button, "Window", nk_rect(60.0f + offset, 60.0f + offset, 340.0f, 270.0f),
        NK_WINDOW_SCROLL_AUTO_HIDE | NK_WINDOW_TITLE | NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_CLOSABLE);

    // Each window has its own menus.
    struct nk_console* submenu = nk_console_button(window, "Submenu");
    {
        nk_console_label(submenu, "The other windows stay as they are.");
        nk_console_demo_back(submenu);
    }
    nk_console_button_onclick(window, "Show Message", &nk_console_demo_show_message);
    nk_console_button_onclick(window, "Open Another", &nk_console_demo_window_open);
    nk_console_button_onclick(window, "Close", &nk_console_demo_window_close);
}

/**
 * Open a modal window, which keeps the focus until it's closed.
 */
static void nk_console_demo_window_open_modal(struct nk_console* button, void* user_data) {
    NK_UNUSED(user_data);
    struct nk_console* window = nk_console_window(button, "Quit?", nk_rect(100.0f, 100.0f, 280.0f, 150.0f),
        NK_WINDOW_SCROLL_AUTO_HIDE | NK_WINDOW_TITLE | NK_WINDOW_BORDER | NK_WINDOW_CLOSABLE);
    nk_console_window_set_modal(window, nk_true);
    nk_console_button_onclick(window, "Yes", &nk_console_demo_window_close);
    nk_console_button_onclick(window, "No", &nk_console_demo_window_close);
}

/**
 * Layout: rows, spacing, trees, and horizontal rules.
 */
static void nuklear_console_demo_layout(struct nk_console* gallery) {
    struct nk_console* layout = nk_console_button(gallery, "Layout");
    nk_console_set_tooltip(layout, "Rows, spacing, trees, horizontal rules, and windows. See Options for tabs.");

    // Rows
    struct nk_console* calc = nk_console_button(layout, "Rows");
    {
        calc->tooltip = "Demo rows and grids!";

        struct nk_console* row = nk_console_row_begin(calc);
        nk_console_button(row, "sqrt");
        nk_console_button(row, "pi");
        nk_console_row_end(row);

        row = nk_console_row_begin(calc);
        nk_console_button(row, "AC");
        nk_console_button(row, "()");
        nk_console_button(row, "%");
        nk_console_button(row, "/");
        nk_console_row_end(row);

        row = nk_console_row_begin(calc);
        nk_console_button(row, "7");
        nk_console_button(row, "8");
        nk_console_button(row, "9");
        nk_console_button(row, "*");
        nk_console_row_end(row);

        row = nk_console_row_begin(calc);
        nk_console_button(row, "4");
        nk_console_button(row, "5");
        nk_console_button(row, "6");
        nk_console_button(row, "-");
        nk_console_row_end(row);

        row = nk_console_row_begin(calc);
        nk_console_button(row, "1");
        nk_console_button(row, "2");
        nk_console_button(row, "3");
        nk_console_button(row, "+");
        nk_console_row_end(row);

        row = nk_console_row_begin(calc);
        nk_console_button(row, "0");
        nk_console_button(row, ".");
        nk_console_button(row, "bksp");
        nk_console_button(row, "=");
        nk_console_row_end(row);

        nk_console_demo_back(calc);
    }

    // Spacing
    struct nk_console* spacing = nk_console_button(layout, "Spacing");
    {
        struct nk_console* row = nk_console_row_begin(spacing);
        nk_console_spacing(row, 1);
        struct nk_console* b = nk_console_button(row, "");
        nk_console_button_set_symbol(b, NK_SYMBOL_TRIANGLE_UP);
        nk_console_spacing(row, 1);
        nk_console_row_end(row);

        row = nk_console_row_begin(spacing);
        b = nk_console_button(row, "");
        nk_console_button_set_symbol(b, NK_SYMBOL_TRIANGLE_LEFT);
        nk_console_spacing(row, 1);
        b = nk_console_button(row, "");
        nk_console_button_set_symbol(b, NK_SYMBOL_TRIANGLE_RIGHT);
        nk_console_row_end(row);

        row = nk_console_row_begin(spacing);
        nk_console_spacing(row, 1);
        b = nk_console_button(row, "");
        nk_console_button_set_symbol(b, NK_SYMBOL_TRIANGLE_DOWN);
        nk_console_spacing(row, 1);
        nk_console_row_end(row);

        nk_console_demo_back(spacing);
    }

    // Tree
    struct nk_console* tree_button = nk_console_button(layout, "Tree");
    {
        struct nk_console* tree = nk_console_tree(tree_button, "Options", nk_true);
        nk_console_radio(tree, "Easy", &tree_option1);
        nk_console_radio(tree, "Medium", &tree_option1);
        nk_console_radio(tree, "Hard", &tree_option1);
        nk_console_label(tree, "A label inside the Options tree");

        struct nk_console* tree2 = nk_console_tree(tree_button, "Video", nk_false);
        nk_console_radio(tree2, "1080p", &tree_option2);
        nk_console_radio(tree2, "720p", &tree_option2);
        nk_console_radio(tree2, "480p", &tree_option2);
        nk_console_radio(tree2, "Potato", &tree_option2);
        nk_console_label(tree2, "A label inside the Video tree");

        struct nk_console* tree3 = nk_console_tree(tree_button, "Language", nk_false);
        nk_console_radio(tree3, "English", &tree_option3);
        nk_console_radio(tree3, "Chinese", &tree_option3);
        nk_console_radio(tree3, "Hindi", &tree_option3);
        nk_console_radio(tree3, "Spanish", &tree_option3);
        nk_console_radio(tree3, "French", &tree_option3);
        nk_console_radio(tree3, "Ukrainian", &tree_option3);
        nk_console_radio(tree3, "Portuguese", &tree_option3);
        nk_console_label(tree3, "A label inside the Language tree");

        // Accordion: expanding one of these trees collapses the others.
        struct nk_console* accordion1 = nk_console_tree(tree_button, "Accordion: Audio", nk_false);
        nk_console_tree_set_accordion(accordion1, nk_true);
        nk_console_label(accordion1, "Expanding Audio collapses Controls");
        struct nk_console* accordion2 = nk_console_tree(tree_button, "Accordion: Controls", nk_false);
        nk_console_tree_set_accordion(accordion2, nk_true);
        nk_console_label(accordion2, "Expanding Controls collapses Audio");

        nk_console_demo_back(tree_button);
    }

    // Horizontal Rule
    struct nk_console* rules = nk_console_button(layout, "Horizontal Rule");
    {
        nk_console_label(rules, "Horizontal Rule");
        nk_console_rule_horizontal(rules, nk_rgb(175, 175, 175), nk_true);
        nk_console_label(rules, "Red, not rounded");
        nk_console_rule_horizontal(rules, nk_rgb(255, 0, 0), nk_false);
        nk_console_label(rules, "Green, rounded");
        nk_console_rule_horizontal(rules, nk_rgb(0, 255, 0), nk_true);
        nk_console_demo_back(rules);
    }

    // Windows
    struct nk_console* windows = nk_console_button(layout, "Windows");
    {
        nk_console_label(windows, "Press LB/RB or Ctrl+Tab to switch windows");
        nk_console_button_onclick(windows, "Open Window", &nk_console_demo_window_open);
        nk_console_button_onclick(windows, "Open Modal Window", &nk_console_demo_window_open_modal);
        nk_console_demo_back(windows);
    }

    nk_console_demo_back(layout);
}

/**
 * Data: charts, list views, images, and key/value stats.
 */
static void nuklear_console_demo_data(struct nk_console* gallery, struct nk_image image) {
    struct nk_console* data = nk_console_button(gallery, "Data");
    nk_console_set_tooltip(data, "Charts, list views, images, and key/value stats.");

    struct nk_console* stats = nk_console_button(data, "Stats");
    {
        nk_console_key_value(stats, "Version", "1.2.0");
        nk_console_key_value(stats, "Playtime", "14h");
        nk_console_key_value(stats, "Deaths", "1,337");
        nk_console_demo_back(stats);
    }

    struct nk_console* chart_button = nk_console_button(data, "Chart");
    {
        nk_console_label(chart_button, "Line Chart");
        nk_console_chart(chart_button, NULL, NK_CHART_LINES, chart_line_values, 8, 0.0f, 1.0f);
        nk_console_label(chart_button, "Column Chart");
        nk_console_chart(chart_button, NULL, NK_CHART_COLUMN, chart_col_values, 8, 0.0f, 1.0f);
        nk_console_label(chart_button, "Labeled Charts");
        nk_console_chart(chart_button, "CPU Usage (%)", NK_CHART_LINES, chart_cpu_values, 8, 0.0f, 100.0f);
        nk_console_chart(chart_button, "FPS", NK_CHART_COLUMN, chart_fps_values, 8, 0.0f, 60.0f);
        nk_console_label(chart_button, "Tall Chart");
        struct nk_console* tall_chart = nk_console_chart(chart_button, NULL, NK_CHART_LINES, chart_line_values, 8, 0.0f, 1.0f);
        nk_console_set_height(tall_chart, 120);
        nk_console_demo_back(chart_button);
    }

    struct nk_console* list_view_button = nk_console_button(data, "List View");
    {
        // The Back button sits above the list, as the list takes the rest of the page.
        nk_console_demo_back(list_view_button);

        for (int i = 0; i < NK_CONSOLE_DEMO_LIST_VIEW_COUNT; i++) {
            snprintf(list_view_labels[i], sizeof(list_view_labels[i]), "Item #%d", i + 1);
        }

        struct nk_console* list_view = nk_console_list_view(list_view_button, "The List View", 0, NK_CONSOLE_DEMO_LIST_VIEW_COUNT, &list_view_event_get_label);
        nk_console_add_event(list_view, NK_CONSOLE_EVENT_CLICKED, &nk_console_demo_list_view_item_clicked);
        nk_console_list_view_set_searchable(list_view, nk_true);
    }

    struct nk_console* text_view_button = nk_console_button(data, "Text View");
    {
        nk_console_label(text_view_button, "License");
        nk_console_text_view(text_view_button,
                             "The MIT License (MIT)\n"
                             "\n"
                             "Copyright (c) 2026 Rob Loach\n"
                             "\n"
                             "Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the \"Software\"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:\n"
                             "\n"
                             "The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.\n"
                             "\n"
                             "THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.\n",
                             6);
        nk_console_demo_back(text_view_button);
    }

    struct nk_console* images = nk_console_button(data, "Images");
    {
        struct nk_console* img = nk_console_image(images, image);
        nk_console_set_height(img, image.h);
        img = nk_console_image_color(images, image, nk_rgb(255, 0, 0));
        nk_console_set_height(img, image.h);
        nk_console_demo_back(images);
    }

    nk_console_demo_back(data);
}

/**
 * System: files, messages, styles, and navigation.
 */
static void nuklear_console_demo_system(struct nk_console* gallery, struct nk_context* ctx) {
    struct nk_console* system = nk_console_button(gallery, "System");
    nk_console_set_tooltip(system, "Files, messages, styles, and navigation.");

    struct nk_console* file_system = nk_console_button(system, "File System");
    {
        nk_console* file_select = nk_console_file(file_system, "File List View", file_path_buffer, file_path_buffer_size);
        nk_console_file_set_list_view(file_select, nk_true);

        nk_console_dir(file_system, "Directory", dir_buffer, dir_buffer_size);

        nk_console* file_action = nk_console_file_action(file_system, "Select a File", file_path_buffer, file_path_buffer_size);
        nk_console_add_event(file_action, NK_CONSOLE_EVENT_CHANGED, &nk_console_file_action_changed);

        nk_console* dir_action = nk_console_dir_action(file_system, "Select a Directory", dir_buffer, dir_buffer_size);
        nk_console_add_event(dir_action, NK_CONSOLE_EVENT_CHANGED, &nk_console_file_action_changed);

        nk_console* dir_default = nk_console_dir(file_system, "Defaults to tmp", dir_buffer, dir_buffer_size);
        nk_console_file_set_directory(dir_default, "/tmp");

        nk_console* file_filter = nk_console_file(file_system, "C Files Only", file_path_buffer, file_path_buffer_size);
        nk_console_file_set_filter(file_filter, ".c;.h");

        nk_console_demo_back(file_system);
    }

    struct nk_console* messages = nk_console_button(system, "Messages");
    {
        nk_console_set_tooltip(messages, "Notification messages that slide in from a screen edge.");

        // Demonstrate a message animating from each edge. The chosen edge
        // persists, so the buttons below also use the most recent one.
        nk_console_add_event_handler(nk_console_button(messages, "Slide from Bottom"),
            NK_CONSOLE_EVENT_CLICKED, &nk_console_demo_show_message_from, &message_positions[0], NULL);
        nk_console_add_event_handler(nk_console_button(messages, "Slide from Top"),
            NK_CONSOLE_EVENT_CLICKED, &nk_console_demo_show_message_from, &message_positions[1], NULL);
        nk_console_add_event_handler(nk_console_button(messages, "Slide from Left"),
            NK_CONSOLE_EVENT_CLICKED, &nk_console_demo_show_message_from, &message_positions[2], NULL);
        nk_console_add_event_handler(nk_console_button(messages, "Slide from Right"),
            NK_CONSOLE_EVENT_CLICKED, &nk_console_demo_show_message_from, &message_positions[3], NULL);

        nk_console_button_onclick(messages, "Show Message", &nk_console_demo_show_message);
        nk_console_button_onclick(messages, "Show Marquee Message", &nk_console_demo_show_marquee_message);

        nk_console_demo_back(messages);
    }

    if (ctx->style.font != NULL) {
        struct nk_console* styles = nk_console_button(system, "Styles");
        // Derive larger and smaller fonts from the backend's font. Since glyphs are
        // scaled from the same baked font, no extra font assets are needed.
        font_large = *ctx->style.font;
        font_large.height *= 2.0f;
        font_small = *ctx->style.font;
        font_small.height *= 0.75f;

        // Each style is a copy of the live context style, changing only what it needs.
        style_large = ctx->style;
        style_large.font = &font_large;
        style_small = ctx->style;
        style_small.font = &font_small;

        // A full style can change what a font alone could not, like the text color.
        style_orange = ctx->style;
        style_orange.text.color = nk_rgb(255, 165, 0);
        style_orange.button.text_normal = nk_rgb(255, 165, 0);
        style_orange.button.text_hover = nk_rgb(255, 165, 0);
        style_orange.button.text_active = nk_rgb(255, 165, 0);

        nk_console_label(styles, "A label with the default style.");
        nk_console_set_style(nk_console_label(styles, "A large font!"), &style_large);
        nk_console_set_style(nk_console_label(styles, "A small font."), &style_small);
        nk_console_set_style(nk_console_label(styles, "An orange label."), &style_orange);
        nk_console_set_style(nk_console_button(styles, "Orange Button"), &style_orange);

        // Children inherit their parent's style, unless they set their own.
        struct nk_console* inherit = nk_console_button(styles, "Inherited Styles");
        nk_console_set_style(inherit, &style_large);
        {
            nk_console_label(inherit, "Children inherit the parent's style.");
            nk_console_set_style(nk_console_label(inherit, "Unless they set their own."), &style_orange);
            nk_console_demo_back(inherit);
        }

        nk_console_demo_back(styles);
    }

    struct nk_console* open_path = nk_console_button(system, "Open Path");
    {
        nk_console_label(open_path, "Navigate anywhere with nk_console_navigate_to_path():");
        static const char* paths[] = {
            "Options",
            "Widget Gallery/Basics/Labels",
            "Widget Gallery/Values/Sliders",
            "Widget Gallery/Layout/Rows",
        };
        for (int i = 0; i < (int)(sizeof(paths) / sizeof(paths[0])); i++) {
            nk_console_add_event_handler(nk_console_button(open_path, paths[i]),
                NK_CONSOLE_EVENT_CLICKED, &nk_console_demo_navigate_to_path, (void*)paths[i], NULL);
        }
        nk_console_demo_back(open_path);
    }

    nk_console_demo_back(system);
}

struct nk_console* nuklear_console_demo_init(struct nk_context* ctx, void* user_data, struct nk_image image) {
    console = nk_console_init(ctx);

    nk_gamepad_init(&gamepads, ctx, user_data);
    nk_console_set_gamepads(console, &gamepads);

    // A game's main menu.
    struct nk_console* continue_button = nk_console_button(console, "Continue");
    continue_button->disabled = nk_true;
    continue_button->tooltip = "There is no saved game yet.";

    struct nk_console* newgame = nk_console_button(console, "New Game");
    {
        nk_console_button_set_symbol(newgame, NK_SYMBOL_PLUS);
        nk_console_label(newgame, "This would start a new game!");
        nk_console_demo_back(newgame);
    }

    nuklear_console_demo_options(console);

    // Every widget, grouped by category.
    struct nk_console* gallery = nk_console_button(console, "Widget Gallery");
    {
        nk_console_set_tooltip(gallery, "Every widget nuklear_console provides, grouped by category.");
        nuklear_console_demo_basics(gallery, image);
        nuklear_console_demo_values(gallery);
        nuklear_console_demo_text_input(gallery);
        nuklear_console_demo_layout(gallery);
        nuklear_console_demo_data(gallery, image);
        nuklear_console_demo_system(gallery, ctx);
        nk_console_demo_back(gallery);
    }

    struct nk_console* quit_button = nk_console_button_onclick(console, "Quit Game", &button_clicked);
    nk_console_add_event(quit_button, NK_CONSOLE_EVENT_FOCUS, &nk_console_quit_button_focused);

    // Don't display the quit button on Emscripten.
    #ifdef PLATFORM_WEB
    quit_button->visible = nk_false;
    #endif

    return console;
}

nk_bool nuklear_console_demo_render(const char* title, struct nk_rect bounds, nk_uint flags) {
    nk_console_render_window(console, title, bounds, flags);

    return shouldClose;
}

nk_bool nuklear_console_demo_should_close() {
    return shouldClose;
}

void nuklear_console_demo_free() {
    nk_gamepad_free(nk_console_get_gamepads(console));
    nk_console_free(console);
}
