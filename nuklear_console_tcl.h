/**
 * nuklear_console_tcl: Tcl commands for nuklear_console, through MicroTCL.
 *
 * Adds commands that check where the focus is and open menus, like for tests driven by
 * pntr_app's TCL platform. Include it after nuklear_console.h and MicroTCL.h, which pntr_tcl.h
 * includes.
 *
 *     focus           The label of the focused widget, looking into rows and tabs.
 *     page            The label of the open menu, or nothing for the main menu.
 *     navigate path   Open a menu by its path of labels, like {Widget Gallery/Basics}.
 *
 * @code
 * #define NK_CONSOLE_IMPLEMENTATION
 * #include "nuklear_console.h"
 * #include "nuklear_console_tcl.h"
 *
 * nk_console_tcl_add_commands(console, pntr_app_tcl(app)->tcl);
 * @endcode
 *
 * @code
 * key down
 * assert {[focus] eq "Options"}
 * navigate "Widget Gallery/Basics"
 * assert {[page] eq "Basics"}
 * @endcode
 */
#ifndef NK_CONSOLE_TCL_H__
#define NK_CONSOLE_TCL_H__

#ifndef MICROTCL_H_
#error "Include MicroTCL.h before nuklear_console_tcl.h"
#endif

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Adds the focus, page and navigate commands to an interpreter.
 *
 * @param console Any widget within the console.
 * @param tcl The interpreter to add the commands to.
 *
 * @return nk_true on success, or nk_false if out of memory.
 */
NK_API nk_bool nk_console_tcl_add_commands(nk_console* console, TCL* tcl);

/**
 * Gets the focused widget, looking into rows, which keep their own focused widget, and tabs.
 *
 * @param console Any widget within the console.
 *
 * @return The focused widget, or NULL if there isn't one.
 */
NK_API nk_console* nk_console_tcl_focused(nk_console* console);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_TCL_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_TCL_IMPLEMENTATION_ONCE
#define NK_CONSOLE_TCL_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

NK_API nk_console* nk_console_tcl_focused(nk_console* console) {
    if (console == NULL) {
        return NULL;
    }
    nk_console* widget = nk_console_active_parent(nk_console_get_top(console))->activeWidget;
    while (widget != NULL && widget->type == NK_CONSOLE_ROW && widget->activeWidget != NULL) {
        widget = widget->activeWidget;
    }

    // With the tab headers focused, the selected tab.
    if (widget != NULL && widget->type == NK_CONSOLE_TABS) {
        widget = nk_console_tabs_get_selected_tab(widget);
    }
    return widget;
}

/**
 * Sets the result to a widget's label, or nothing.
 */
static TCL_Result nk_console_tcl_label(TCL* tcl, nk_console* widget) {
    const char* label = (widget != NULL) ? nk_console_get_label(widget) : NULL;
    return TCL_SetResult(tcl, (label != NULL) ? label : "");
}

/**
 * focus: The label of the focused widget.
 */
static TCL_Result nk_console_tcl_focus(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)argv;
    if (argc != 1) {
        return TCL_WrongArgs(tcl, "focus");
    }
    return nk_console_tcl_label(tcl, nk_console_tcl_focused((nk_console*)userdata));
}

/**
 * page: The label of the open menu, or nothing for the main menu.
 */
static TCL_Result nk_console_tcl_page(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)argv;
    if (argc != 1) {
        return TCL_WrongArgs(tcl, "page");
    }
    nk_console* top = (nk_console*)userdata;
    nk_console* page = nk_console_active_parent(top);
    return nk_console_tcl_label(tcl, (page == top) ? NULL : page);
}

/**
 * navigate path: Open a menu by its path of labels, like {Widget Gallery/Basics}.
 */
static TCL_Result nk_console_tcl_navigate(TCL* tcl, int argc, const char* argv[], void* userdata) {
    if (argc != 2) {
        return TCL_WrongArgs(tcl, "navigate path");
    }
    if (!nk_console_navigate_to_path((nk_console*)userdata, argv[1])) {
        return TCL_Error(tcl, "there's no menu at %s", argv[1]);
    }
    return TCL_OK;
}

NK_API nk_bool nk_console_tcl_add_commands(nk_console* console, TCL* tcl) {
    if (console == NULL || tcl == NULL) {
        return nk_false;
    }
    nk_console* top = nk_console_get_top(console);
    return TCL_CreateCommand(tcl, "focus", nk_console_tcl_focus, top, NULL) == TCL_OK &&
           TCL_CreateCommand(tcl, "page", nk_console_tcl_page, top, NULL) == TCL_OK &&
           TCL_CreateCommand(tcl, "navigate", nk_console_tcl_navigate, top, NULL) == TCL_OK;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_TCL_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
