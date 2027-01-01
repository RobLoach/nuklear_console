#ifndef NK_CONSOLE_TCL_H__
#define NK_CONSOLE_TCL_H__

/**
 * @file nuklear_console_tcl.h
 *
 * Build a console with Tcl scripts, through MicroTCL: https://github.com/RobLoach/MicroTCL
 *
 * Include it after nuklear_console.h. It uses MicroTCL.h, which can be included first when it's somewhere else.
 *
 * @code
 * TCL* tcl = TCL_Init();
 * nk_console* console = nk_console_init(ctx);
 * nk_console_tcl(console, tcl);
 * TCL_Eval(tcl, script);
 * @endcode
 *
 * @code
 * set volume 50
 * console menu "Options" {
 *     console slider "Volume" volume 0 100
 *     console checkbox "Fullscreen" fullscreen -command { puts "Fullscreen: $fullscreen" }
 *     console combobox "Difficulty" difficulty {Easy Normal Hard}
 *     console back
 * }
 * console button "Say Hello" { console message "Hello!" }
 * @endcode
 *
 * | Command | Description |
 * | --- | --- |
 * | `console label text` | Show text. |
 * | `console button text ?script?` | Run a script when it's clicked. |
 * | `console menu text body` | A button that opens the widgets that the body adds. |
 * | `console back ?text?` | A button that leaves the menu it's in. |
 * | `console tree text body` | Show or hide the widgets that the body adds. Starts open with `-expanded 1`. |
 * | `console row body` | Put the widgets that the body adds next to each other. |
 * | `console checkbox text variable` | Switch the variable between 0 and 1. |
 * | `console slider text variable min max` | Slide the variable between two numbers. |
 * | `console property text variable min max` | Edit the variable as a number. |
 * | `console combobox text variable items` | Pick the variable from a list. |
 * | `console textedit text variable` | Edit the variable as text, which it's set to when done. |
 * | `console message text` | Show a notification. |
 * | `console add widget body` | Add more widgets to a menu, tree or row. |
 * | `console configure widget ?option value ...?` | Change the options of a widget. |
 * | `console delete widget` | Remove a widget, along with the ones in it. |
 * | `console clear` | Remove all the widgets that were added with Tcl. |
 * | `console focus` | Get the label of the focused widget, looking into rows and tabs. |
 * | `console page` | Get the label of the open menu, or nothing for the main menu. |
 * | `console navigate path` | Open a menu by its path of labels, like `Options/Audio`. |
 * | `console window` | Get the title of the focused window, or nothing for the main one. |
 *
 * Those that add a widget return its name, like `widget1`, and take these options at the end:
 *
 * - `-command script`: Run a script when it's clicked, or its value or whether it's expanded changes.
 * - `-label text`: Change its text, for `configure`.
 * - `-tooltip text`: Show text while it's focused.
 * - `-disabled boolean`: Gray it out.
 * - `-visible boolean`: Show or hide it.
 * - `-expanded boolean`: Whether a tree is open.
 * - `-step number`: How much a slider or property changes at a time, when adding it.
 *
 * Variables are global, and the widget follows when a script changes one. Sliders and properties are for whole
 * numbers, unless the variable, range or step isn't one. Scripts run globally, and may add or remove any widget, even
 * the one that ran them. When one fails, NK_CONSOLE_TCL_ERROR gets the error.
 *
 * `focus`, `page`, `navigate` and `window` work with any widget, even those that weren't added with Tcl, which is
 * useful for tests. With more than one window open, they use the focused one.
 *
 * The console and the interpreter can be freed in any order, but not from within a script.
 */

#ifndef MICROTCL_MAJOR_VERSION
#include "MicroTCL.h"
#endif

#ifdef MICROTCL_NO_FLOAT
#error "nuklear_console_tcl.h needs MicroTCL without MICROTCL_NO_FLOAT"
#endif

#ifndef NK_CONSOLE_TCL_TEXT_SIZE
/**
 * The most bytes that a textedit can hold, including the null terminator.
 */
#define NK_CONSOLE_TCL_TEXT_SIZE 256
#endif

#ifndef NK_CONSOLE_TCL_ERROR
/**
 * Called when a widget's script fails. Defaults to showing the error as a message.
 *
 * @param console The widget that was given to nk_console_tcl().
 * @param error The error, and where it is.
 */
#define NK_CONSOLE_TCL_ERROR(console, error) nk_console_show_message(console, error)
#endif

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Add the `console` command to an interpreter, to add widgets to the console.
 *
 * @param parent The console, or a widget in it like a button, that the widgets are added to.
 * @param tcl The interpreter.
 *
 * @return nk_true on success, or nk_false when out of memory.
 */
NK_API nk_bool nk_console_tcl(nk_console* parent, TCL* tcl);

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

/** Separates the items of a combobox, as they can have any other character. */
#define NK_CONSOLE_TCL_SEPARATOR '\x1f'

struct nk_console_tcl_context;

/**
 * A widget that was added with Tcl, with what it points to. Freed with the widget.
 */
typedef struct nk_console_tcl_item {
    struct nk_console_tcl_context* context; /** NULL once the interpreter is gone. */
    struct nk_console_tcl_item* next;
    nk_console* widget;
    nk_console_render_event render; /** The widget's own render, which nk_console_tcl_render() wraps. */
    int id; /** The number in its name. */
    nk_bool deleted; /** Deleted by a script, though the widget may last until rendering finishes. */
    nk_bool back; /** Whether it's a button to go back. */
    char* command;
    char* variable; /** The name of its variable, starting with "::". */
    char* last; /** The variable when it was last read or set, to find when a script changes it. */
    int value_int; /** The value of a checkbox, combobox, or number. */
    float value_float;
    nk_bool value_bool;
    char* text; /** The value of a textedit. */
    char* items_text; /** The items of a combobox, separated by NK_CONSOLE_TCL_SEPARATOR. */
    char** items;
    int item_count;
} nk_console_tcl_item;

typedef struct nk_console_tcl_context {
    TCL* tcl;
    nk_console* parent; /** Where the widgets are added, or NULL once it's freed. */
    nk_console_tcl_item* items;
    int last_id;
    int current; /** The item that a body is adding to, or 0 for the parent. */
    int depth; /** How many calls are using the context, so that it isn't freed under them. */
    nk_bool closed; /** Whether the command was deleted. */
} nk_console_tcl_context;

/**
 * The options that a command was given, which are NULL when it wasn't.
 */
typedef struct nk_console_tcl_options {
    const char* command;
    const char* label;
    const char* tooltip;
    const char* step;
    int disabled; /** -1 when not given. */
    int visible; /** -1 when not given. */
    int expanded; /** -1 when not given. */
} nk_console_tcl_options;

/**
 * Copy a string, with a prefix.
 */
static char* nk_console_tcl_copy(const char* prefix, const char* text) {
    int prefix_length = nk_strlen(prefix);
    int length = nk_strlen(text);
    char* copy = (char*)nk_console_malloc(nk_handle_id(0), NULL, (nk_size)(prefix_length + length + 1));
    if (copy != NULL) {
        NK_MEMCPY(copy, prefix, (nk_size)prefix_length);
        NK_MEMCPY(copy + prefix_length, text, (nk_size)length);
        copy[prefix_length + length] = '\0';
    }
    return copy;
}

static void nk_console_tcl_item_free(nk_console_tcl_item* item) {
    nk_console_mfree(nk_handle_id(0), item->command);
    nk_console_mfree(nk_handle_id(0), item->variable);
    nk_console_mfree(nk_handle_id(0), item->last);
    nk_console_mfree(nk_handle_id(0), item->text);
    nk_console_mfree(nk_handle_id(0), item->items_text);
    TCL_Free(item->items);
    nk_console_mfree(nk_handle_id(0), item);
}

/**
 * Free the item along with its widget.
 */
static void nk_console_tcl_item_destroyed(nk_console* widget, void* user_data) {
    NK_UNUSED(widget);
    nk_console_tcl_item* item = (nk_console_tcl_item*)user_data;
    if (item->context != NULL) {
        nk_console_tcl_item** link = &item->context->items;
        while (*link != item) {
            link = &(*link)->next;
        }
        *link = item->next;
    }
    nk_console_tcl_item_free(item);
}

/**
 * Get a widget's item, or NULL when it wasn't added with Tcl.
 */
static nk_console_tcl_item* nk_console_tcl_item_of(nk_console* widget) {
    for (size_t i = 0; i < cvector_size(widget->events); i++) {
        if (widget->events[i].callback == &nk_console_tcl_item_destroyed) {
            return (nk_console_tcl_item*)widget->events[i].user_data;
        }
    }
    return NULL;
}

/**
 * Find an item by its number, as a script may have deleted it. Returns NULL if so.
 */
static nk_console_tcl_item* nk_console_tcl_find(nk_console_tcl_context* context, int id) {
    for (nk_console_tcl_item* item = context->items; item != NULL; item = item->next) {
        if (item->id == id && !item->deleted) {
            return item;
        }
    }
    return NULL;
}

/**
 * Find an item by its name, like `widget1`, or set an error.
 */
static nk_console_tcl_item* nk_console_tcl_find_name(nk_console_tcl_context* context, const char* name) {
    if (NK_STRNCMP(name, "widget", 6) == 0) {
        int id = 0;
        if (TCL_ParseInt(context->tcl, name + 6, &id) == TCL_OK) {
            nk_console_tcl_item* item = nk_console_tcl_find(context, id);
            if (item != NULL) {
                return item;
            }
        }
    }
    TCL_Error(context->tcl, "no widget \"%s\"", name);
    return NULL;
}

/**
 * Delete all the widgets. They may last until rendering finishes.
 */
static void nk_console_tcl_clear(nk_console_tcl_context* context) {
    // Start over after each, as it may have freed others.
    nk_console_tcl_item* item = context->items;
    while (item != NULL) {
        if (item->deleted) {
            item = item->next;
            continue;
        }
        item->deleted = nk_true;
        nk_console_free(item->widget);
        item = context->items;
    }
}

static void nk_console_tcl_parent_destroyed(nk_console* parent, void* user_data) {
    NK_UNUSED(parent);
    ((nk_console_tcl_context*)user_data)->parent = NULL;
}

/**
 * Finish using the context, freeing it if the command was deleted in the meantime.
 */
static void nk_console_tcl_leave(nk_console_tcl_context* context) {
    if (--context->depth > 0 || !context->closed) {
        return;
    }
    if (context->parent != NULL) {
        nk_console_remove_event_handler(context->parent, NK_CONSOLE_EVENT_DESTROYED, &nk_console_tcl_parent_destroyed, context);
        nk_console_tcl_clear(context);
    }

    // The ones that last until rendering finishes don't have a context to go back to.
    for (nk_console_tcl_item* item = context->items; item != NULL; item = item->next) {
        item->context = NULL;
    }
    nk_console_mfree(nk_handle_id(0), context);
}

/**
 * Called when the command is deleted, like when the interpreter is closed.
 */
static void nk_console_tcl_deleted(void* userdata) {
    nk_console_tcl_context* context = (nk_console_tcl_context*)userdata;
    context->closed = nk_true;
    context->depth++;
    nk_console_tcl_leave(context);
}

/**
 * Set the item's variable to its value.
 */
static TCL_Result nk_console_tcl_store(nk_console_tcl_item* item) {
    TCL* tcl = item->context->tcl;
    TCL_Result result = TCL_OK;
    switch (item->widget->type) {
        case NK_CONSOLE_CHECKBOX:
            result = TCL_SetVarBoolean(tcl, item->variable, item->value_bool ? 1 : 0);
            break;
        case NK_CONSOLE_SLIDER_INT:
        case NK_CONSOLE_PROPERTY_INT:
            result = TCL_SetVarInt(tcl, item->variable, item->value_int);
            break;
        case NK_CONSOLE_SLIDER_FLOAT:
        case NK_CONSOLE_PROPERTY_FLOAT:
            result = TCL_SetVarFloat(tcl, item->variable, item->value_float);
            break;
        case NK_CONSOLE_COMBOBOX:
            result = TCL_SetVar(tcl, item->variable, item->items[item->value_int]);
            break;
        case NK_CONSOLE_TEXTEDIT:
            result = TCL_SetVar(tcl, item->variable, item->text);
            break;
        default:
            return TCL_OK;
    }
    if (result == TCL_OK) {
        const char* value = TCL_GetVar(tcl, item->variable);
        nk_console_string_set(&item->last, value != NULL ? value : "", 0);
    }
    return result;
}

/**
 * Set the item's value to its variable, when a script changed it. Values that don't fit the widget are ignored,
 * other than numbers beyond its range, which are brought within it.
 */
static void nk_console_tcl_load(nk_console_tcl_item* item) {
    TCL* tcl = item->context->tcl;
    const char* text = item->variable != NULL ? TCL_GetVar(tcl, item->variable) : NULL;
    if (text == NULL || (item->last != NULL && NK_STRCMP(text, item->last) == 0) || !nk_console_string_set(&item->last, text, 0)) {
        return;
    }

    // Parse the copy, as an error could free the variable's own.
    text = item->last;
    switch (item->widget->type) {
        case NK_CONSOLE_CHECKBOX: {
            int value = 0;
            if (TCL_ParseBoolean(tcl, text, &value) == TCL_OK) {
                item->value_bool = value ? nk_true : nk_false;
            }
        } break;
        case NK_CONSOLE_SLIDER_INT:
        case NK_CONSOLE_PROPERTY_INT: {
            nk_console_property_data* data = (nk_console_property_data*)item->widget->data;
            float number = 0;
            int value = 0;
            if (TCL_ParseInt(tcl, text, &value) != TCL_OK) {
                // Take the whole part of others, like 1.5, within what fits in an integer.
                if (TCL_ParseFloat(tcl, text, &number) != TCL_OK || !(number > -1000000000.0f && number < 1000000000.0f)) {
                    return;
                }
                value = (int)number;
            }
            item->value_int = NK_CLAMP(data->min_int, value, data->max_int);
            if (item->value_int != value) {
                nk_console_tcl_store(item);
            }
        } break;
        case NK_CONSOLE_SLIDER_FLOAT:
        case NK_CONSOLE_PROPERTY_FLOAT: {
            nk_console_property_data* data = (nk_console_property_data*)item->widget->data;
            float value = 0;
            // The comparison is false for NaN.
            if (TCL_ParseFloat(tcl, text, &value) != TCL_OK || !(value <= 0 || value >= 0)) {
                return;
            }
            item->value_float = NK_CLAMP(data->min_float, value, data->max_float);
            if (item->value_float < value || item->value_float > value) {
                nk_console_tcl_store(item);
            }
        } break;
        case NK_CONSOLE_COMBOBOX:
            for (int i = 0; i < item->item_count; i++) {
                if (NK_STRCMP(text, item->items[i]) == 0) {
                    item->value_int = i;
                    break;
                }
            }
            break;
        case NK_CONSOLE_TEXTEDIT: {
            int length = nk_strlen(text);
            if (length > NK_CONSOLE_TCL_TEXT_SIZE - 1) {
                // Don't cut a character that has more than one byte.
                length = NK_CONSOLE_TCL_TEXT_SIZE - 1;
                while (length > 0 && ((unsigned char)text[length] & 0xC0) == 0x80) {
                    length--;
                }
            }
            NK_MEMCPY(item->text, text, (nk_size)length);
            item->text[length] = '\0';
        } break;
        default:
            break;
    }
}

/**
 * Render the widget, after getting its variable.
 */
static struct nk_rect nk_console_tcl_render(nk_console* widget) {
    nk_console_tcl_item* item = nk_console_tcl_item_of(widget);
    if (item->context != NULL) {
        nk_console_tcl_load(item);
    }
    return item->render(widget);
}

/**
 * Run a widget's script when it's clicked or changed.
 */
static void nk_console_tcl_event(nk_console* widget, void* user_data) {
    nk_console_tcl_item* item = (nk_console_tcl_item*)user_data;
    nk_console_tcl_context* context = item->context;
    if (context == NULL) {
        return;
    }
    if (item->variable != NULL) {
        nk_console_tcl_store(item);
    }

    // The script may delete the widget, its item, or even the command, so look for them again after it.
    int id = item->id;
    int current = context->current;
    context->depth++;
    context->current = 0;
    if (item->command != NULL) {
        // Rendering may be within a procedure, like when a command renders a frame, so go to the global scope.
        const char* argv[3];
        argv[0] = "uplevel";
        argv[1] = "#0";
        argv[2] = item->command;
        if (TCL_Call(context->tcl, 3, argv) == TCL_ERROR && context->parent != NULL) {
            char error[NK_CONSOLE_MESSAGE_MAX_LENGTH + 1];
            TCL_FormatError(context->tcl, error, sizeof(error));
            NK_CONSOLE_TCL_ERROR(context->parent, error);
        }
    }
    context->current = current;

    item = context->closed ? NULL : nk_console_tcl_find(context, id);
    if (item != NULL && item->back) {
        nk_console_button_back(widget, NULL);
    }
    else if (item != NULL && widget->type == NK_CONSOLE_BUTTON && widget->children != NULL) {
        nk_console_set_active_parent(widget);
    }
    nk_console_tcl_leave(context);
}

/**
 * Get the options at the end of a command.
 */
static TCL_Result nk_console_tcl_parse_options(TCL* tcl, int argc, const char* argv[], nk_console_tcl_options* options) {
    nk_zero(options, sizeof(nk_console_tcl_options));
    options->disabled = options->visible = options->expanded = -1;
    for (int i = 0; i < argc; i += 2) {
        const char** text = NULL;
        int* boolean = NULL;
        if (NK_STRCMP(argv[i], "-command") == 0) {
            text = &options->command;
        }
        else if (NK_STRCMP(argv[i], "-label") == 0) {
            text = &options->label;
        }
        else if (NK_STRCMP(argv[i], "-tooltip") == 0) {
            text = &options->tooltip;
        }
        else if (NK_STRCMP(argv[i], "-step") == 0) {
            text = &options->step;
        }
        else if (NK_STRCMP(argv[i], "-disabled") == 0) {
            boolean = &options->disabled;
        }
        else if (NK_STRCMP(argv[i], "-visible") == 0) {
            boolean = &options->visible;
        }
        else if (NK_STRCMP(argv[i], "-expanded") == 0) {
            boolean = &options->expanded;
        }
        else {
            return TCL_Error(tcl, "bad option \"%s\": must be -command, -disabled, -expanded, -label, -step, -tooltip, or -visible", argv[i]);
        }
        if (i + 1 >= argc) {
            return TCL_Error(tcl, "value for \"%s\" missing", argv[i]);
        }
        if (text != NULL) {
            *text = argv[i + 1];
        }
        else if (TCL_ParseBoolean(tcl, argv[i + 1], boolean) != TCL_OK) {
            return TCL_ERROR;
        }
    }
    return TCL_OK;
}

/**
 * Apply options to a widget.
 */
static TCL_Result nk_console_tcl_apply_options(nk_console_tcl_item* item, const nk_console_tcl_options* options) {
    TCL* tcl = item->context->tcl;
    nk_console* widget = item->widget;
    if (options->expanded >= 0 && widget->type != NK_CONSOLE_TREE) {
        return TCL_Error(tcl, "-expanded is only for a tree");
    }
    if (options->command != NULL && (widget->type == NK_CONSOLE_LABEL || widget->type == NK_CONSOLE_ROW)) {
        return TCL_Error(tcl, "-command isn't for a label or row");
    }
    if (options->label != NULL && widget->type == NK_CONSOLE_ROW) {
        return TCL_Error(tcl, "-label isn't for a row");
    }

    if (options->command != NULL && !nk_console_string_set(&item->command, options->command, 0)) {
        return TCL_Error(tcl, "out of memory");
    }
    if (options->tooltip != NULL) {
        nk_console_set_tooltip(widget, options->tooltip[0] != '\0' ? options->tooltip : NULL);
    }
    if (options->label != NULL) {
        if (widget->type == NK_CONSOLE_COMBOBOX) {
            nk_console_combobox_update(widget, options->label, item->items_text, NK_CONSOLE_TCL_SEPARATOR, &item->value_int);
        }
        else {
            nk_console_set_label(widget, options->label, 0);
        }
    }
    if (options->disabled >= 0) {
        nk_console_set_disabled(widget, options->disabled ? nk_true : nk_false);
    }
    if (options->visible >= 0) {
        widget->visible = options->visible ? nk_true : nk_false;
    }
    if (options->expanded >= 0) {
        nk_console_tree_set_expanded(widget, options->expanded ? nk_true : nk_false);
    }
    return TCL_OK;
}

/**
 * Run a script that adds widgets to the item.
 */
static TCL_Result nk_console_tcl_body(nk_console_tcl_context* context, int id, const char* body) {
    int current = context->current;
    context->current = id;
    TCL_Result result = TCL_Eval(context->tcl, body);
    context->current = current;

    // The script may have deleted the row, or the command.
    nk_console_tcl_item* item = context->closed ? NULL : nk_console_tcl_find(context, id);
    if (item != NULL && item->widget->type == NK_CONSOLE_ROW) {
        nk_console_row_end(item->widget);
    }
    return result;
}

/**
 * Create a slider or property, for whole numbers when all of its numbers are.
 */
static TCL_Result nk_console_tcl_create_number(nk_console_tcl_item* item, nk_console* parent, const char* label, const char* argv[], nk_bool slider, const char* step) {
    TCL* tcl = item->context->tcl;
    const char* value = TCL_GetVar(tcl, item->variable);
    int min_int = 0, max_int = 0, step_int = 1, value_int = 0;
    if (TCL_ParseInt(tcl, argv[0], &min_int) == TCL_OK && TCL_ParseInt(tcl, argv[1], &max_int) == TCL_OK &&
        (step == NULL || TCL_ParseInt(tcl, step, &step_int) == TCL_OK) &&
        (value == NULL || TCL_ParseInt(tcl, value, &value_int) == TCL_OK)) {
        if (max_int < min_int || step_int <= 0) {
            return TCL_Error(tcl, max_int < min_int ? "the maximum is less than the minimum" : "-step must be more than 0");
        }
        item->value_int = min_int;
        item->widget = slider ? nk_console_slider_int(parent, label, min_int, &item->value_int, max_int, step_int)
                              : nk_console_property_int(parent, label, min_int, &item->value_int, max_int, step_int, 1.0f);
        return TCL_OK;
    }

    float min_float = 0, max_float = 0, step_float = 0, value_float = 0;
    if (TCL_ParseFloat(tcl, argv[0], &min_float) != TCL_OK || TCL_ParseFloat(tcl, argv[1], &max_float) != TCL_OK) {
        return TCL_ERROR;
    }
    step_float = max_float > min_float ? (max_float - min_float) / 100.0f : 1.0f;
    if ((step != NULL && TCL_ParseFloat(tcl, step, &step_float) != TCL_OK) || (value != NULL && TCL_ParseFloat(tcl, value, &value_float) != TCL_OK)) {
        return TCL_ERROR;
    }
    // These are also false for NaN.
    if (!(max_float >= min_float) || !(step_float > 0)) {
        return TCL_Error(tcl, !(max_float >= min_float) ? "the maximum is less than the minimum" : "-step must be more than 0");
    }
    item->value_float = min_float;
    item->widget = slider ? nk_console_slider_float(parent, label, min_float, &item->value_float, max_float, step_float)
                          : nk_console_property_float(parent, label, min_float, &item->value_float, max_float, step_float, step_float);
    return TCL_OK;
}

/**
 * Create a combobox from a list.
 */
static TCL_Result nk_console_tcl_create_combobox(nk_console_tcl_item* item, nk_console* parent, const char* label, const char* list) {
    TCL* tcl = item->context->tcl;
    item->items = TCL_SplitList(tcl, list, &item->item_count);
    if (item->items == NULL) {
        return TCL_ERROR;
    }
    if (item->item_count == 0) {
        return TCL_Error(tcl, "a combobox needs items");
    }

    // Join them, without any separators that they contain.
    nk_size size = 0;
    for (int i = 0; i < item->item_count; i++) {
        size += (nk_size)nk_strlen(item->items[i]) + 1;
    }
    char* text = item->items_text = (char*)nk_console_malloc(nk_handle_id(0), NULL, size);
    if (text == NULL) {
        return TCL_Error(tcl, "out of memory");
    }
    for (int i = 0; i < item->item_count; i++) {
        for (const char* c = item->items[i]; *c != '\0'; c++) {
            *text++ = *c == NK_CONSOLE_TCL_SEPARATOR ? ' ' : *c;
        }
        *text++ = i + 1 < item->item_count ? NK_CONSOLE_TCL_SEPARATOR : '\0';
    }
    item->widget = nk_console_combobox(parent, label, item->items_text, NK_CONSOLE_TCL_SEPARATOR, &item->value_int);
    return TCL_OK;
}

/** How each kind of widget is added. */
typedef struct nk_console_tcl_kind {
    const char* name;
    nk_console_widget_type type;
    int minimum; /** How many arguments it needs. */
    int maximum; /** How many it can have before the options. */
    const char* usage;
} nk_console_tcl_kind;

/**
 * Create the widget for an item.
 */
static TCL_Result nk_console_tcl_create(nk_console_tcl_item* item, const nk_console_tcl_kind* kind, nk_console* parent, const char* label, const char* argv[], const nk_console_tcl_options* options) {
    TCL* tcl = item->context->tcl;
    switch (kind->type) {
        case NK_CONSOLE_LABEL: item->widget = nk_console_label(parent, label); break;
        case NK_CONSOLE_BUTTON: item->widget = nk_console_button(parent, label); break;
        case NK_CONSOLE_TREE: item->widget = nk_console_tree(parent, label, nk_false); break;
        case NK_CONSOLE_ROW: item->widget = nk_console_row_begin(parent); break;
        case NK_CONSOLE_CHECKBOX: item->widget = nk_console_checkbox(parent, label, &item->value_bool); break;
        case NK_CONSOLE_SLIDER_INT:
        case NK_CONSOLE_PROPERTY_INT:
            if (nk_console_tcl_create_number(item, parent, label, argv + 2, kind->type == NK_CONSOLE_SLIDER_INT, options->step) != TCL_OK) {
                return TCL_ERROR;
            }
            break;
        case NK_CONSOLE_COMBOBOX:
            if (nk_console_tcl_create_combobox(item, parent, label, argv[2]) != TCL_OK) {
                return TCL_ERROR;
            }
            break;
        case NK_CONSOLE_TEXTEDIT:
            item->text = (char*)nk_console_malloc(nk_handle_id(0), NULL, NK_CONSOLE_TCL_TEXT_SIZE);
            if (item->text != NULL) {
                item->text[0] = '\0';
                item->widget = nk_console_textedit(parent, label, item->text, NK_CONSOLE_TCL_TEXT_SIZE);
            }
            break;
        default: break;
    }
    return item->widget != NULL ? TCL_OK : TCL_Error(tcl, "out of memory");
}

/**
 * Add a widget, with the arguments after its kind.
 */
static TCL_Result nk_console_tcl_add(nk_console_tcl_context* context, const nk_console_tcl_kind* kind, int argc, const char* argv[]) {
    TCL* tcl = context->tcl;

    // Options come in pairs, so an odd argument before them is the optional one.
    int count = kind->minimum;
    if (argc >= count && (argc - count) % 2 != 0 && kind->maximum > count) {
        count++;
    }
    if (argc < count) {
        return TCL_WrongArgs(tcl, kind->usage);
    }
    nk_console_tcl_options options;
    if (nk_console_tcl_parse_options(tcl, argc - count, argv + count, &options) != TCL_OK) {
        return TCL_ERROR;
    }
    if (options.step != NULL && kind->type != NK_CONSOLE_SLIDER_INT && kind->type != NK_CONSOLE_PROPERTY_INT) {
        return TCL_Error(tcl, "-step is only for a slider or property");
    }

    // Find where to add it, as a script could have deleted that.
    nk_console_tcl_item* container = context->current != 0 ? nk_console_tcl_find(context, context->current) : NULL;
    if (context->current != 0 && container == NULL) {
        return TCL_Error(tcl, "the widget to add to was deleted");
    }
    nk_console* parent = container != NULL ? container->widget : context->parent;

    nk_console_tcl_item* item = (nk_console_tcl_item*)nk_console_malloc(nk_handle_id(0), NULL, sizeof(nk_console_tcl_item));
    if (item == NULL) {
        return TCL_Error(tcl, "out of memory");
    }
    nk_zero(item, sizeof(nk_console_tcl_item));
    item->context = context;
    item->back = NK_STRCMP(kind->name, "back") == 0;

    // The label, script and variable.
    const char* body = NULL;
    const char* label = NULL;
    if (kind->type == NK_CONSOLE_ROW) {
        body = argv[0];
    }
    else {
        label = count > 0 ? argv[0] : "Back";
        if (kind->type == NK_CONSOLE_TREE || NK_STRCMP(kind->name, "menu") == 0) {
            body = argv[1];
        }
        else if (kind->type == NK_CONSOLE_BUTTON && count > 1 && options.command == NULL) {
            options.command = argv[1];
        }
        else if (kind->type != NK_CONSOLE_BUTTON && kind->type != NK_CONSOLE_LABEL) {
            // Variables are always global, even when added within a procedure.
            item->variable = nk_console_tcl_copy(NK_STRNCMP(argv[1], "::", 2) == 0 ? "" : "::", argv[1]);
            if (item->variable == NULL) {
                nk_console_tcl_item_free(item);
                return TCL_Error(tcl, "out of memory");
            }
        }
    }
    if (nk_console_tcl_create(item, kind, parent, label, argv, &options) != TCL_OK) {
        nk_console_tcl_item_free(item);
        return TCL_ERROR;
    }

    // From here on, the item is freed with the widget.
    int id = item->id = ++context->last_id;
    item->next = context->items;
    context->items = item;
    item->render = item->widget->render;
    item->widget->render = &nk_console_tcl_render;
    nk_console_add_event_handler(item->widget, NK_CONSOLE_EVENT_DESTROYED, &nk_console_tcl_item_destroyed, item, NULL);

    // Start with the variable's value, or give it one.
    TCL_Result result = TCL_OK;
    if (item->variable != NULL) {
        nk_console_tcl_load(item);
        if (TCL_GetVar(tcl, item->variable) == NULL) {
            result = nk_console_tcl_store(item);
        }
    }
    if (result == TCL_OK) {
        result = nk_console_tcl_apply_options(item, &options);
    }
    if (kind->type != NK_CONSOLE_ROW && kind->type != NK_CONSOLE_LABEL) {
        nk_console_add_event_handler(item->widget, kind->type == NK_CONSOLE_BUTTON ? NK_CONSOLE_EVENT_CLICKED : NK_CONSOLE_EVENT_CHANGED, &nk_console_tcl_event, item, NULL);
    }
    if (result == TCL_OK && body != NULL) {
        result = nk_console_tcl_body(context, id, body);
    }
    if (context->closed) {
        return result;
    }
    if (result != TCL_OK) {
        // Don't leave half of it.
        item = nk_console_tcl_find(context, id);
        if (item != NULL) {
            item->deleted = nk_true;
            nk_console_free(item->widget);
        }
        return result;
    }
    return TCL_SetResultFormat(tcl, "widget%d", id);
}

/**
 * Set the result to a widget's label, or nothing.
 */
static TCL_Result nk_console_tcl_label(TCL* tcl, nk_console* widget) {
    const char* label = widget != NULL ? nk_console_get_label(widget) : NULL;
    if (label == NULL) {
        return TCL_SetResult(tcl, "");
    }

    // With nk_console_set_label_static(), the label may only be the start of its text.
    int length = widget->label_length > 0 ? widget->label_length : nk_strlen(label);
    return TCL_SetResultFormat(tcl, "%.*s", length, label);
}

static TCL_Result nk_console_tcl_run(nk_console_tcl_context* context, int argc, const char* argv[]) {
    static const nk_console_tcl_kind kinds[] = {
        {"label", NK_CONSOLE_LABEL, 1, 1, "console label text ?option value ...?"},
        {"button", NK_CONSOLE_BUTTON, 1, 2, "console button text ?script? ?option value ...?"},
        {"menu", NK_CONSOLE_BUTTON, 2, 2, "console menu text body ?option value ...?"},
        {"back", NK_CONSOLE_BUTTON, 0, 1, "console back ?text? ?option value ...?"},
        {"tree", NK_CONSOLE_TREE, 2, 2, "console tree text body ?option value ...?"},
        {"row", NK_CONSOLE_ROW, 1, 1, "console row body ?option value ...?"},
        {"checkbox", NK_CONSOLE_CHECKBOX, 2, 2, "console checkbox text variable ?option value ...?"},
        {"slider", NK_CONSOLE_SLIDER_INT, 4, 4, "console slider text variable min max ?option value ...?"},
        {"property", NK_CONSOLE_PROPERTY_INT, 4, 4, "console property text variable min max ?option value ...?"},
        {"combobox", NK_CONSOLE_COMBOBOX, 3, 3, "console combobox text variable items ?option value ...?"},
        {"textedit", NK_CONSOLE_TEXTEDIT, 2, 2, "console textedit text variable ?option value ...?"},
    };
    TCL* tcl = context->tcl;
    if (argc < 2) {
        return TCL_WrongArgs(tcl, "console command ?arg ...?");
    }
    if (context->parent == NULL) {
        return TCL_Error(tcl, "the console was freed");
    }

    const char* name = argv[1];
    for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); i++) {
        if (NK_STRCMP(name, kinds[i].name) == 0) {
            return nk_console_tcl_add(context, &kinds[i], argc - 2, argv + 2);
        }
    }
    if (NK_STRCMP(name, "message") == 0) {
        if (argc != 3) {
            return TCL_WrongArgs(tcl, "console message text");
        }
        nk_console_show_message(context->parent, argv[2]);
        return TCL_SetResult(tcl, "");
    }
    if (NK_STRCMP(name, "clear") == 0) {
        if (argc != 2) {
            return TCL_WrongArgs(tcl, "console clear");
        }
        nk_console_tcl_clear(context);
        return TCL_SetResult(tcl, "");
    }
    if (NK_STRCMP(name, "add") == 0) {
        if (argc != 4) {
            return TCL_WrongArgs(tcl, "console add widget body");
        }
        nk_console_tcl_item* item = nk_console_tcl_find_name(context, argv[2]);
        if (item == NULL) {
            return TCL_ERROR;
        }
        if (item->back || (item->widget->type != NK_CONSOLE_BUTTON && item->widget->type != NK_CONSOLE_TREE && item->widget->type != NK_CONSOLE_ROW)) {
            return TCL_Error(tcl, "can't add widgets to \"%s\"", argv[2]);
        }
        return nk_console_tcl_body(context, item->id, argv[3]);
    }
    if (NK_STRCMP(name, "configure") == 0) {
        if (argc < 3) {
            return TCL_WrongArgs(tcl, "console configure widget ?option value ...?");
        }
        nk_console_tcl_options options;
        nk_console_tcl_item* item = nk_console_tcl_find_name(context, argv[2]);
        if (item == NULL || nk_console_tcl_parse_options(tcl, argc - 3, argv + 3, &options) != TCL_OK) {
            return TCL_ERROR;
        }
        if (options.step != NULL) {
            return TCL_Error(tcl, "-step can only be set when adding the widget");
        }
        if (nk_console_tcl_apply_options(item, &options) != TCL_OK) {
            return TCL_ERROR;
        }
        return TCL_SetResult(tcl, "");
    }
    if (NK_STRCMP(name, "delete") == 0) {
        if (argc != 3) {
            return TCL_WrongArgs(tcl, "console delete widget");
        }
        nk_console_tcl_item* item = nk_console_tcl_find_name(context, argv[2]);
        if (item == NULL) {
            return TCL_ERROR;
        }
        item->deleted = nk_true;
        nk_console_free(item->widget);
        return TCL_SetResult(tcl, "");
    }

    // Where the focus is, across the whole console.
    nk_console* top = nk_console_window_main(context->parent);
    nk_console* window = nk_console_focused_window(top);
    if (NK_STRCMP(name, "focus") == 0) {
        return argc != 2 ? TCL_WrongArgs(tcl, "console focus") : nk_console_tcl_label(tcl, nk_console_get_focused(top));
    }
    if (NK_STRCMP(name, "page") == 0) {
        nk_console* page = nk_console_active_parent(window);
        return argc != 2 ? TCL_WrongArgs(tcl, "console page") : nk_console_tcl_label(tcl, page == window ? NULL : page);
    }
    if (NK_STRCMP(name, "window") == 0) {
        return argc != 2 ? TCL_WrongArgs(tcl, "console window") : nk_console_tcl_label(tcl, window == top ? NULL : window);
    }
    if (NK_STRCMP(name, "navigate") == 0) {
        if (argc != 3) {
            return TCL_WrongArgs(tcl, "console navigate path");
        }
        return nk_console_navigate_to_path(window, argv[2]) ? TCL_SetResult(tcl, "") : TCL_Error(tcl, "there's no menu at \"%s\"", argv[2]);
    }
    return TCL_Error(tcl, "bad command \"%s\": must be add, back, button, checkbox, clear, combobox, configure, delete, focus, label, menu, message, navigate, page, property, row, slider, textedit, tree, or window", name);
}

/**
 * The `console` command.
 */
static TCL_Result nk_console_tcl_command(TCL* tcl, int argc, const char* argv[], void* userdata) {
    NK_UNUSED(tcl);
    nk_console_tcl_context* context = (nk_console_tcl_context*)userdata;
    context->depth++;
    TCL_Result result = nk_console_tcl_run(context, argc, argv);
    nk_console_tcl_leave(context);
    return result;
}

NK_API nk_bool nk_console_tcl(nk_console* parent, TCL* tcl) {
    NK_ASSERT(parent != NULL);
    NK_ASSERT(tcl != NULL);
    nk_console_tcl_context* context = (nk_console_tcl_context*)nk_console_malloc(nk_handle_id(0), NULL, sizeof(nk_console_tcl_context));
    if (context == NULL) {
        return nk_false;
    }
    nk_zero(context, sizeof(nk_console_tcl_context));
    context->tcl = tcl;
    context->parent = parent;
    if (TCL_CreateCommand(tcl, "console", &nk_console_tcl_command, context, &nk_console_tcl_deleted) != TCL_OK) {
        nk_console_mfree(nk_handle_id(0), context);
        return nk_false;
    }
    nk_console_add_event_handler(parent, NK_CONSOLE_EVENT_DESTROYED, &nk_console_tcl_parent_destroyed, context, NULL);
    return nk_true;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_TCL_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
