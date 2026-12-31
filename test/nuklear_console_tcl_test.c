// Tests nuklear_console_tcl.h, using pntr_nuklear for the Nuklear context.

#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_IMPLEMENTATION
#include "pntr.h"

// Nuklear's text editing moves overlapping memory with NK_MEMCPY, which pntr_nuklear maps to memcpy.
#define NK_MEMCPY memmove

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_BUTTON_TRIGGER_ON_RELEASE
#define PNTR_NUKLEAR_IMPLEMENTATION
#include "pntr_nuklear.h"

#ifndef NK_CONSOLE_NO_GAMEPAD
#define NK_GAMEPAD_NONE
#define NK_GAMEPAD_IMPLEMENTATION
#include "nuklear_gamepad.h"
#endif

#define NK_CONSOLE_IMPLEMENTATION
#include "nuklear_console.h"

static char last_error[256];
#define NK_CONSOLE_TCL_ERROR(console, error) ((void)(console), (void)snprintf(last_error, sizeof(last_error), "%s", (error)))
#define MICROTCL_IMPLEMENTATION
#include "nuklear_console_tcl.h"

static struct nk_context* ctx;
static nk_console* console;
static TCL* tcl;

/** Render a frame, optionally with a key tapped. */
static void frame(enum nk_keys key) {
    nk_input_begin(ctx);
    if (key != NK_KEY_NONE) {
        nk_input_key(ctx, key, nk_true);
    }
    nk_input_end(ctx);
    nk_console_render_window(console, "test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
    nk_clear(ctx);
    if (key != NK_KEY_NONE) {
        nk_input_begin(ctx);
        nk_input_key(ctx, key, nk_false);
        nk_input_end(ctx);
        nk_console_render_window(console, "test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
        nk_clear(ctx);
    }
}

/** Evaluate a script that should work, and get its result. */
static const char* eval(const char* script) {
    if (TCL_Eval(tcl, script) != TCL_OK) {
        fprintf(stderr, "%s\n%s\n", script, TCL_GetResult(tcl));
        assert(0 && "The script failed");
    }
    return TCL_GetResult(tcl);
}

/** Evaluate a script that should fail, with an error that has the text. */
static void eval_error(const char* script, const char* text) {
    TCL_Result result = TCL_Eval(tcl, script);
    if (result != TCL_ERROR || strstr(TCL_GetResult(tcl), text) == NULL) {
        fprintf(stderr, "%s\n%s\n", script, TCL_GetResult(tcl));
        assert(0 && "Expected a different error");
    }
}

static void assert_var(const char* name, const char* expected) {
    const char* value = TCL_GetVar(tcl, name);
    if (value == NULL || strcmp(value, expected) != 0) {
        fprintf(stderr, "%s is \"%s\", expected \"%s\"\n", name, value != NULL ? value : "(none)", expected);
        assert(0 && "Wrong value");
    }
}

/** The number of widgets directly in the console. */
static int count(void) {
    return (int)cvector_size(console->children);
}

static void focus(const char* path) {
    nk_console* widget = nk_console_find_by_path(console, path);
    assert(widget != NULL);
    nk_console_set_active_widget(widget);
}

/** Deletes the console command, which a script could be in the middle of. */
static TCL_Result forget_command(TCL* interp, int argc, const char* argv[], void* userdata) {
    (void)argc;
    (void)argv;
    (void)userdata;
    TCL_DeleteCommand(interp, "console");
    return TCL_SetResult(interp, "");
}

static void begin(void) {
    console = nk_console_init(ctx);
    tcl = TCL_Init();
    assert(tcl != NULL);
    assert(nk_console_tcl(console, tcl));
    TCL_CreateCommand(tcl, "forget", forget_command, NULL, NULL);
    last_error[0] = '\0';
}

static void end(void) {
    assert(last_error[0] == '\0');
    nk_console_free(console);
    TCL_Quit(tcl);
}

static void test_variables(void) {
    begin();
    eval("set volume 50; set name Rob");
    assert(strcmp(eval("console slider Volume volume 0 100 -step 5 -command {incr changes}"), "widget1") == 0);
    eval("console checkbox Mute mute");
    eval("console combobox Mode mode {Easy {Very Hard} {}}");
    eval("console property Speed speed 0 1.5 -step 0.5");
    eval("console textedit Name name");
    assert_var("volume", "50");
    assert_var("mute", "0");
    assert_var("mode", "Easy");
    assert_var("speed", "0.0");
    assert_var("name", "Rob");

    // Changing the widgets sets the variables.
    frame(NK_KEY_NONE);
    frame(NK_KEY_RIGHT);
    assert_var("volume", "55");
    assert_var("changes", "1");
    frame(NK_KEY_DOWN);
    frame(NK_KEY_RIGHT);
    assert_var("mute", "1");
    frame(NK_KEY_DOWN);
    frame(NK_KEY_RIGHT);
    assert_var("mode", "Very Hard");
    frame(NK_KEY_RIGHT);
    assert_var("mode", "");
    frame(NK_KEY_DOWN);
    frame(NK_KEY_RIGHT);
    assert_var("speed", "0.5");

    // Setting the variables changes the widgets, without running their scripts.
    eval("set volume 20; set mute no; set mode Easy; set speed 1; set name Tcl");
    frame(NK_KEY_NONE);
    nk_console_property_data* volume = (nk_console_property_data*)console->children[0]->data;
    nk_console_property_data* speed = (nk_console_property_data*)console->children[3]->data;
    assert(*volume->val_int == 20);
    assert(*((nk_console_checkbox_data*)console->children[1]->data)->value_bool == nk_false);
    assert(*((nk_console_combobox_data*)console->children[2]->data)->selected == 0);
    assert(*speed->val_float > 0.9f && *speed->val_float < 1.1f);
    assert(strcmp(((nk_console_textedit_data*)console->children[4]->data)->buffer, "Tcl") == 0);
    assert_var("changes", "1");
    assert_var("mute", "no");

    // Numbers stay in range, and values that don't fit are ignored.
    eval("set volume 500; set speed -3; set mode Other; set mute maybe");
    frame(NK_KEY_NONE);
    assert_var("volume", "100");
    assert_var("speed", "0.0");
    assert(*((nk_console_combobox_data*)console->children[2]->data)->selected == 0);
    eval("set volume 12.7; set speed nope");
    frame(NK_KEY_NONE);
    assert(*volume->val_int == 12);
    eval("set volume 1e30; unset name mute");
    frame(NK_KEY_NONE);
    assert(*volume->val_int == 12);

    // Text that's too long is cut between characters, leaving the variable alone.
    eval("set name x[string repeat \xC3\xA9 200]");
    frame(NK_KEY_NONE);
    assert(strlen(((nk_console_textedit_data*)console->children[4]->data)->buffer) == NK_CONSOLE_TCL_TEXT_SIZE - 1);
    eval("set name [string repeat \xC3\xA9 200]");
    frame(NK_KEY_NONE);
    assert(strlen(((nk_console_textedit_data*)console->children[4]->data)->buffer) == NK_CONSOLE_TCL_TEXT_SIZE - 2);
    assert(strcmp(eval("string length $name"), "200") == 0 || strcmp(eval("string length $name"), "400") == 0);
    end();
}

static void test_textedit(void) {
    begin();
    eval("set name Rob; console textedit Name name -command {set done $name}");
    frame(NK_KEY_NONE);
    frame(NK_KEY_ENTER);
    assert(nk_console_active_parent(console) == console->children[0]);

    // Type with the physical keyboard, then go back.
    nk_input_begin(ctx);
    nk_input_char(ctx, '!');
    nk_input_end(ctx);
    nk_console_render_window(console, "test", nk_rect(0, 0, 300, 800), NK_WINDOW_TITLE);
    nk_clear(ctx);
    frame(NK_KEY_NONE);
    assert_var("name", "Rob");
    frame(NK_CONSOLE_KEY_BACK);
    assert(nk_console_active_parent(console) == console);
    assert(strlen(TCL_GetVar(tcl, "name")) == 4);
    assert_var("done", TCL_GetVar(tcl, "name"));
    end();
}

static void test_menus(void) {
    begin();
    eval(
        "console label {Main Menu}\n"
        "console menu Options {\n"
        "    console checkbox Mute mute\n"
        "    console back\n"
        "} -command {incr opened}\n"
        "console tree More {console button Inside {incr inside}} -expanded 1\n"
        "console row {\n"
        "    console button Left {set side left}\n"
        "    console button Right {set side right}\n"
        "}");
    assert(count() == 5);

    frame(NK_KEY_NONE);
    focus("Options");
    frame(NK_KEY_ENTER);
    assert_var("opened", "1");
    assert(strcmp(nk_console_active_parent(console)->label, "Options") == 0);
    focus("Options/Back");
    frame(NK_KEY_ENTER);
    assert(nk_console_active_parent(console) == console);

    focus("Inside");
    frame(NK_KEY_ENTER);
    assert_var("inside", "1");
    eval("console configure widget5 -expanded 0");
    assert(!nk_console_is_visible(nk_console_find_by_path(console, "Inside")));

    nk_console_set_active_widget(console->children[4]);
    frame(NK_KEY_RIGHT);
    frame(NK_KEY_ENTER);
    assert_var("side", "right");

    // Add more later.
    eval("console add widget2 {console button New}");
    assert(nk_console_find_by_path(console, "Options/New") != NULL);
    eval("console add widget7 {console button Third}");
    assert(console->children[4]->columns == 3);
    end();
}

static void test_configure(void) {
    begin();
    eval("set b [console button Hello {incr clicks} -tooltip Tip -disabled 1]");
    assert(nk_console_is_disabled(console->children[0]));
    frame(NK_KEY_NONE);
    frame(NK_KEY_ENTER);
    assert(TCL_GetVar(tcl, "clicks") == NULL);
    eval("console configure $b -disabled 0 -label Goodbye -tooltip {} -command {console configure $b -label [incr clicks]}");
    frame(NK_KEY_NONE);
    assert(strcmp(console->children[0]->label, "Goodbye") == 0);
    assert(console->children[0]->tooltip == NULL);
    frame(NK_KEY_ENTER);
    frame(NK_KEY_ENTER);
    assert(strcmp(console->children[0]->label, "2") == 0);
    eval("console configure $b -visible 0");
    assert(!nk_console_is_visible(console->children[0]));

    // A combobox that changes its own label.
    eval("set c [console combobox Mode mode {A B} -command {console configure $c -label \"Mode $mode\"}]");
    frame(NK_KEY_NONE);
    nk_console_set_active_widget(console->children[1]);
    frame(NK_KEY_RIGHT);
    assert_var("mode", "B");
    assert(strcmp(((nk_console_combobox_data*)console->children[1]->data)->label, "Mode B") == 0);
    frame(NK_KEY_NONE);
    end();
}

static void test_delete(void) {
    // Scripts that remove the widget that runs them, with its container, or everything.
    static const char* scripts[] = {
        "console delete $button",
        "console delete $menu",
        "console delete $button; console delete $menu",
        "console clear",
        "console clear; console button Again {console clear}; console tree T {console checkbox X x}",
        "console clear; console clear; console menu M {console row {console button A}}",
        "forget",
        "console clear; forget; error late",
        "console add $menu {forget}",
        "console add $menu {console clear}",
        "console add $menu {console delete $menu; catch {console button A} message}",
    };
    static const char* kinds[] = {"menu", "tree"};
    for (size_t kind = 0; kind < 2; kind++) {
        for (size_t i = 0; i < sizeof(scripts) / sizeof(scripts[0]); i++) {
            begin();
            char script[256];
            snprintf(script, sizeof(script), "set ran 1; %s", scripts[i]);
            TCL_SetVar(tcl, "script", script);
            TCL_SetVar(tcl, "kind", kinds[kind]);
            eval(
                "set menu [console $kind Menu {\n"
                "    console slider Volume volume 0 10\n"
                "    set button [console button Run $script]\n"
                "    console row {console button A; console combobox B b {1 2}}\n"
                "}]");
            frame(NK_KEY_NONE);
            frame(NK_KEY_ENTER);
            if (kind == 1) {
                focus("Run");
            }
            else {
                focus("Menu/Run");
            }
            frame(NK_KEY_ENTER);
            assert(TCL_GetVar(tcl, "ran") != NULL);
            for (int j = 0; j < 4; j++) {
                frame(NK_KEY_ENTER);
                frame(NK_KEY_DOWN);
            }
            // Only one of them is meant to fail, after deleting everything.
            assert((last_error[0] != '\0') == (strstr(scripts[i], "error late") != NULL));
            last_error[0] = '\0';
            end();
        }
    }

    // Outside of rendering, while adding.
    begin();
    eval_error("console menu M {console clear; console button A}", "was deleted");
    eval_error("console row {console button A; console clear; console button B}", "was deleted");
    eval("console tree T {console clear}");
    assert(count() == 0);
    eval("proc p {} {console row {console button A; forget}}; p");
    assert(count() == 0);
    eval_error("console clear", "invalid command name");
    end();

    // A change script that deletes the slider.
    begin();
    eval("console slider V v 0 9 -command {console delete widget1}");
    frame(NK_KEY_NONE);
    frame(NK_KEY_RIGHT);
    assert(count() == 0);
    eval_error("console configure widget1", "no widget \"widget1\"");
    end();
}

static void test_errors(void) {
    begin();
    eval_error("console", "wrong # args");
    eval_error("console nope", "bad command \"nope\"");
    eval_error("console label", "wrong # args");
    eval_error("console slider V v 0", "wrong # args");
    eval_error("console slider V v 10 0", "less than");
    eval_error("console slider V v 0 a", "expected floating-point");
    eval_error("console slider V v 0 10 -step 0", "-step must");
    eval_error("console combobox C c {}", "needs items");
    eval_error("console combobox C c \"{\"", "");
    eval_error("console label A -nope 1", "bad option \"-nope\"");
    eval_error("console label A -tooltip", "value for \"-tooltip\" missing");
    eval_error("console label A -disabled maybe", "expected boolean");
    eval_error("console label A -command {}", "-command isn't");
    eval_error("console label A -expanded 1", "-expanded is only");
    eval_error("console checkbox A a -step 1", "-step is only");
    eval_error("console row {} -label A", "-label isn't");
    eval_error("console delete widget999", "no widget");
    eval_error("console delete button", "no widget");
    eval_error("console menu M {console button A; error oops}", "oops");
    eval_error("array set list {a 1}; console checkbox A list", "");
    assert(count() == 0);
    eval_error("console add [console label A] {}", "can't add");
    eval("console clear");

    // Errors in the scripts of widgets are handed over.
    eval("console button A {nope}");
    frame(NK_KEY_NONE);
    frame(NK_KEY_ENTER);
    assert(strstr(last_error, "invalid command name \"nope\"") != NULL);
    last_error[0] = '\0';
    end();
}

/** Renders a frame that clicks, from within a script. */
static TCL_Result click_command(TCL* interp, int argc, const char* argv[], void* userdata) {
    (void)argc;
    (void)argv;
    (void)userdata;
    frame(NK_KEY_ENTER);
    return TCL_SetResult(interp, "");
}

static void test_scope(void) {
    begin();
    TCL_CreateCommand(tcl, "click", click_command, NULL, NULL);
    eval(
        "set count 5\n"
        "proc build {} {\n"
        "    set count 1\n"
        "    set local Label\n"
        "    console button $local {incr count}\n"
        "    console menu M {console button $local; console slider S count 0 10}\n"
        "}\n"
        "proc run {} {set count 100; click; return $count}\n"
        "build");
    frame(NK_KEY_NONE);
    assert(strcmp(eval("run"), "100") == 0);
    assert_var("count", "6");
    end();
}

static void test_focus(void) {
    begin();
    nk_console_button(console, "Mine");
    eval("console menu Options {console row {console button A; console button B}; console menu More {console checkbox C c}}");
    frame(NK_KEY_NONE);
    assert(strcmp(eval("console page"), "") == 0);
    assert(strcmp(eval("console focus"), "Mine") == 0);
    frame(NK_KEY_DOWN);
    assert(strcmp(eval("console focus"), "Options") == 0);

    // Rows give the focused widget in them.
    assert(strcmp(eval("console navigate Options"), "") == 0);
    frame(NK_KEY_NONE);
    assert(strcmp(eval("console page"), "Options") == 0);
    assert(strcmp(eval("console focus"), "A") == 0);
    eval("console navigate Options/More");
    frame(NK_KEY_NONE);
    assert(strcmp(eval("console page"), "More") == 0);
    assert(strcmp(eval("console focus"), "C") == 0);
    eval_error("console navigate Nope", "there's no menu at \"Nope\"");
    eval_error("console focus A", "console focus");
    eval_error("console page A", "console page");
    eval_error("console window A", "console window");
    eval_error("console navigate", "console navigate path");

    // They follow the focused window.
    assert(strcmp(eval("console window"), "") == 0);
    nk_console* window = nk_console_window(console, "Tools", nk_rect(0, 0, 200, 200), NK_WINDOW_TITLE);
    assert(window != NULL);
    nk_console_button(window, "Hammer");
    frame(NK_KEY_NONE);
    assert(strcmp(eval("console window"), "Tools") == 0);
    assert(strcmp(eval("console page"), "") == 0);
    assert(strcmp(eval("console focus"), "Hammer") == 0);
    end();
}

static void test_lifetime(void) {
    // The interpreter first, taking its widgets along, but leaving others.
    begin();
    nk_console_button(console, "Mine");
    eval("console menu M {console tree T {console checkbox A a}}; console row {console button B}");
    frame(NK_KEY_NONE);
    TCL_Quit(tcl);
    assert(count() == 1);
    frame(NK_KEY_ENTER);
    nk_console_free(console);

    // The console first.
    begin();
    eval("console tree T {console checkbox A a}");
    nk_console_free(console);
    eval_error("console clear", "the console was freed");
    TCL_Quit(tcl);

    // Two consoles for one interpreter replaces the command.
    begin();
    eval("console button A");
    assert(nk_console_tcl(console, tcl));
    assert(count() == 0);
    eval("console message Hello; console button B");
    assert(count() == 1);
    frame(NK_KEY_NONE);
    end();
}

int main(void) {
    pntr_font* font = pntr_load_font_default();
    ctx = pntr_load_nuklear(font);
    assert(ctx != NULL);

    test_variables();
    test_textedit();
    test_menus();
    test_configure();
    test_delete();
    test_errors();
    test_scope();
    test_focus();
    test_lifetime();

    pntr_unload_nuklear(ctx);
    pntr_unload_font(font);
    printf("nuklear_console_tcl_test: passed\n");
    return 0;
}
