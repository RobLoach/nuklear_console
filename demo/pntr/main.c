#define PNTR_APP_IMPLEMENTATION
#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_ENABLE_MATH
#include "pntr_app.h"

#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define PNTR_NUKLEAR_IMPLEMENTATION
#include "pntr_nuklear.h"

#define NK_GAMEPAD_PNTR
#define NK_GAMEPAD_IMPLEMENTATION
#include "nuklear_gamepad.h"

#define NK_CONSOLE_ENABLE_TINYDIR
#include "../common/nuklear_console_demo.c"

#ifdef PNTR_APP_SCRIPT
/**
 * The focused widget, looking into rows, which keep their own focused widget, and tabs.
 */
static nk_console* demo_script_focused(void) {
    nk_console* widget = nk_console_active_parent(console)->activeWidget;
    while (widget != NULL && widget->type == NK_CONSOLE_ROW && widget->activeWidget != NULL) {
        widget = widget->activeWidget;
    }

    // With the tab headers focused, the selected tab.
    if (widget != NULL && widget->type == NK_CONSOLE_TABS) {
        widget = nk_console_tabs_get_selected_tab(widget);
    }
    return widget;
}

static const char* demo_script_label(pntr_script* script, nk_console* widget) {
    const char* label = (widget != NULL) ? nk_console_get_label(widget) : NULL;
    return pntr_script_format(script, "%s", (label != NULL) ? label : "");
}

static const char* demo_script_focus(pntr_script* script) {
    return demo_script_label(script, demo_script_focused());
}

static const char* demo_script_page(pntr_script* script) {
    nk_console* page = nk_console_active_parent(console);
    return demo_script_label(script, (page == console) ? NULL : page);
}

static const char* demo_script_navigate(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)argv;
    return nk_console_navigate_to_path(console, text) ? NULL : pntr_script_error(script, "there's no menu at %s", text);
}

/**
 * Script commands for the demo's tests, which check where the focus is, and open menus.
 */
static void demo_script_commands(pntr_script* script) {
    if (script == NULL) {
        return;
    }
    pntr_script_add_value(script, "focus", "assert focus <label>", "The label of the focused widget.", demo_script_focus);
    pntr_script_add_value(script, "page", "assert page [label]", "The label of the open menu, or nothing for the main menu.", demo_script_page);
    pntr_script_add_command(script, "navigate <path>", "Open a menu, like Widget Gallery/Basics.", demo_script_navigate);
}
#endif

typedef struct AppData {
    pntr_font* font;
    struct nk_context* ctx;
    pntr_image* image;
    struct nk_console* console;
} AppData;

bool Init(pntr_app* app) {
    AppData* appData = pntr_load_memory(sizeof(AppData));
    pntr_app_set_userdata(app, appData);

    // Load the default font
    appData->font = pntr_load_font_default();
    appData->ctx = pntr_load_nuklear(appData->font);
    appData->image = pntr_load_image("resources/image.png");

    // Initialize the Gamepads
    appData->console = nuklear_console_demo_init(appData->ctx, app, pntr_image_nk(appData->image));

    #ifdef PNTR_APP_SCRIPT
    demo_script_commands(pntr_app_script(app));
    #endif

    return true;
}

bool Update(pntr_app* app, pntr_image* screen) {
    AppData* appData = (AppData*)pntr_app_userdata(app);
    struct nk_context* ctx = appData->ctx;

    // Update the pntr input state.
    pntr_nuklear_update(ctx, app);

    // Update the gamepad state
    nk_gamepad_update(nk_console_get_gamepads(appData->console));

    // Clear the background
    pntr_clear_background(screen, PNTR_BLACK);

    /* GUI */
    int flags = NK_WINDOW_SCROLL_AUTO_HIDE | NK_WINDOW_TITLE;
    if (nk_begin(ctx, "nuklear_console", nk_rect(0, 0, screen->width, screen->height), flags)) {
        /* Render it, and see if we're to stop running. */
        if (nuklear_console_demo_render()) {
            nk_end(ctx);
            return false;
        }
    }
    nk_end(ctx);

    // Draw it on the screen
    pntr_draw_nuklear(screen, ctx);

    return true;
}

void Close(pntr_app* app) {
    AppData* appData = (AppData*)pntr_app_userdata(app);

    nuklear_console_demo_free();

    // Unload the font
    pntr_unload_font(appData->font);
    pntr_unload_image(appData->image);
    pntr_unload_nuklear(appData->ctx);

    pntr_unload_memory(appData);
}

pntr_app Main(int argc, char* argv[]) {
    return (pntr_app) {
        .width = 400,
        .height = 300,
        .title = "nuklear_console_demo_pntr",
        .init = Init,
        .update = Update,
        .close = Close,
        .fps = 60
    };
}
