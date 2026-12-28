#ifndef NK_CONSOLE_H__
#define NK_CONSOLE_H__

#include "nuklear_console_gamepad_stub.h"

struct nk_console;
struct nk_console_event_handler;

/**
 * The type of events that can be triggered.
 *
 * @see nk_console_add_event()
 */
typedef enum {
    NK_CONSOLE_EVENT_DESTROYED, /** Triggered when the widget is destroyed. */
    NK_CONSOLE_EVENT_CHANGED, /** Triggered when the value for the widget is changed. */
    NK_CONSOLE_EVENT_CLICKED, /** Triggered when the widget is clicked. */
    NK_CONSOLE_EVENT_POST_RENDER_ONCE, /** Triggered after all the widgets have rendered, and the event is removed. */
    NK_CONSOLE_EVENT_PRE_PARENT_RENDER, /** Triggered before the parent widget is rendered. */
    NK_CONSOLE_EVENT_FOCUS, /** Triggered when the widget gains focus/becomes the active widget. */
    NK_CONSOLE_EVENT_BLUR, /** Triggered when the widget loses focus/is no longer the active widget. */
    NK_CONSOLE_EVENT_BACK, /** Triggered on the active parent widget when the user navigates back. */
} nk_console_event_type;

/**
 * Event handler for a console widget.
 *
 * @param widget The widget that was acted upon.
 * @param user_data Custom user data that is associated with the event.
 *
 * @see nk_console_add_event()
 * @see nk_console_add_event_handler()
 * @see nk_console_trigger_event()
 */
typedef void (*nk_console_event)(struct nk_console* widget, void* user_data);

typedef struct nk_console_event_handler {
    nk_console_event_type type; /** The type of event this handler is for. */
    nk_console_event callback; /** Invoked when this handler is triggered. */
    void* user_data; /** Passed to both 'callback' and 'destructor'. */
    nk_console_event destructor; /** Invoked when this handler is destroyed or overwritten. */
    struct nk_console* widget; /** The widget passed to 'callback' for NK_CONSOLE_EVENT_POST_RENDER_ONCE, which is stored on the top-level console. */
} nk_console_event_handler;

/**
 * A callback to render the given widget.
 *
 * @param widget The widget that is being rendered.
 *
 * @return The bounds of the widget.
 */
typedef struct nk_rect (*nk_console_render_event)(struct nk_console* widget);

typedef enum {
    NK_CONSOLE_UNKNOWN,
    NK_CONSOLE_PARENT,
    NK_CONSOLE_LABEL,
    NK_CONSOLE_BUTTON,
    NK_CONSOLE_CHECKBOX,
    NK_CONSOLE_PROGRESS,
    NK_CONSOLE_COMBOBOX,
    NK_CONSOLE_PROPERTY_INT,
    NK_CONSOLE_PROPERTY_FLOAT,
    NK_CONSOLE_SLIDER_INT,
    NK_CONSOLE_SLIDER_FLOAT,
    NK_CONSOLE_ROW,
    NK_CONSOLE_TEXTEDIT,
    NK_CONSOLE_TEXTEDIT_TEXT,
    NK_CONSOLE_FILE,
    NK_CONSOLE_IMAGE,
    NK_CONSOLE_SPACING,
    NK_CONSOLE_COLOR,
    NK_CONSOLE_INPUT,
    NK_CONSOLE_INPUT_ACTIVE,

    NK_CONSOLE_RADIO,
    NK_CONSOLE_KNOB_INT,
    NK_CONSOLE_KNOB_FLOAT,
    NK_CONSOLE_RULE_HORIZONTAL,
    NK_CONSOLE_TREE,
    NK_CONSOLE_LIST_VIEW,
    NK_CONSOLE_CHART,
    NK_CONSOLE_TABS,
    NK_CONSOLE_TAB,
    NK_CONSOLE_DATE,
    NK_CONSOLE_TIME,
    NK_CONSOLE_WINDOW,

    NK_CONSOLE_LAST, /** The number of widget types. Add new types before this one. */
} nk_console_widget_type;

#ifndef NK_CONSOLE_MESSAGE_MAX_LENGTH
/**
 * Maximum number of characters stored per message (excluding null terminator).
 * Define this before including nuklear_console.h to override the default.
 */
#define NK_CONSOLE_MESSAGE_MAX_LENGTH 255
#endif

typedef struct nk_console_message {
    char text[NK_CONSOLE_MESSAGE_MAX_LENGTH + 1];
    float duration;
    float scroll_x;
    /**
     * Whether this message slides in and out. Decided once, when the message is
     * queued, so that it can never switch mid-flight and teleport across the screen.
     */
    nk_bool animate;
} nk_console_message;

/**
 * Indicates which screen edge a message slides in from.
 *
 * @see nk_console_set_message_position()
 * @see nk_console_get_message_position()
 */
typedef enum {
    NK_CONSOLE_MESSAGE_POSITION_BOTTOM = 0, /** Slide in from the bottom of the screen (default). */
    NK_CONSOLE_MESSAGE_POSITION_TOP, /** Slide in from the top edge. */
    NK_CONSOLE_MESSAGE_POSITION_LEFT, /** Slide in from the left edge. */
    NK_CONSOLE_MESSAGE_POSITION_RIGHT, /** Slide in from the right edge. */
} nk_console_message_position;

typedef struct nk_console {
    nk_console_widget_type type;
    const char* label; /** The displayed label. Assigning it directly doesn't copy the string. @see nk_console_set_label() */
    int label_length;
    nk_flags alignment;

    nk_bool selectable; /** Whether or not the widget can be selected. */
    nk_bool disabled; /** Whether or not the widget is currently disabled. */
    nk_bool visible; /** When false, the widget will not be displayed. Only ever set by the user. */
    nk_bool hidden; /** Internal: set by the widget's container, like a Tab or Tree, when it hides the widget. */
    struct nk_console* container; /** Internal: the widget that shows this widget, like a Tab, Tree or List View. The widget is hidden while its container is. */
    int columns; /** When set, will determine how many dynamic columns to set to for the active row. */
    int height; /** When set, will determine the height of the row. */
    const char* tooltip; /** The displayed tooltip. Assigning it directly doesn't copy the string. @see nk_console_set_tooltip() */
    char* label_copy; /** Internal: the widget's own copy of its label, if any. */
    char* tooltip_copy; /** Internal: the widget's own copy of its tooltip, if any. */
    void* data; /** Widget-specific data */

    struct nk_console* parent;
    struct nk_context* ctx;
    struct nk_console** children;
    struct nk_console* activeWidget;

    // Events
    nk_console_event_handler* events; /** Events handled for the widget. */
    nk_console_render_event render; /** Render the widget. */

    // Styles
    const struct nk_style* style; /** When set, the style used to render this widget and its children. NULL inherits the parent's style, falling back to the context's own ctx->style. The caller keeps ownership, and the style must outlive the widget. @see nk_console_set_style() */
    nk_bool style_inherits; /** When true, the widget's children inherit its style. When false, the style applies to the widget only. Defaults to true. @see nk_console_set_style_inherits() */
} nk_console;

typedef struct nk_console_top_data {
    nk_console* active_parent; /** The parent that is currently being displayed. */
    nk_bool input_processed; /** Whether or not user input has been processed. */
    nk_bool scrollbar_hidden; /** True when the content fits, so the scrollbar is hidden. @see nk_console_render_window() */
    nk_console* scroll_to_widget; /** When set, the render loop scrolls the window to this widget's bounds. @see nk_console_set_active_parent() */

    /**
     * Message queue that is to be shown.
     */
    struct nk_console_message* messages;

    /**
     * When set, will determine where messages should appear on the screen.
     */
    struct nk_rect message_bounds;

    /**
     * Which screen edge messages slide in from.
     *
     * @see nk_console_set_message_position()
     * @see nk_console_get_message_position()
     */
    nk_console_message_position message_position;

    /**
     * True once a positive delta time has been observed, meaning the backend
     * provides timing and messages can animate. Keeps message positioning
     * stable on frames that report a zero delta (e.g. SDL's millisecond tick
     * resolution at high frame rates), and disables the slide animation
     * entirely on backends without timing.
     */
    nk_bool message_time_observed;

    /**
     * The gamepad system to use for gamepad input.
     *
     * @see nk_console_get_gamepads()
     * @see nk_console_set_gamepads()
     */
    struct nk_gamepads* gamepads;

    /**
     * Which gamepad number to use for input. -1 means any/all gamepads.
     *
     * @see nk_console_set_gamepad_num()
     * @see nk_console_get_gamepad_num()
     */
    int gamepad_num;

    /**
     * Custom user data. This is only applied to the top-level console.
     *
     * @see nk_console_user_data()
     * @see nk_console_set_user_data()
     */
    void* user_data;

    float up_down_hold_timer; /** Total time up/down has been held continuously, used for acceleration. */
    float up_down_repeat_timer; /** Time accumulator since the last repeated up/down move. */

    /** State for one analog axis navigation channel (up/down or left/right). */
    struct nk_console_axis_channel {
        float timer; /** Repeat accumulator. -1 when inactive. */
        float hold_timer; /** Total active hold time, drives acceleration. */
    } axis_ud, axis_lr;

    nk_bool axis_up_fired; /** True this frame if an axis fired an up event. */
    nk_bool axis_down_fired; /** True this frame if an axis fired a down event. */
    nk_bool axis_left_fired; /** True this frame if an axis fired a left event. */
    nk_bool axis_right_fired; /** True this frame if an axis fired a right event. */

    nk_bool drag_scroll_active; /** True when a drag-scroll gesture is in progress. */
    nk_bool drag_scroll_initiated; /** True when the drag started from the content area (not scrollbar). */
    struct nk_vec2 drag_scroll_origin; /** Mouse position when the drag started. */
    nk_uint drag_scroll_start_x; /** Window scroll X at drag start. */
    nk_uint drag_scroll_start_y; /** Window scroll Y at drag start. */
    nk_uint drag_scroll_max_x; /** Maximum scroll X, updated each frame after render. */
    nk_uint drag_scroll_max_y; /** Maximum scroll Y, updated each frame after render. */

    float tooltip_scroll_x; /** Horizontal marquee offset for the active tooltip. */
    const char* tooltip_last; /** Pointer to the last tooltip shown; used to detect tooltip changes and reset scroll. */
    nk_bool tooltip_shown; /** True when a widget's tooltip was displayed this frame, which hides the status bar. */

    /**
     * Whether or not to show the status bar, which displays the controls for the active widget. Defaults to false.
     *
     * @see nk_console_set_status_bar()
     * @see nk_console_status_bar()
     */
    nk_bool status_bar;

    nk_hash window_name; /** Hashed name of the Nuklear window this was last rendered in. */

    // The following are only used on the main console. @see nk_console_window()
    struct nk_console** windows; /** The additional windows. */
    nk_console* focused_window; /** The additional window that receives input, or NULL for the main window. */
    nk_bool focus_changed; /** True for the rest of the frame when the focus changed to another window. */
    nk_bool windows_begun; /** True once the windows are prepared for the current frame. */
    int window_count; /** The number of windows created, used to name them. */
    nk_bool rendering; /** True while widgets are rendering in any window, so nk_console_free() defers releasing their memory. */
    struct nk_console** pending_free; /** Widgets freed while rendering, released once rendering finishes. @see nk_console_free() */
} nk_console_top_data;

#if defined(__cplusplus)
extern "C" {
#endif

/** @defgroup console Console lifecycle */
/** Initialize a top-level console for the given Nuklear context. @return The root console widget. */
NK_API nk_console* nk_console_init(struct nk_context* context);
/**
 * Free the console and all its children.
 *
 * Safe to call from event handlers while rendering: the widget is detached right away, and its memory is released once
 * rendering finishes. Windows are closed instead, as with nk_console_window_close(). The top-level console must not be
 * freed while it, or any of its windows, is rendering.
 */
NK_API void nk_console_free(nk_console* console);
/** Render the console inside the current Nuklear window. When using nk_console_window(), call nk_console_render_windows() after nk_end(). */
NK_API void nk_console_render(nk_console* console);
/** Render the console inside a new Nuklear window, along with any windows from nk_console_window(). @return The bounding rect of the rendered window. */
NK_API struct nk_rect nk_console_render_window(nk_console* console, const char* title, struct nk_rect bounds, nk_uint flags);

/** @defgroup utilities Widget utilities */
/** Return the top-level console that owns @p widget, or the window from nk_console_window() that it's in. */
NK_API nk_console* nk_console_get_top(nk_console* widget);
/** Return the zero-based index of @p widget among its siblings. */
NK_API int nk_console_get_widget_index(nk_console* widget);
/** Draw the tooltip for the currently active widget, if any. */
NK_API void nk_console_check_tooltip(nk_console* console);
/** Handle keyboard/gamepad up and down navigation for @p widget. */
NK_API void nk_console_check_up_down(nk_console* widget);
/** Return nk_true if @p widget is the currently focused widget, in the focused window. */
NK_API nk_bool nk_console_is_active_widget(nk_console* widget);
/** Return the currently active parent (the visible menu level). */
NK_API nk_console* nk_console_active_parent(nk_console* console);
/** Set the active parent, switching the visible menu level. */
NK_API void nk_console_set_active_parent(nk_console* new_parent);
/** Set the focused widget within the active parent. */
NK_API void nk_console_set_active_widget(nk_console* widget);
/**
 * Return the focused widget among @p widget's siblings (its parent's active widget). See
 * nk_console_get_focused() for the focused widget across the console.
 */
NK_API nk_console* nk_console_get_active_widget(nk_console* widget);
/**
 * Return the focused widget across the whole console: the active widget in the focused window's active parent, looking
 * into rows, which keep their own focused widget, and, with the tab headers focused, the selected
 * tab. @p console may be any widget within the console. Returns NULL if there isn't one, or if
 * @p console is NULL.
 */
NK_API nk_console* nk_console_get_focused(nk_console* console);
/** Allocate memory using the console's allocator (compatible with nk_allocator). */
NK_API void* nk_console_malloc(nk_handle unused, void* old, nk_size size);
/** Free memory using the console's allocator (compatible with nk_allocator). */
NK_API void nk_console_mfree(nk_handle unused, void* ptr);
/** Return nk_true if @p button was just pressed this frame (rising edge). Always nk_false when the console's window isn't focused. */
NK_API nk_bool nk_console_button_pushed(nk_console* console, int button);
/** Return nk_true if @p button is currently held down. Always nk_false when the console's window isn't focused. */
NK_API nk_bool nk_console_button_down(nk_console* console, int button);
/** Attach a nk_gamepads context to the console for gamepad input. */
NK_API void nk_console_set_gamepads(nk_console* console, struct nk_gamepads* gamepads);
/** Return the nk_gamepads context attached to the console. */
NK_API struct nk_gamepads* nk_console_get_gamepads(nk_console* console);
/** Set the number of gamepads polled each frame. */
NK_API void nk_console_set_gamepad_num(nk_console* console, int num);
/** Return the number of gamepads polled each frame. */
NK_API int nk_console_get_gamepad_num(nk_console* console);
/**
 * Show or hide the status bar, which displays the controls for the focused widget at the bottom of the main window.
 *
 * The buttons are drawn as symbols, for the gamepad when one is available, or the keyboard otherwise. The tooltip replaces it when there is one.
 * Defaults to off.
 *
 * @param console Any widget within the console family.
 * @param enabled True to show the status bar, false to hide it.
 *
 * @see nk_console_status_bar()
 */
NK_API void nk_console_set_status_bar(nk_console* console, nk_bool enabled);
/**
 * Get whether or not the status bar is shown.
 *
 * @param console Any widget within the console family.
 * @return True when the status bar is enabled, false otherwise (the default).
 *
 * @see nk_console_set_status_bar()
 */
NK_API nk_bool nk_console_status_bar(nk_console* console);
/** Set the tooltip string shown when @p widget is focused. The string is copied. */
NK_API void nk_console_set_tooltip(nk_console* widget, const char* tooltip);
/** Replace the label of @p widget with a copy of @p label; pass -1 for @p label_length to auto-detect. */
NK_API void nk_console_set_label(nk_console* widget, const char* label, int label_length);
/**
 * Replace the label of @p widget without copying it, so that changes to the string are displayed right away.
 *
 * The string must outlive the widget, or be replaced before it's freed.
 *
 * @see nk_console_set_label()
 */
NK_API void nk_console_set_label_static(nk_console* widget, const char* label, int label_length);
/** Return the current label of @p widget, which is only valid until the label changes, or the widget is freed. */
NK_API const char* nk_console_get_label(nk_console* widget);
/**
 * Destroy and free all child widgets of @p console.
 *
 * For a Tree or a Tab, this also frees the widgets added to it, which live alongside it in its parent. The Tree or Tab itself stays.
 * For a Tabs widget, this frees all of its tabs, along with the widgets added to them.
 */
NK_API void nk_console_free_children(nk_console* console);
/** Emit the Nuklear row layout for @p widget (called internally before rendering). */
NK_API void nk_console_layout_widget(nk_console* widget);
/** Append @p child as a child of @p parent. */
NK_API void nk_console_add_child(nk_console* parent, nk_console* child);
/** Override the row height of @p widget in pixels. */
NK_API void nk_console_set_height(nk_console* widget, int height);
/** Return the row height of @p widget in pixels. */
NK_API int nk_console_height(nk_console* widget);
/**
 * Set the style used to render @p widget and its children.
 *
 * Styles are shared by pointer, so a single style can be assigned to any number of widgets.
 * The caller keeps ownership of @p style, and it must outlive the widget.
 *
 * @param widget The widget to style.
 * @param style The style to use, or NULL to clear it and inherit the parent's style.
 */
NK_API void nk_console_set_style(nk_console* widget, const struct nk_style* style);
/**
 * Get the style that @p widget will render with: its own style, or the closest ancestor's.
 *
 * @param widget The widget to query.
 * @return The effective style, or NULL when the context's own style is used.
 */
NK_API const struct nk_style* nk_console_get_style(nk_console* widget);
/**
 * Set whether @p widget's children inherit its style.
 *
 * When disabled, the style set with nk_console_set_style() applies to @p widget only, and its
 * children skip it, inheriting from a further ancestor or the context's own style instead.
 *
 * @param widget The widget to change.
 * @param inherits nk_true (the default) to let children inherit the style, nk_false to keep it to the widget.
 */
NK_API void nk_console_set_style_inherits(nk_console* widget, nk_bool inherits);
/**
 * Get whether @p widget's children inherit its style.
 *
 * @param widget The widget to query.
 * @return nk_true when children inherit the widget's style, nk_false otherwise.
 */
NK_API nk_bool nk_console_get_style_inherits(nk_console* widget);
/**
 * Determine the row height that @p widget is laid out with, in pixels.
 *
 * The explicit height when one is set, otherwise the minimum row height for the
 * widget's effective style. 0 means the window's default minimum row height is used.
 *
 * @param widget The widget to measure.
 * @return The row height in pixels, or 0 to use the window's default minimum row height.
 */
NK_API float nk_console_layout_height(nk_console* widget);
/**
 * Apply @p widget's effective style to its context, saving the style it replaces.
 *
 * Internal helper used by the render paths. Nuklear has no push/pop for a whole
 * style, so the context's style is swapped by value and put back by
 * nk_console_style_end().
 *
 * @param widget The widget that is about to be rendered.
 * @param saved Where the context's current style is saved. Left untouched when nk_false is returned.
 * @return nk_true when a style was applied and must be restored, nk_false otherwise.
 */
NK_API nk_bool nk_console_style_begin(nk_console* widget, struct nk_style* saved);
/**
 * Restore the style that nk_console_style_begin() replaced.
 *
 * Internal helper used by the render paths.
 *
 * @param widget The widget that finished rendering.
 * @param saved The style saved by nk_console_style_begin().
 * @param began The value that nk_console_style_begin() returned.
 */
NK_API void nk_console_style_end(nk_console* widget, const struct nk_style* saved, nk_bool began);
/** Return nk_true if @p widget can receive focus (is selectable). */
NK_API nk_bool nk_console_selectable(nk_console* widget);
/**
 * Get whether or not the widget is displayed. A widget is hidden when its own `visible` flag is false, or when its
 * container, like a collapsed Tree or an unselected Tab, hides it.
 *
 * @param widget The widget to check.
 *
 * @return True if the widget is displayed, false otherwise.
 */
NK_API nk_bool nk_console_is_visible(nk_console* widget);
/** Return a human-readable name for @p type (e.g. "button"), or "unknown" for unrecognized values. */
NK_API const char* nk_console_widget_type_name(nk_console_widget_type type);

/** Fire all handlers registered for @p type on @p widget. @return nk_true if any handler ran. */
NK_API nk_bool nk_console_trigger_event(nk_console* widget, nk_console_event_type type);
/** Register a simple callback for @p type on @p widget (no user data or destructor). */
NK_API void nk_console_add_event(nk_console* widget, nk_console_event_type type, nk_console_event callback);
/** Register a callback with user data and an optional destructor for @p type on @p widget. */
NK_API void nk_console_add_event_handler(nk_console* widget, nk_console_event_type type, nk_console_event callback, void* user_data, nk_console_event destructor);
/** Unregister and free a specific event handler from @p widget. */
NK_API void nk_console_event_handler_destroy(nk_console* widget, nk_console_event_handler* handler);
/**
 * Remove the event handlers matching the given type, callback and user data from the widget, invoking their destructors.
 *
 * @param widget The widget to remove the event handlers from.
 * @param type The type of event the handlers are for.
 * @param callback The callback the handlers invoke.
 * @param user_data The user data the handlers were added with.
 *
 * @see nk_console_add_event_handler()
 */
NK_API void nk_console_remove_event_handler(nk_console* widget, nk_console_event_type type, nk_console_event callback, void* user_data);

// Backwards compatibility
#define nk_console_onchange(widget) nk_console_trigger_event(widget, NK_CONSOLE_EVENT_CHANGED)
#define nk_console_button_set_onclick(button, onclick) nk_console_add_event(button, NK_CONSOLE_EVENT_CLICKED, onclick)

/**
 * Get the user data for the top-level console.
 *
 * @param console Any widget within the console family.
 *
 * @return The custom user data.
 */
NK_API void* nk_console_user_data(nk_console* console);

/**
 * Set the user data for the top-level console.
 *
 * @param console Any widget within the console family.
 * @param user_data The custom user data to set.
 */
NK_API void nk_console_set_user_data(nk_console* console, void* user_data);

/**
 * Set whether the widget is disabled. A disabled widget is grayed out and cannot receive input.
 *
 * @param widget The widget to enable or disable.
 * @param disabled nk_true to disable, nk_false to enable.
 */
NK_API void nk_console_set_disabled(nk_console* widget, nk_bool disabled);

/**
 * Returns nk_true if the widget is currently disabled.
 *
 * @param widget The widget to query.
 */
NK_API nk_bool nk_console_is_disabled(nk_console* widget);

/**
 * Navigate back from the given widget to its parent, triggering NK_CONSOLE_EVENT_BACK.
 *
 * The event is triggered after the new parent is selected.
 *
 * @param leaving_parent The active parent widget being navigated away from.
 *
 * @see NK_CONSOLE_EVENT_BACK
 * @see nk_console_button_back()
 */
NK_API void nk_console_navigate_back(nk_console* leaving_parent);

/**
 * Get a widget by a slash-separated path of labels, starting from the top-level console.
 *
 * Example: nk_console_find_by_path(console, "Widgets/Labels")
 * A leading slash is optional: "/Widgets" and "Widgets" are equivalent.
 *
 * @param console Any widget within the console family.
 * @param path Slash-separated widget labels (e.g. "Widgets/Labels").
 *
 * @return The matching widget, or NULL if not found.
 */
NK_API nk_console* nk_console_find_by_path(nk_console* console, const char* path);

/**
 * Navigate to a widget by a slash-separated path of labels.
 *
 * If the target widget has children, it becomes the active parent. If it has no children, its parent becomes the active parent and the widget is selected as the active widget.
 *
 * Example: nk_console_navigate_to_path(console, "Widgets/Labels")
 *
 * @param console Any widget within the console family.
 * @param path Slash-separated widget labels (e.g. "Widgets/Labels").
 *
 * @return nk_true if navigation succeeded, nk_false if the path was not found.
 */
NK_API nk_bool nk_console_navigate_to_path(nk_console* console, const char* path);

#if defined(__cplusplus)
}
#endif

#define NK_CONSOLE_HEADER_ONLY
#include "nuklear_console_button.h"
#include "nuklear_console_chart.h"
#include "nuklear_console_checkbox.h"
#include "nuklear_console_color.h"
#include "nuklear_console_combobox.h"
#include "nuklear_console_datetime.h"
#include "nuklear_console_file.h"
#include "nuklear_console_file_system.h"
#include "nuklear_console_image.h"
#include "nuklear_console_input.h"
#include "nuklear_console_key_value.h"
#include "nuklear_console_knob.h"
#include "nuklear_console_label.h"
#include "nuklear_console_list_view.h"
#include "nuklear_console_marquee.h"
#include "nuklear_console_message.h"
#include "nuklear_console_progress.h"
#include "nuklear_console_property.h"
#include "nuklear_console_radio.h"
#include "nuklear_console_row.h"
#include "nuklear_console_rule_horizontal.h"
#include "nuklear_console_spacing.h"
#include "nuklear_console_tabs.h"
#include "nuklear_console_textedit.h"
#include "nuklear_console_textedit_text.h"
#include "nuklear_console_theme.h"
#include "nuklear_console_tree.h"
#include "nuklear_console_window.h"
#undef NK_CONSOLE_HEADER_ONLY

#if defined(__cplusplus)
#include "nuklear_console.hpp"
#endif

#endif // NK_CONSOLE_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_IMPLEMENTATION_ONCE
#define NK_CONSOLE_IMPLEMENTATION_ONCE

#ifndef NK_BUTTON_TRIGGER_ON_RELEASE
/**
 * Define NK_BUTTON_TRIGGER_ON_RELEASE prior to nuklear.h.
 *
 * This is required because the input events are triggered incorrectly otherwise, resulting in undesirable behavior.
 *
 * @code
 * #define NK_BUTTON_TRIGGER_ON_RELEASE
 * #define NK_IMPLEMENTATION
 * #include "nuklear.h"
 *
 * #define NK_CONSOLE_IMPLEMENTATION
 * #include "nuklear_console.h"
 * @endcode
 *
 * You are able to ignore this warning by using #define NK_CONSOLE_IGNORE_BUTTON_TRIGGER_ON_RELEASE
 */
#ifndef NK_CONSOLE_IGNORE_BUTTON_TRIGGER_ON_RELEASE
#warning "nuklear_console requires NK_BUTTON_TRIGGER_ON_RELEASE. Add #define NK_BUTTON_TRIGGER_ON_RELEASE prior to #define NK_IMPLEMENTATION ."
#endif
#endif

#ifndef NK_CONSOLE_AXIS_DEADZONE
#define NK_CONSOLE_AXIS_DEADZONE 0.22f
#endif
#ifndef NK_CONSOLE_AXIS_REPEAT_INTERVAL
#define NK_CONSOLE_AXIS_REPEAT_INTERVAL 0.5f
#endif
#ifndef NK_CONSOLE_DRAG_THRESHOLD
#define NK_CONSOLE_DRAG_THRESHOLD 8.0f
#endif

#ifndef NK_CONSOLE_KEY_BACK
/**
 * The Nuklear `enum nk_keys` used to go back in the menu heirarchy.
 *
 * @see nk_console_button_pushed()
 */
#define NK_CONSOLE_KEY_BACK NK_KEY_TEXT_RESET_MODE
#endif // NK_CONSOLE_KEY_BACK

// NK_CONSOLE_MALLOC
#ifndef NK_CONSOLE_MALLOC
#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_CONSOLE_MALLOC nk_malloc
#else
#error "Requires NK_CONSOLE_MALLOC, or NK_INCLUDE_DEFAULT_ALLOCATOR"
#endif
#endif

// NK_CONSOLE_FREE
#ifndef NK_CONSOLE_FREE
#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_CONSOLE_FREE nk_mfree
#else
#error "Requires NK_CONSOLE_FREE, or NK_INCLUDE_DEFAULT_ALLOCATOR"
#endif
#endif

// NULL and size_t, used by the implementation and cvector.
#include <stddef.h>

// String functions, which can be overridden to avoid <string.h>.
#if !defined(NK_STRCMP) || !defined(NK_STRNCMP) || !defined(NK_STRCHR)
#include <string.h>
#endif
#ifndef NK_STRCMP
/**
 * Function used to compare two strings.
 *
 * @see strcmp()
 */
#define NK_STRCMP(s1, s2) strcmp(s1, s2)
#endif
#ifndef NK_STRNCMP
/**
 * Function used to compare up to n characters of two strings.
 *
 * @see strncmp()
 */
#define NK_STRNCMP(s1, s2, n) strncmp(s1, s2, n)
#endif
#ifndef NK_STRCHR
/**
 * Function used to find the first occurrence of a character in a string.
 *
 * @see strchr()
 */
#define NK_STRCHR(str, c) strchr(str, c)
#endif

// When none of malloc/free/realloc are user-overridden, use a fat-pointer
// scheme so all three route through Nuklear's allocator without stdlib.
// Each allocation is prefixed by an nk_size storing the requested size so
// that realloc can know how many bytes to copy when growing the block.
#if !defined(cvector_clib_malloc) && !defined(cvector_clib_free) && !defined(cvector_clib_realloc)
/**
 * Allocate @p size bytes via NK_CONSOLE_MALLOC, prefixing the block with an
 * nk_size header that records the requested size for use by
 * nk_console_cvector_realloc().
 * @param size Number of bytes to allocate.
 * @return Pointer to the usable region, or NULL on failure.
 */
static void* nk_console_cvector_malloc(nk_size size) {
    nk_size* block = (nk_size*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, size + sizeof(nk_size));
    if (!block) return NULL;
    *block = size;
    return (void*)(block + 1);
}
/**
 * Free a pointer previously returned by nk_console_cvector_malloc() or
 * nk_console_cvector_realloc() via NK_CONSOLE_FREE.
 * @param ptr Pointer to free, or NULL (no-op).
 */
static void nk_console_cvector_free(void* ptr) {
    if (!ptr) return;
    NK_CONSOLE_FREE(nk_handle_id(0), (nk_size*)ptr - 1);
}
/**
 * Resize a block previously returned by nk_console_cvector_malloc().
 * Copies the lesser of the old and new sizes, then frees the old block.
 * @param old_ptr Existing allocation, or NULL to perform a fresh allocation.
 * @param new_size Desired size in bytes.
 * @return Pointer to the resized region, or NULL on allocation failure.
 */
static void* nk_console_cvector_realloc(void* old_ptr, nk_size new_size) {
    void* new_ptr = nk_console_cvector_malloc(new_size);
    if (!new_ptr) return NULL;
    if (old_ptr) {
        nk_size old_size = *((nk_size*)old_ptr - 1);
        NK_MEMCPY(new_ptr, old_ptr, old_size < new_size ? old_size : new_size);
        nk_console_cvector_free(old_ptr);
    }
    return new_ptr;
}
#define cvector_clib_malloc(size) nk_console_cvector_malloc(size)
#define cvector_clib_free(ptr) nk_console_cvector_free(ptr)
#define cvector_clib_realloc(ptr, size) nk_console_cvector_realloc(ptr, size)
#else
#ifndef cvector_clib_free
#define cvector_clib_free(ptr) nk_console_mfree(nk_handle_id(0), ptr)
#endif
#ifndef cvector_clib_malloc
#define cvector_clib_malloc(size) nk_console_malloc(nk_handle_id(0), NULL, size)
#endif
#ifndef cvector_clib_realloc
#include <stdlib.h>
#define cvector_clib_realloc(ptr, size) realloc(ptr, size)
#endif
#endif
#ifndef cvector_clib_calloc
#define cvector_clib_calloc(count, size) NK_ASSERT(0 && "cvector_clib_calloc is not supported")
#endif
#ifndef cvector_clib_assert
#define cvector_clib_assert(expression) NK_ASSERT(expression)
#endif
#ifndef cvector_clib_memcpy
#define cvector_clib_memcpy(dest, src, count) NK_MEMCPY(dest, src, count)
#endif
#ifndef cvector_clib_memmove
/**
 * Move @p count bytes from @p src to @p dest, correctly handling overlapping
 * regions by using a forward copy when dest <= src and a backward copy
 * otherwise (Nuklear does not provide memmove).
 * @param dest Destination buffer.
 * @param src  Source buffer.
 * @param count Number of bytes to move.
 * @return @p dest.
 */
static void* nk_console_cvector_memmove(void* dest, const void* src, nk_size count) {
    unsigned char* d = (unsigned char*)dest;
    const unsigned char* s = (const unsigned char*)src;
    if (d == s || count == 0) return dest;
    if (d < s) {
        while (count--) *d++ = *s++;
    }
    else {
        d += count;
        s += count;
        while (count--) *--d = *--s;
    }
    return dest;
}
#define cvector_clib_memmove(dest, src, count) nk_console_cvector_memmove(dest, src, count)
#endif
#ifndef CVECTOR_H
#define CVECTOR_H "vendor/c-vector/cvector.h"
#endif
#include CVECTOR_H


#ifdef __cplusplus
extern "C" {
#endif

/**
 * Whether or not the given widget is shown by the given container, directly or through nested containers.
 *
 * @internal
 */
static nk_bool nk_console_is_within(nk_console* widget, nk_console* container) {
    for (nk_console* w = widget->container; w != NULL; w = w->container) {
        if (w == container) {
            return nk_true;
        }
    }
    return nk_false;
}

/**
 * Replace the string with a copy of the given text, and free the previous one.
 *
 * Nothing happens when it already holds the same text. The text can be part of the current string.
 *
 * @param string The string to replace, which is owned by the caller. Free it by setting it to NULL.
 * @param text The text to copy, or NULL to clear the string.
 * @param length The maximum amount of characters to copy, or 0 or less to copy all of the text.
 *
 * @return False when out of memory, which leaves the string as it was.
 *
 * @internal
 */
static nk_bool nk_console_string_set(char** string, const char* text, int length) {
    char* copy = NULL;
    if (text != NULL) {
        int size = 0;
        while ((length <= 0 || size < length) && text[size] != '\0') {
            size++;
        }
        if (*string != NULL && nk_strlen(*string) == size && NK_STRNCMP(*string, text, (size_t)size) == 0) {
            return nk_true;
        }

        copy = (char*)nk_console_malloc(nk_handle_id(0), NULL, (nk_size)size + 1);
        if (copy == NULL) {
            return nk_false;
        }
        NK_MEMCPY(copy, text, (nk_size)size);
        copy[size] = '\0';
    }

    nk_console_mfree(nk_handle_id(0), *string);
    *string = copy;
    return nk_true;
}

static nk_console* nk_console_init_top(struct nk_context* context, nk_console_widget_type type, nk_size data_size);
static struct nk_rect nk_console_render_nk_window(nk_console* console, const char* name, const char* title, struct nk_rect bounds, nk_uint flags);
static int nk_console_tab_key_direction(nk_console* top);
static nk_bool nk_console_switch(nk_console* widget, int direction);

#include "nuklear_console_button.h"
#include "nuklear_console_chart.h"
#include "nuklear_console_checkbox.h"
#include "nuklear_console_color.h"
#include "nuklear_console_combobox.h"
#include "nuklear_console_datetime.h"
#include "nuklear_console_file.h"
#include "nuklear_console_file_system.h"
#include "nuklear_console_gamepad_stub.h"
#include "nuklear_console_image.h"
#include "nuklear_console_input.h"
#include "nuklear_console_key_value.h"
#include "nuklear_console_knob.h"
#include "nuklear_console_label.h"
#include "nuklear_console_list_view.h"
#include "nuklear_console_marquee.h"
#include "nuklear_console_message.h"
#include "nuklear_console_progress.h"
#include "nuklear_console_property.h"
#include "nuklear_console_radio.h"
#include "nuklear_console_row.h"
#include "nuklear_console_rule_horizontal.h"
#include "nuklear_console_spacing.h"
#include "nuklear_console_tabs.h"
#include "nuklear_console_textedit.h"
#include "nuklear_console_textedit_text.h"
#include "nuklear_console_theme.h"
#include "nuklear_console_tree.h"
#include "nuklear_console_window.h"

NK_API const char* nk_console_get_label(nk_console* widget) {
    NK_ASSERT(widget != NULL);

    return widget->label;
}

NK_API void nk_console_set_label(nk_console* widget, const char* label, int label_length) {
    NK_ASSERT(widget != NULL);

    // Comboboxes display the label of their chosen option, so make sure they don't keep the freed one.
    nk_console* parent = widget->parent;
    nk_bool displayed_by_parent = parent != NULL && parent->label != NULL && parent->label == widget->label_copy;

    if (!nk_console_string_set(&widget->label_copy, label, label_length)) {
        return;
    }
    int copy_length = widget->label_copy != NULL ? nk_strlen(widget->label_copy) : 0;
    widget->label = widget->label_copy;
    widget->label_length = NK_MIN(label_length, copy_length);

    if (displayed_by_parent) {
        parent->label = widget->label != NULL ? widget->label : parent->label_copy;
        parent->label_length = widget->label != NULL ? widget->label_length : 0;
    }
}

NK_API void nk_console_set_label_static(nk_console* widget, const char* label, int label_length) {
    NK_ASSERT(widget != NULL);

    // Free the copy, if any.
    nk_console_set_label(widget, NULL, 0);
    widget->label = label;
    widget->label_length = label_length;
}

NK_API void nk_console_set_tooltip(nk_console* widget, const char* tooltip) {
    NK_ASSERT(widget != NULL);

    if (nk_console_string_set(&widget->tooltip_copy, tooltip, 0)) {
        widget->tooltip = widget->tooltip_copy;
    }
}

NK_API void nk_console_event_handler_destroy(nk_console* widget, nk_console_event_handler* handler) {
    if (handler->destructor) {
        handler->destructor(widget, handler->user_data);
        handler->destructor = NULL;
    }
    handler->callback = NULL;
}

NK_API void nk_console_remove_event_handler(nk_console* widget, nk_console_event_type type, nk_console_event callback, void* user_data) {
    NK_ASSERT(widget != NULL);

    // Disable the handlers rather than erasing them, so that removing one while events are being triggered is safe.
    for (size_t i = 0; i < cvector_size(widget->events); i++) {
        nk_console_event_handler* handler = &widget->events[i];
        if (handler->type == type && handler->callback == callback && handler->user_data == user_data) {
            nk_console_event_handler_destroy(widget, handler);
        }
    }
}

NK_API void nk_console_add_event(nk_console* widget, nk_console_event_type type, nk_console_event callback) {
    nk_console_add_event_handler(widget, type, callback, NULL, NULL);
}

NK_API void nk_console_add_event_handler(nk_console* widget, nk_console_event_type type, nk_console_event callback, void* user_data, nk_console_event destructor) {
    NK_ASSERT(widget != NULL);

    // Manage the top level events.
    if (type == NK_CONSOLE_EVENT_POST_RENDER_ONCE) {
        nk_console_event_handler handler = (nk_console_event_handler){
            .type = type,
            .callback = callback,
            .user_data = user_data,
            .destructor = destructor,
            .widget = widget,
        };
        cvector_push_back(nk_console_get_top(widget)->events, handler);
        return;
    }

    nk_console_event_handler handler = (nk_console_event_handler){
        .type = type,
        .callback = callback,
        .user_data = user_data,
        .destructor = destructor,
    };
    cvector_push_back(widget->events, handler);
}

/**
 * Trigger an event for the given widget.
 *
 * @param widget The widget to trigger the event on.
 * @param type The type of event to trigger.
 *
 * @return nk_true if an event was triggered, nk_false otherwise.
 */
NK_API nk_bool nk_console_trigger_event(nk_console* widget, nk_console_event_type type) {
    if (widget == NULL || widget->events == NULL) {
        return nk_false;
    }

    nk_bool invoked = nk_false;
    size_t count = cvector_size(widget->events);
    for (size_t i = 0; i < count; i++) {
        if (widget->events[i].type == type && widget->events[i].callback) {
            widget->events[i].callback(widget, widget->events[i].user_data);
            invoked = nk_true;
        }
    }

    return invoked;
}

NK_API void nk_console_set_active_widget(nk_console* widget) {
    if (widget == NULL) {
        return;
    }

    nk_console* parent = widget->parent == NULL ? widget : widget->parent;

    // Rows keep their focused child in activeChild, as their activeWidget only lasts while rendering.
    if (parent != widget && parent->type == NK_CONSOLE_ROW && parent->data != NULL) {
        nk_console_row_data* row_data = (nk_console_row_data*)parent->data;
        nk_console* previous = nk_console_is_active_widget(parent) ? nk_console_row_active_child(parent) : NULL;
        int numChildren = (int)cvector_size(parent->children);
        for (int i = 0; i < numChildren; i++) {
            if (parent->children[i] == widget) {
                row_data->activeChild = i;
                break;
            }
        }

        // Focus the row within its own parent, and then the child within the row.
        nk_console_set_active_widget(parent);
        parent->activeWidget = widget;
        if (previous != widget) {
            nk_console_trigger_event(previous, NK_CONSOLE_EVENT_BLUR);
            nk_console_trigger_event(widget, NK_CONSOLE_EVENT_FOCUS);
        }
        return;
    }

    if (parent->activeWidget != widget) {
        nk_console_trigger_event(parent->activeWidget, NK_CONSOLE_EVENT_BLUR);
        parent->activeWidget = widget;
        nk_console_trigger_event(widget, NK_CONSOLE_EVENT_FOCUS);
    }
}

/**
 * Retrieves the focused widget among the given widget's siblings, its parent's active widget.
 *
 * @see nk_console_get_focused() for the focused widget across the console.
 */
NK_API nk_console* nk_console_get_active_widget(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    nk_console* parent = widget->parent == NULL ? widget : widget->parent;
    return parent->activeWidget;
}

/**
 * Retrieves the focused widget across the console, in its focused window, looking into rows, which keep their own
 * focused widget, and tabs.
 */
NK_API nk_console* nk_console_get_focused(nk_console* console) {
    if (console == NULL) {
        return NULL;
    }
    nk_console* widget = nk_console_active_parent(nk_console_focused_window(console))->activeWidget;
    while (widget != NULL && widget->type == NK_CONSOLE_ROW && widget->data != NULL) {
        nk_console* child = nk_console_row_active_child(widget);
        if (child == NULL) {
            break;
        }
        widget = child;
    }

    // With the tab headers focused, the selected tab.
    if (widget != NULL && widget->type == NK_CONSOLE_TABS) {
        widget = nk_console_tabs_get_selected_tab(widget);
    }
    return widget;
}

NK_API nk_bool nk_console_is_active_widget(nk_console* widget) {
    NK_ASSERT(widget != NULL);

    nk_console* parent = widget->parent == NULL ? widget : widget->parent;
    return parent->activeWidget == widget && nk_console_window_has_focus(nk_console_get_top(widget));
}

NK_API nk_console* nk_console_active_parent(nk_console* console) {
    NK_ASSERT(console != NULL);

    nk_console* top = nk_console_get_top(console);
    nk_console* active_parent = ((nk_console_top_data*)top->data)->active_parent;
    return active_parent == NULL ? top : active_parent;
}

NK_API void nk_console_set_active_parent(nk_console* new_parent) {
    NK_ASSERT(new_parent != NULL);

    nk_console* top = nk_console_get_top(new_parent);
    NK_ASSERT(top != NULL);

    nk_console_top_data* data = (nk_console_top_data*)top->data;
    data->active_parent = new_parent;

    // When switching parents, scroll to the new parent's active widget so it stays in view.
    // With no active widget, bring the window scroll to the top so that the window doesn't appear empty.
    // Skipped when no window is current (outside a frame), where nk_window_set_scroll() would assert.
    if (new_parent->activeWidget != NULL) {
        data->scroll_to_widget = new_parent->activeWidget;
    }
    else if (top->ctx != NULL && top->ctx->current != NULL) {
        // The parent may be in a different window than the one being rendered.
        if (data->window_name == 0 || data->window_name == top->ctx->current->name) {
            nk_window_set_scroll(top->ctx, 0, 0);
        }
        else {
            struct nk_window* win = nk_console_window_find(top);
            if (win != NULL) {
                win->scrollbar.x = 0;
                win->scrollbar.y = 0;
            }
        }
    }
}

/**
 * Get the top parent from a given widget.
 */
NK_API nk_console* nk_console_get_top(nk_console* widget) {
    NK_ASSERT(widget != NULL);

    while (widget->parent != NULL) {
        widget = widget->parent;
    }

    return widget;
}

NK_API void nk_console_set_height(nk_console* widget, int height) {
    NK_ASSERT(widget != NULL);
    widget->height = height < 0 ? 0 : height;
}

NK_API int nk_console_height(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    return widget->height;
}

NK_API void nk_console_set_style(nk_console* widget, const struct nk_style* style) {
    NK_ASSERT(widget != NULL);
    widget->style = style;
}

NK_API const struct nk_style* nk_console_get_style(nk_console* widget) {
    // The widget's own style always applies to itself.
    NK_ASSERT(widget != NULL);
    if (widget->style != NULL) {
        return widget->style;
    }

    // Inherit the closest ancestor's style, skipping ancestors that don't pass theirs on. Windows inherit from the main console.
    nk_console* main_console = nk_console_window_main(widget);
    while (widget != main_console) {
        widget = widget->parent != NULL ? widget->parent : main_console;
        if (widget->style != NULL && widget->style_inherits) {
            return widget->style;
        }
    }
    return NULL;
}

NK_API void nk_console_set_style_inherits(nk_console* widget, nk_bool inherits) {
    NK_ASSERT(widget != NULL);
    widget->style_inherits = inherits;
}

NK_API nk_bool nk_console_get_style_inherits(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    return widget->style_inherits;
}

NK_API float nk_console_layout_height(nk_console* widget) {
    NK_ASSERT(widget != NULL);

    if (widget->height > 0) {
        return (float)widget->height;
    }

    const struct nk_style* style = nk_console_get_style(widget);
    if (style == NULL || widget->ctx == NULL) {
        return 0.0f;
    }

    const struct nk_user_font* font = style->font != NULL ? style->font : widget->ctx->style.font;
    if (font == NULL) {
        return 0.0f;
    }

    // Match Nuklear's minimum row height, but for the widget's own style.
    return font->height + style->text.padding.y * 2.0f + style->window.min_row_height_padding * 2.0f;
}

NK_API nk_bool nk_console_style_begin(nk_console* widget, struct nk_style* saved) {
    NK_ASSERT(widget != NULL);
    NK_ASSERT(saved != NULL);
    if (widget->ctx == NULL) {
        return nk_false;
    }

    // Applying the context's own style would be a no-op.
    const struct nk_style* style = nk_console_get_style(widget);
    if (style == NULL || style == &widget->ctx->style) {
        return nk_false;
    }

    // Nuklear has no push/pop for a whole style, so swap it by value.
    *saved = widget->ctx->style;
    widget->ctx->style = *style;
    return nk_true;
}

NK_API void nk_console_style_end(nk_console* widget, const struct nk_style* saved, nk_bool began) {
    if (began == nk_false) {
        return;
    }
    NK_ASSERT(widget != NULL);
    NK_ASSERT(widget->ctx != NULL);
    NK_ASSERT(saved != NULL);
    widget->ctx->style = *saved;
}

/**
 * Get the given widget's index from it's parent's children.
 *
 * @return The index of the widget, or -1 on error
 */
NK_API int nk_console_get_widget_index(nk_console* widget) {
    NK_ASSERT(widget != NULL);

    nk_console* parent = widget->parent;
    if (parent == NULL) {
        return -1;
    }

    int count = (int)cvector_size(parent->children);
    for (int i = 0; i < count; i++) {
        if (parent->children[i] == widget) {
            return i;
        }
    }

    return -1;
}

/**
 * Allow the user to move up and down between widgets.
 */
NK_API void nk_console_check_up_down(nk_console* widget) {
    nk_console* top = nk_console_get_top(widget);
    nk_console_top_data* data = (nk_console_top_data*)top->data;

    // Handle hold-to-accelerate timers for up/down navigation.
    nk_bool up_held = nk_console_button_down(top, NK_GAMEPAD_BUTTON_UP);
    nk_bool down_held = nk_console_button_down(top, NK_GAMEPAD_BUTTON_DOWN);
    nk_bool up_down_repeat_fire = nk_false;
    if (up_held || down_held) {
        if (top->ctx->delta_time_seconds > 0) {
            data->up_down_hold_timer += top->ctx->delta_time_seconds;
            data->up_down_repeat_timer += top->ctx->delta_time_seconds;
            // 0.045s initial delay. Speeding up gradually
            float interval = NK_MAX(0.045f, 0.5f - data->up_down_hold_timer * 0.125f);
            if (data->up_down_repeat_timer >= interval) {
                up_down_repeat_fire = nk_true;
                data->up_down_repeat_timer -= interval;
            }
        }
    }
    else {
        data->up_down_hold_timer = 0;
        data->up_down_repeat_timer = 0;
    }

    // Only process an active input once.
    if (data->input_processed == nk_false) {
        nk_bool lb_pushed = nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LB);
        nk_bool rb_pushed = nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RB);

        // LB/RB and Ctrl+Tab/Ctrl+Shift+Tab switch tabs or windows. LB/RB page when there's nothing to switch.
        int direction = lb_pushed ? -1 : (rb_pushed ? 1 : nk_console_tab_key_direction(top));
        if (nk_console_switch(widget, direction)) {
            data->input_processed = nk_true;
        }
        // Page Up
        else if (lb_pushed) {
            int widgetIndex = nk_console_get_widget_index(widget);
            nk_console* target = NULL;
            int count = 0;
            while (--widgetIndex >= 0) {
                nk_console* t = widget->parent->children[widgetIndex];
                if (t != NULL && nk_console_selectable(t)) {
                    target = t;
                    if (++count > 4) {
                        break;
                    }
                }
            }
            if (target != NULL) {
                nk_console_set_active_widget(target);
                data->scroll_to_widget = target;
            }
            data->input_processed = nk_true;
        }
        // Page Down
        else if (rb_pushed) {
            int widgetIndex = nk_console_get_widget_index(widget);
            nk_console* target = NULL;
            int count = 0;
            if (widget->parent != NULL) {
                while (++widgetIndex < (int)cvector_size(widget->parent->children)) {
                    nk_console* t = widget->parent->children[widgetIndex];
                    if (t != NULL && nk_console_selectable(t)) {
                        target = t;
                        if (++count > 4) {
                            break;
                        }
                    }
                }
            }
            if (target != NULL) {
                nk_console_set_active_widget(target);
                data->scroll_to_widget = target;
            }
            data->input_processed = nk_true;
        }
        // Up
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_UP) || (up_held && up_down_repeat_fire)) {
            int widgetIndex = nk_console_get_widget_index(widget);
            while (--widgetIndex >= 0) {
                nk_console* target = widget->parent->children[widgetIndex];
                if (target != NULL && nk_console_selectable(target)) {
                    nk_console_set_active_widget(target);
                    data->scroll_to_widget = target;
                    break;
                }
            }
            data->input_processed = nk_true;
        }
        // Down
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_DOWN) || (down_held && up_down_repeat_fire)) {
            int widgetIndex = nk_console_get_widget_index(widget);
            if (widget->parent != NULL) {
                while (++widgetIndex < (int)cvector_size(widget->parent->children)) {
                    nk_console* target = widget->parent->children[widgetIndex];
                    if (target != NULL && nk_console_selectable(target)) {
                        nk_console_set_active_widget(target);
                        data->scroll_to_widget = target;
                        break;
                    }
                }
            }
            data->input_processed = nk_true;
        }
        // Back
        else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_B)) {
            if (nk_console_active_parent(top) == NULL) {
                data->input_processed = nk_true;
                return;
            }

            if (widget->parent != NULL) {
                nk_console_navigate_back(widget->parent);
            }

            data->input_processed = nk_true;
        }
    }
}

/**
 * Retrieve the first selectable widget from the given parent.
 *
 * @internal
 */
static nk_console* nk_console_find_first_selectable(nk_console* parent) {
    NK_ASSERT(parent != NULL);
    if (parent->children == NULL) {
        return NULL;
    }

    // Iterate through the children to find the first selectable widget.
    for (size_t i = 0; i < cvector_size(parent->children); i++) {
        if (parent->children[i] != NULL) {
            if (nk_console_selectable(parent->children[i])) {
                return parent->children[i];
            }
        }
    }

    return NULL;
}

/**
 * Retrieve the nearest selectable child of the given parent: the first one at or after @p next, otherwise the last
 * one before @p previous.
 *
 * @internal
 */
static nk_console* nk_console_find_nearest_selectable(nk_console* parent, size_t next, size_t previous) {
    NK_ASSERT(parent != NULL);
    for (size_t i = next; i < cvector_size(parent->children); ++i) {
        if (parent->children[i] != NULL && nk_console_selectable(parent->children[i])) {
            return parent->children[i];
        }
    }
    for (size_t i = NK_MIN(previous, cvector_size(parent->children)); i-- > 0;) {
        if (parent->children[i] != NULL && nk_console_selectable(parent->children[i])) {
            return parent->children[i];
        }
    }
    return NULL;
}

/**
 * Gets whether or not the given widget can be selected.
 */
NK_API nk_bool nk_console_selectable(nk_console* widget) {
    NK_ASSERT(widget != NULL);

    if (!widget->selectable || widget->disabled || !nk_console_is_visible(widget)) {
        return nk_false;
    }

    // A row is only selectable when one of its children is.
    if (widget->type == NK_CONSOLE_ROW) {
        for (size_t i = 0; i < cvector_size(widget->children); ++i) {
            if (widget->children[i] != NULL && nk_console_selectable(widget->children[i])) {
                return nk_true;
            }
        }
        return nk_false;
    }

    // Tabs are only selectable when there is at least one visible tab header to focus.
    if (widget->type == NK_CONSOLE_TABS) {
        for (size_t i = 0; i < cvector_size(widget->children); ++i) {
            nk_console* tab = widget->children[i];
            if (tab != NULL && tab->type == NK_CONSOLE_TAB && tab->visible) {
                return nk_true;
            }
        }
        return nk_false;
    }

    return nk_true;
}

NK_API nk_bool nk_console_is_visible(nk_console* widget) {
    NK_ASSERT(widget != NULL);

    // The widget is hidden when it, or any of its containers, is hidden.
    for (nk_console* w = widget; w != NULL; w = w->container) {
        if (!w->visible || w->hidden) {
            return nk_false;
        }
    }
    return nk_true;
}

/**
 * Get the index right after the given container and all the widgets it shows, which sit after it as its siblings.
 *
 * @internal
 */
static size_t nk_console_container_end(nk_console* container) {
    nk_console** siblings = container->parent->children;
    size_t index = (size_t)nk_console_get_widget_index(container) + 1;
    while (index < cvector_size(siblings) && nk_console_is_within(siblings[index], container)) {
        index++;
    }
    return index;
}

/**
 * Get a human-readable name for the given widget type.
 *
 * @param type The widget type to name.
 *
 * @return A static string naming the type (e.g. "button"), or "unknown" for unrecognized values.
 */
NK_API const char* nk_console_widget_type_name(nk_console_widget_type type) {
    switch (type) {
        case NK_CONSOLE_UNKNOWN: return "unknown";
        case NK_CONSOLE_PARENT: return "parent";
        case NK_CONSOLE_LABEL: return "label";
        case NK_CONSOLE_BUTTON: return "button";
        case NK_CONSOLE_CHECKBOX: return "checkbox";
        case NK_CONSOLE_PROGRESS: return "progress";
        case NK_CONSOLE_COMBOBOX: return "combobox";
        case NK_CONSOLE_PROPERTY_INT: return "property_int";
        case NK_CONSOLE_PROPERTY_FLOAT: return "property_float";
        case NK_CONSOLE_SLIDER_INT: return "slider_int";
        case NK_CONSOLE_SLIDER_FLOAT: return "slider_float";
        case NK_CONSOLE_ROW: return "row";
        case NK_CONSOLE_TEXTEDIT: return "textedit";
        case NK_CONSOLE_TEXTEDIT_TEXT: return "textedit_text";
        case NK_CONSOLE_FILE: return "file";
        case NK_CONSOLE_IMAGE: return "image";
        case NK_CONSOLE_SPACING: return "spacing";
        case NK_CONSOLE_COLOR: return "color";
        case NK_CONSOLE_INPUT: return "input";
        case NK_CONSOLE_INPUT_ACTIVE: return "input_active";
        case NK_CONSOLE_RADIO: return "radio";
        case NK_CONSOLE_KNOB_INT: return "knob_int";
        case NK_CONSOLE_KNOB_FLOAT: return "knob_float";
        case NK_CONSOLE_RULE_HORIZONTAL: return "rule_horizontal";
        case NK_CONSOLE_TREE: return "tree";
        case NK_CONSOLE_LIST_VIEW: return "list_view";
        case NK_CONSOLE_CHART: return "chart";
        case NK_CONSOLE_TABS: return "tabs";
        case NK_CONSOLE_TAB: return "tab";
        case NK_CONSOLE_DATE: return "date";
        case NK_CONSOLE_TIME: return "time";
        case NK_CONSOLE_WINDOW: return "window";
        default: return "unknown";
    }
}

#ifndef NK_CONSOLE_TOOLTIP_SCROLL_SPEED
#define NK_CONSOLE_TOOLTIP_SCROLL_SPEED NK_CONSOLE_MARQUEE_SCROLL_SPEED
#endif
#ifndef NK_CONSOLE_TOOLTIP_SCROLL_PAUSE
#define NK_CONSOLE_TOOLTIP_SCROLL_PAUSE NK_CONSOLE_MARQUEE_SCROLL_PAUSE
#endif

/**
 * Display a tooltip with the given text.
 *
 * @see nk_tooltip()
 */
static void nk_console_tooltip_display(nk_console* console, const char* text) {
    struct nk_context* ctx = console->ctx;
    const struct nk_style* style = &ctx->style;
    float text_height = style->font->height + style->window.padding.y;
    float x = ctx->input.mouse.pos.x;
    float y = ctx->input.mouse.pos.y;

    struct nk_rect windowbounds = nk_window_get_bounds(ctx);
    ctx->input.mouse.pos.x = windowbounds.x;
    ctx->input.mouse.pos.y = windowbounds.y + windowbounds.h - text_height - style->window.padding.y * 2.0f - style->window.border;

    nk_console_top_data* data = (nk_console_top_data*)nk_console_get_top(console)->data;

    // Reset scroll on tooltip change. Relies on pointer identity — works for string
    // literals and persistent pointers; resets every frame for stack-allocated strings.
    if (data->tooltip_last != text) {
        data->tooltip_last = text;
        data->tooltip_scroll_x = 0.0f;
    }

    int text_len = nk_strlen(text);
    float full_text_width = style->font->width(style->font->userdata, style->font->height, text, text_len);
    nk_console_marquee_tooltip_render(ctx, text, text_len, full_text_width, windowbounds.w - style->window.border, text_height, NK_CONSOLE_TOOLTIP_SCROLL_SPEED, NK_CONSOLE_TOOLTIP_SCROLL_PAUSE, &data->tooltip_scroll_x);

    ctx->input.mouse.pos.x = x;
    ctx->input.mouse.pos.y = y;
}

/**
 * Sees if there's an active tooltip, and displays it as needed.
 */
NK_API void nk_console_check_tooltip(nk_console* console) {
    NK_ASSERT(console != NULL);

    if (console->tooltip != NULL) {
        nk_console_tooltip_display(console, console->tooltip);
        ((nk_console_top_data*)nk_console_get_top(console)->data)->tooltip_shown = nk_true;
    }
}

/**
 * A control shown in the status bar: a symbol for its button, followed by what it does.
 *
 * @internal
 */
typedef struct nk_console_status_bar_item {
    nk_bool up_down; /** Whether it's a directional pad with up and down highlighted. */
    nk_bool left_right; /** Whether it's a directional pad with left and right highlighted. */
    const char* button; /** The name of the button, when it's not a directional pad. */
    const char* label; /** What the button does. */
} nk_console_status_bar_item;

/**
 * Get the controls for the focused widget.
 *
 * @param console The main console.
 * @param items Receives up to 5 controls, starting with the least important.
 * @return The number of controls.
 *
 * @internal
 */
static int nk_console_status_bar_items(nk_console* console, nk_console_status_bar_item* items) {
    nk_console* window = nk_console_focused_window(console);
    nk_console* parent = nk_console_active_parent(window);
    nk_console* widget = parent->activeWidget;
    if (parent->type == NK_CONSOLE_INPUT) {
        // Waiting for any button to be pushed.
        return 0;
    }

    nk_bool gamepad = nk_gamepad_is_available(nk_console_get_gamepads(console), nk_console_get_gamepad_num(console));
    const char* up_down = "Move";
    const char* left_right = NULL;
    const char* shoulders = NULL;
    const char* select = NULL;
    const char* back = parent != window ? "Back" : NULL;
    if (window->type == NK_CONSOLE_WINDOW && parent == window && (((nk_console_window_data*)window->data)->flags & NK_WINDOW_CLOSABLE) != 0) {
        back = "Close";
    }

    nk_bool in_row = widget != NULL && widget->type == NK_CONSOLE_ROW;
    if (widget != NULL && nk_console_tabs_find_for(widget) != NULL) {
        shoulders = "Tab";
    }
    if (in_row) {
        widget = nk_console_row_active_child(widget);
    }

    switch (widget != NULL ? widget->type : NK_CONSOLE_UNKNOWN) {
        case NK_CONSOLE_BUTTON:
        case NK_CONSOLE_RADIO: select = "Select"; break;
        case NK_CONSOLE_CHECKBOX:
        case NK_CONSOLE_TREE: select = "Toggle"; break;
        case NK_CONSOLE_COMBOBOX:
            left_right = "Change";
            select = "Open";
            break;
        case NK_CONSOLE_PROGRESS:
        case NK_CONSOLE_PROPERTY_INT:
        case NK_CONSOLE_PROPERTY_FLOAT:
        case NK_CONSOLE_SLIDER_INT:
        case NK_CONSOLE_SLIDER_FLOAT:
        case NK_CONSOLE_KNOB_INT:
        case NK_CONSOLE_KNOB_FLOAT: left_right = "Change"; break;
        case NK_CONSOLE_TEXTEDIT:
        case NK_CONSOLE_COLOR: select = "Edit"; break;
        case NK_CONSOLE_DATE:
        case NK_CONSOLE_TIME:
            select = "Edit";
            if (((nk_console_datetime_data*)widget->data)->editing) {
                up_down = "Change";
                left_right = "Switch";
                shoulders = NULL;
                select = "Done";
                back = NULL;
            }
            break;
        case NK_CONSOLE_TEXTEDIT_TEXT: select = "Done"; break;
        case NK_CONSOLE_FILE: select = "Browse"; break;
        case NK_CONSOLE_INPUT: select = "Rebind"; break;
        case NK_CONSOLE_LIST_VIEW:
            left_right = "Move";
            shoulders = "Page";
            select = "Select";
            break;
        case NK_CONSOLE_TABS:
            left_right = "Tab";
            shoulders = NULL;
            break;
        default: break;
    }

    // Rows use left and right to move between their widgets.
    if (in_row) {
        left_right = "Move";
    }

    int count = 0;
    if (left_right != NULL && NK_STRCMP(up_down, left_right) == 0) {
        items[count++] = (nk_console_status_bar_item){nk_true, nk_true, NULL, up_down};
    }
    else {
        items[count++] = (nk_console_status_bar_item){nk_true, nk_false, NULL, up_down};
        if (left_right != NULL) {
            items[count++] = (nk_console_status_bar_item){nk_false, nk_true, NULL, left_right};
        }
    }
    if (shoulders != NULL) {
        const char* keys = widget != NULL && widget->type == NK_CONSOLE_LIST_VIEW ? "PgUp/PgDn" : "Ctrl+Tab";
        items[count++] = (nk_console_status_bar_item){nk_false, nk_false, gamepad ? "LB/RB" : keys, shoulders};
    }
    if (select != NULL) {
        items[count++] = (nk_console_status_bar_item){nk_false, nk_false, gamepad ? "A" : "Enter", select};
    }
    if (back != NULL) {
        items[count++] = (nk_console_status_bar_item){nk_false, nk_false, gamepad ? "B" : "Esc", back};
    }
    return count;
}

/**
 * Draw a control of the status bar.
 *
 * @param out Where to draw it, or NULL to only measure it.
 * @param size The height of the symbol.
 * @return The width of the control.
 *
 * @internal
 */
static float nk_console_status_bar_draw_item(struct nk_context* ctx, struct nk_command_buffer* out, const nk_console_status_bar_item* item, float x, float y, float size) {
    const struct nk_user_font* font = ctx->style.font;
    struct nk_color background = ctx->style.window.background;
    struct nk_color color = ctx->style.text.color;
    float text_y = y + (float)(int)((size - font->height) / 2.0f);
    float width = size;

    if (item->button == NULL) {
        // Directional pad, with the arms that aren't used faded out.
        float arm = (float)(int)(size / 3.0f);
        struct nk_color faded = color;
        faded.r = (nk_byte)((color.r + background.r * 2) / 3);
        faded.g = (nk_byte)((color.g + background.g * 2) / 3);
        faded.b = (nk_byte)((color.b + background.b * 2) / 3);
        width = arm * 3.0f;
        if (out != NULL) {
            float top = y + (float)(int)((size - width) / 2.0f);
            nk_fill_rect(out, nk_rect(x, top + arm, width, arm), 0, item->left_right ? color : faded);
            nk_fill_rect(out, nk_rect(x + arm, top, arm, width), 0, item->up_down ? color : faded);
            nk_fill_rect(out, nk_rect(x + arm, top + arm, arm, arm), 0, faded);
        }
    }
    else {
        // A circle for a single letter, or a key or bumper for anything longer.
        int length = nk_strlen(item->button);
        float text_width = font->width(font->userdata, font->height, item->button, length);
        if (length > 1) {
            width = text_width + size * 0.5f;
        }
        if (out != NULL) {
            struct nk_rect bounds = nk_rect(x, y, width, size);
            if (length > 1) {
                nk_fill_rect(out, bounds, size * 0.25f, color);
            }
            else {
                nk_fill_circle(out, bounds, color);
            }
            nk_draw_text(out, nk_rect(x + (width - text_width) / 2.0f, text_y, text_width, font->height), item->button, length, font, color, background);
        }
    }

    width += size * 0.4f;
    int length = nk_strlen(item->label);
    float text_width = font->width(font->userdata, font->height, item->label, length);
    if (out != NULL) {
        nk_draw_text(out, nk_rect(x + width, text_y, text_width, font->height), item->label, length, font, background, color);
    }
    return width + text_width;
}

/**
 * Get the height of the status bar in the given top-level console, or 0 when it isn't enabled.
 *
 * @internal
 */
static float nk_console_status_bar_height(nk_console* top) {
    if (top->type != NK_CONSOLE_PARENT || !((nk_console_top_data*)top->data)->status_bar || top->ctx->current == NULL) {
        return 0.0f;
    }
    const struct nk_style* style = &top->ctx->style;
    return NK_MIN((float)(int)(style->font->height * 1.25f) + 5.0f + style->window.padding.y * 2.0f, top->ctx->current->layout->clip.h);
}

/**
 * Keep the bottom of the window clear for the status bar, so that it doesn't cover the widgets.
 *
 * @param height The height to reserve, or a negative height to give it back.
 *
 * @internal
 */
static void nk_console_status_bar_reserve(nk_console* top, float height) {
    struct nk_panel* layout = top->ctx->current->layout;
    layout->clip.h -= height;
    nk_push_scissor(nk_window_get_canvas(top->ctx), layout->clip);
}

/**
 * Display the status bar in the area reserved for it, unless there's a tooltip.
 *
 * @internal
 */
static void nk_console_status_bar_render(nk_console* top, float height) {
    struct nk_context* ctx = top->ctx;

    // Allow scrolling the last widget out from below the status bar.
    nk_layout_row_dynamic(ctx, height, 1);
    nk_spacer(ctx);

    nk_console_status_bar_item items[5];
    int count = nk_console_status_bar_items(top, items);
    if (count == 0 || ((nk_console_top_data*)top->data)->tooltip_shown) {
        return;
    }

    struct nk_command_buffer* out = nk_window_get_canvas(ctx);
    struct nk_rect bounds = nk_window_get_content_region(ctx);
    bounds.y += bounds.h - height;
    bounds.h = height;
    nk_fill_rect(out, bounds, 0, ctx->style.window.background);
    nk_stroke_line(out, bounds.x, bounds.y, bounds.x + bounds.w, bounds.y, 1.0f, ctx->style.window.border_color);

    // Leave out the least important controls when there isn't enough room.
    struct nk_vec2 padding = ctx->style.window.padding;
    float size = height - padding.y * 2.0f;
    float available = bounds.w - padding.x * 2.0f + size;
    float widths[5];
    float total = 0.0f;
    for (int i = 0; i < count; i++) {
        widths[i] = nk_console_status_bar_draw_item(ctx, NULL, &items[i], 0, 0, size) + size;
        total += widths[i];
    }
    float x = bounds.x + padding.x;
    for (int i = 0; i < count; i++) {
        if (total > available && i < count - 1) {
            total -= widths[i];
            continue;
        }
        nk_console_status_bar_draw_item(ctx, out, &items[i], x, bounds.y + padding.y, size);
        x += widths[i];
    }
}

NK_API void nk_console_set_status_bar(nk_console* console, nk_bool enabled) {
    NK_ASSERT(console != NULL);
    nk_console_top_data* data = (nk_console_top_data*)nk_console_get_top(console)->data;
    NK_ASSERT(data != NULL);
    data->status_bar = enabled;
}

NK_API nk_bool nk_console_status_bar(nk_console* console) {
    NK_ASSERT(console != NULL);
    nk_console_top_data* data = (nk_console_top_data*)nk_console_get_top(console)->data;
    NK_ASSERT(data != NULL);
    return data->status_bar;
}

/**
 * Render the given console widget.
 *
 * @param console The console widget to display.
 */
/**
 * Tick one axis navigation channel. Returns nk_true if a navigation event should fire this frame.
 * @internal
 */
static nk_bool nk_console_axis_tick(struct nk_console_axis_channel* ch, float strength, float delta) {
    if (strength <= 0.0f) {
        ch->timer = -1.0f;
        ch->hold_timer = 0.0f;
        return nk_false;
    }
    if (ch->timer < 0.0f) {
        ch->timer = 0.0f;
        return nk_true; // Fire immediately on first active frame.
    }
    ch->hold_timer += delta;
    ch->timer += delta * strength * (1.0f + NK_MIN(ch->hold_timer, 4.0f) * 0.5f);
    if (ch->timer >= NK_CONSOLE_AXIS_REPEAT_INTERVAL) {
        ch->timer = 0.0f; // Protect against hitting many frames at the same time.
        return nk_true;
    }
    return nk_false;
}

/**
 * Checks all the gamepad input states, and combines all the gamepad axis into one.
 *
 * @internal
 */
static void nk_console_axis_update(nk_console* console) {
    nk_console_top_data* data = (nk_console_top_data*)console->data;
    data->axis_up_fired = data->axis_down_fired = data->axis_left_fired = data->axis_right_fired = nk_false;
    struct nk_gamepads* gamepads = nk_console_get_gamepads(console);
    int gamepad_num = nk_console_get_gamepad_num(console);
    if (gamepads == NULL || console->ctx->delta_time_seconds <= 0 || !nk_console_window_has_input(console)) {
        return;
    }

    // Grab the axis data.
    float left_y = nk_gamepad_get_axis(gamepads, gamepad_num, NK_GAMEPAD_AXIS_LEFT_Y);
    float left_x = nk_gamepad_get_axis(gamepads, gamepad_num, NK_GAMEPAD_AXIS_LEFT_X);
    float right_y = nk_gamepad_get_axis(gamepads, gamepad_num, NK_GAMEPAD_AXIS_RIGHT_Y);
    float right_x = nk_gamepad_get_axis(gamepads, gamepad_num, NK_GAMEPAD_AXIS_RIGHT_X);
    float ltrig = nk_gamepad_get_axis(gamepads, gamepad_num, NK_GAMEPAD_AXIS_LEFT_TRIGGER);
    float rtrig = nk_gamepad_get_axis(gamepads, gamepad_num, NK_GAMEPAD_AXIS_RIGHT_TRIGGER);

    // Per-direction strengths.
    float up_strength = 0.0f, down_strength = 0.0f;
    float left_strength = 0.0f, right_strength = 0.0f;
    if (left_x < -NK_CONSOLE_AXIS_DEADZONE) left_strength = NK_MAX(left_strength, -left_x * 2.0f);
    if (left_x > NK_CONSOLE_AXIS_DEADZONE) right_strength = NK_MAX(right_strength, left_x * 2.0f);
    if (left_y < -NK_CONSOLE_AXIS_DEADZONE) up_strength = NK_MAX(up_strength, -left_y * 2.0f);
    if (left_y > NK_CONSOLE_AXIS_DEADZONE) down_strength = NK_MAX(down_strength, left_y * 2.0f);
    if (right_x < -NK_CONSOLE_AXIS_DEADZONE) left_strength = NK_MAX(left_strength, -right_x * 5.0f);
    if (right_x > NK_CONSOLE_AXIS_DEADZONE) right_strength = NK_MAX(right_strength, right_x * 5.0f);
    if (right_y < -NK_CONSOLE_AXIS_DEADZONE) up_strength = NK_MAX(up_strength, -right_y * 5.0f);
    if (right_y > NK_CONSOLE_AXIS_DEADZONE) down_strength = NK_MAX(down_strength, right_y * 5.0f);
    if (ltrig > NK_CONSOLE_AXIS_DEADZONE) up_strength = NK_MAX(up_strength, ltrig * 10.0f);
    if (rtrig > NK_CONSOLE_AXIS_DEADZONE) down_strength = NK_MAX(down_strength, rtrig * 10.0f);

    // Up/Down
    if (nk_console_axis_tick(&data->axis_ud, NK_MAX(up_strength, down_strength), console->ctx->delta_time_seconds)) {
        if (up_strength >= down_strength) {
            data->axis_up_fired = nk_true;
        }
        else {
            data->axis_down_fired = nk_true;
        }
    }
    // Left/Right
    if (nk_console_axis_tick(&data->axis_lr, NK_MAX(left_strength, right_strength), console->ctx->delta_time_seconds)) {
        if (left_strength >= right_strength)
            data->axis_left_fired = nk_true;
        else
            data->axis_right_fired = nk_true;
    }
}

/**
 * Handles the Touch and Drag Scrolling.
 */
static void nk_console_window_touch_drag(nk_console* console, nk_console_top_data* top_data) {
    struct nk_input* in = &console->ctx->input;
    if (nk_window_is_hovered(console->ctx) && nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT)) {
        struct nk_rect content = nk_window_get_content_region(console->ctx);
        top_data->drag_scroll_initiated = nk_input_is_mouse_hovering_rect(in, content);
        if (top_data->drag_scroll_initiated) {
            top_data->drag_scroll_origin = in->mouse.pos;
            nk_window_get_scroll(console->ctx, &top_data->drag_scroll_start_x, &top_data->drag_scroll_start_y);
            top_data->drag_scroll_active = nk_false;
        }
    }
    if (nk_input_is_mouse_down(in, NK_BUTTON_LEFT)) {
        if (top_data->drag_scroll_initiated) {
            float dy = top_data->drag_scroll_origin.y - in->mouse.pos.y;
            float dx = top_data->drag_scroll_origin.x - in->mouse.pos.x;
            if (!top_data->drag_scroll_active &&
                (dy * dy + dx * dx) > NK_CONSOLE_DRAG_THRESHOLD * NK_CONSOLE_DRAG_THRESHOLD) {
                top_data->drag_scroll_active = nk_true;
            }
            if (top_data->drag_scroll_active) {
                nk_uint sx = (nk_uint)NK_CLAMP(0.0f, (float)top_data->drag_scroll_start_x + dx, (float)top_data->drag_scroll_max_x);
                nk_uint sy = (nk_uint)NK_CLAMP(0.0f, (float)top_data->drag_scroll_start_y + dy, (float)top_data->drag_scroll_max_y);
                nk_window_set_scroll(console->ctx, sx, sy);
                top_data->input_processed = nk_true;
            }
        }
    }
    else {
        top_data->drag_scroll_active = nk_false;
        top_data->drag_scroll_initiated = nk_false;
    }
}

/**
 * Ensures a selectable active widget exists in parent.
 *
 * When the active widget is no longer selectable (disabled or hidden), focus moves to the nearest selectable sibling,
 * preferring the next one. Otherwise, the first selectable widget is picked.
 *
 * @param parent The parent console widget whose active widget should be validated.
 */
static void nk_console_ensure_active_widget(nk_console* parent) {
    if (parent->activeWidget == NULL) {
        nk_console_set_active_widget(nk_console_find_first_selectable(parent));
        return;
    }
    for (size_t i = 0; i < cvector_size(parent->children); ++i) {
        if (parent->children[i] == parent->activeWidget) {
            if (nk_console_selectable(parent->activeWidget)) {
                return;
            }
            nk_console* replacement = nk_console_find_nearest_selectable(parent, i + 1, i);
            if (replacement != NULL) {
                nk_console_set_active_widget(replacement);
            }
            else {
                nk_console_trigger_event(parent->activeWidget, NK_CONSOLE_EVENT_BLUR);
                parent->activeWidget = NULL;
            }
            return;
        }
    }
    nk_console_set_active_widget(nk_console_find_first_selectable(parent));
}

/**
 * Handles input on an active parent that has no selectable widget to receive it, so the user is never stuck.
 *
 * @param console The top-level console widget.
 * @param data The top-level data associated with the console.
 */
static void nk_console_check_empty_parent(nk_console* console, nk_console_top_data* data) {
    nk_console* active = data->active_parent->activeWidget;
    if (data->input_processed || (active != NULL && nk_console_selectable(active))) {
        return;
    }

    // LB/RB and Ctrl+Tab/Ctrl+Shift+Tab still switch windows.
    int direction = nk_console_tab_key_direction(console);
    if (nk_console_button_pushed(console, NK_GAMEPAD_BUTTON_LB)) {
        direction = -1;
    }
    else if (nk_console_button_pushed(console, NK_GAMEPAD_BUTTON_RB)) {
        direction = 1;
    }
    if (direction != 0 && nk_console_windows_step(console, direction)) {
        data->input_processed = nk_true;
    }
    // There is nothing to move to, so consume Up/Down.
    else if (nk_console_button_pushed(console, NK_GAMEPAD_BUTTON_UP) || nk_console_button_pushed(console, NK_GAMEPAD_BUTTON_DOWN)) {
        data->input_processed = nk_true;
    }
    // Back still leaves the parent.
    else if (nk_console_button_pushed(console, NK_GAMEPAD_BUTTON_B)) {
        nk_console_navigate_back(data->active_parent);
        data->input_processed = nk_true;
    }
}

/**
 * Invokes and erases all one-shot post-render events on the given console.
 *
 * @param console The top-level console whose post-render event queue should be processed.
 */
static void nk_console_process_post_render_events(nk_console* console) {
    size_t count = cvector_size(console->events);
    if (count == 0) {
        return;
    }
    for (size_t i = count; i-- > 0;) {
        if (console->events[i].type == NK_CONSOLE_EVENT_POST_RENDER_ONCE) {
            // Copy and erase the handler first, as the callback may add new events.
            nk_console_event_handler handler = console->events[i];
            cvector_erase(console->events, i);
            if (handler.callback != NULL) {
                handler.callback(handler.widget, handler.user_data);
            }
            if (handler.destructor != NULL) {
                handler.destructor(handler.widget, handler.user_data);
            }
        }
    }
}

/**
 * Recomputes drag-scroll bounds from the current window layout.
 *
 * @param console The top-level console widget.
 * @param data The top-level data associated with the console.
 */
static void nk_console_update_drag_scroll(nk_console* console, nk_console_top_data* data) {
    if (console->ctx->current == NULL) {
        return;
    }
    struct nk_rect content = nk_window_get_content_region(console->ctx);
    float rendered_h = console->ctx->current->layout->at_y - console->ctx->current->layout->bounds.y + console->ctx->current->layout->row.height;
    data->drag_scroll_max_y = (nk_uint)NK_MAX(0.0f, rendered_h - content.h);
    data->drag_scroll_max_x = (nk_uint)NK_MAX(0.0f, console->ctx->current->layout->max_x - console->ctx->current->layout->bounds.x - content.w);
}

/**
 * Renders the top-level console: processes input, renders children, and handles post-render events.
 *
 * @param console The top-level console widget to render.
 */
static void nk_console_render_top(nk_console* console) {
    nk_console_top_data* data = (nk_console_top_data*)console->data;
    nk_console_top_data* main_data = nk_console_window_main_data(console);
    if (console->ctx->current != NULL) {
        data->window_name = console->ctx->current->name;
    }
    if (console->type != NK_CONSOLE_WINDOW) {
        nk_console_windows_begin(console);
    }

    // Only the focused window receives input.
    data->input_processed = !nk_console_window_has_input(console);
    main_data->rendering = nk_true;
    data->tooltip_shown = nk_false;
    nk_console_axis_update(console);
    if (!data->input_processed) {
        nk_console_window_touch_drag(console, data);
    }
    nk_console_trigger_event(data->active_parent, NK_CONSOLE_EVENT_PRE_PARENT_RENDER);
    float status_bar_height = nk_console_status_bar_height(console);
    if (status_bar_height > 0) {
        nk_console_status_bar_reserve(console, status_bar_height);
    }
    nk_console_render_message(console);

    if (data->active_parent->children != NULL) {
        nk_console_ensure_active_widget(data->active_parent);
        for (size_t i = 0; i < cvector_size(data->active_parent->children); ++i) {
            nk_console_render(data->active_parent->children[i]);
        }
    }
    nk_console_check_empty_parent(console, data);

    if (status_bar_height > 0) {
        nk_console_status_bar_reserve(console, -status_bar_height);
        nk_console_status_bar_render(console, status_bar_height);
    }

    nk_console_process_post_render_events(console);

    // Release the widgets that were freed while rendering. Each one removes itself from the list.
    main_data->rendering = nk_false;
    while (cvector_size(main_data->pending_free) > 0) {
        nk_console_free(main_data->pending_free[cvector_size(main_data->pending_free) - 1]);
    }

    // Update drag scroll bounds so they're valid when called directly (e.g. SDL/GLFW) rather than via nk_console_render_window.
    nk_console_update_drag_scroll(console, data);
}

NK_API void nk_console_render(nk_console* console) {
    NK_ASSERT(console != NULL);
    if (!nk_console_is_visible(console)) {
        return;
    }

    // Push any styles. Skip the push when the effective style is already active.
    struct nk_style saved_style;
    nk_bool style_pushed = nk_console_style_begin(console, &saved_style);

    if (console->parent == NULL) {
        nk_console_render_top(console);

        // Finish the styles.
        nk_console_style_end(console, &saved_style, style_pushed);
        return;
    }

    struct nk_rect widget_bounds = console->render != NULL ? console->render(console) : nk_rect(0, 0, 0, 0);

    // Finish the styles.
    nk_console_style_end(console, &saved_style, style_pushed);

    if (widget_bounds.w <= 0 || widget_bounds.h <= 0) {
        return;
    }

    nk_console* top = nk_console_get_top(console);
    nk_console_top_data* top_data = (nk_console_top_data*)top->data;

    // When navigation targeted this widget, scroll the window to show it.
    if (top_data->scroll_to_widget == console) {
        struct nk_rect content_region = nk_window_get_content_region(console->ctx);
        nk_uint offsetx, offsety;
        nk_window_get_scroll(console->ctx, &offsetx, &offsety);
        if (widget_bounds.y + widget_bounds.h > content_region.y + content_region.h + (float)offsety) {
            nk_window_set_scroll(console->ctx, offsetx, (nk_uint)(widget_bounds.y + widget_bounds.h - content_region.y - content_region.h));
        }
        else if (widget_bounds.y < content_region.y + (float)offsety) {
            nk_window_set_scroll(console->ctx, offsetx, (nk_uint)(widget_bounds.y - content_region.y));
        }
        top_data->scroll_to_widget = NULL;
    }

    // Allow the mouse to switch focus to the widget.
    if (nk_input_is_mouse_moved(&console->ctx->input) && !nk_console_window_is_covered(top)) {
        nk_uint window_scroll_x, window_scroll_y;
        nk_window_get_scroll(console->ctx, &window_scroll_x, &window_scroll_y);
        widget_bounds.x -= (float)window_scroll_x;
        widget_bounds.y -= (float)window_scroll_y;
        if (top_data->input_processed == nk_false && nk_input_is_mouse_hovering_rect(&console->ctx->input, widget_bounds)) {
            if (nk_console_selectable(console)) {
                nk_console_set_active_widget(console);
                top_data->input_processed = nk_true;
            }
        }
    }
}

NK_API void* nk_console_malloc(nk_handle unused, void* old, nk_size size) {
    NK_UNUSED(unused);
    NK_UNUSED(old);
    return NK_CONSOLE_MALLOC(unused, old, size);
}

NK_API void nk_console_mfree(nk_handle unused, void* ptr) {
    NK_UNUSED(unused);
    if (ptr != NULL) {
        NK_CONSOLE_FREE(unused, ptr);
    }
}

/**
 * Create a top-level console, or a window, which acts like one.
 *
 * @param context The associated Nuklear context.
 * @param type Either NK_CONSOLE_PARENT or NK_CONSOLE_WINDOW.
 * @param data_size The size of the widget's data, which must start with nk_console_top_data.
 *
 * @internal
 */
static nk_console* nk_console_init_top(struct nk_context* context, nk_console_widget_type type, nk_size data_size) {
    nk_handle handle = {0};
    nk_console* console = (nk_console*)nk_console_malloc(handle, NULL, sizeof(nk_console));
    nk_zero(console, sizeof(nk_console));
    console->type = type;
    console->ctx = context;
    console->alignment = NK_TEXT_ALIGN_CENTERED;
    console->visible = nk_true;
    console->style_inherits = nk_true;

    nk_console_top_data* data = (nk_console_top_data*)nk_console_malloc(handle, NULL, data_size);
    nk_zero(data, data_size);
    data->axis_ud.timer = -1.0f;
    data->axis_lr.timer = -1.0f;
    data->gamepad_num = -1;
    data->active_parent = console;
    console->data = data;

    return console;
}

/**
 * Initialize a new nk_console.
 *
 * @param context The associated Nuklear context.
 */
NK_API nk_console* nk_console_init(struct nk_context* context) {
    return nk_console_init_top(context, NK_CONSOLE_PARENT, sizeof(nk_console_top_data));
}

/**
 * Renders the given console to a new window with the given properties.
 *
 * By using this method, nuklear_console has the ability to determine whether or not the scrollbar should be active.
 * Pass NK_WINDOW_SCROLL_AUTO_HIDE to only show the scrollbar, and reserve its space, when the content overflows.
 *
 * @param console The console to render.
 * @param title The title of the window.
 * @param bounds The bounds of the window.
 * @param flags The flags to apply to the window.
 *
 * @return The resulting size of the window.
 */
NK_API struct nk_rect nk_console_render_window(nk_console* console, const char* title, struct nk_rect bounds, nk_uint flags) {
    NK_ASSERT(console != NULL);
    NK_ASSERT(console->type == NK_CONSOLE_PARENT);
    nk_console_windows_begin(console);

    // Keep the main window behind the others, so that focusing it doesn't hide them.
    if (cvector_size(((nk_console_top_data*)console->data)->windows) > 0) {
        flags |= (nk_uint)NK_WINDOW_BACKGROUND;
    }

    struct nk_rect window_bounds = nk_console_render_nk_window(console, title, title, bounds, flags);
    nk_console_render_windows(console);
    return window_bounds;
}

/**
 * Renders the given top-level console or window inside a Nuklear window.
 *
 * @internal
 *
 * @see nk_console_render_window()
 */
static struct nk_rect nk_console_render_nk_window(nk_console* console, const char* name, const char* title, struct nk_rect bounds, nk_uint flags) {
    nk_console_top_data* top_data;
    struct nk_rect window_bounds;
    nk_bool no_footer;
    NK_ASSERT(console != NULL);

    // Determine if the scrollbar is needed.
    top_data = (nk_console_top_data*)console->data;
    if ((flags & NK_WINDOW_SCROLL_AUTO_HIDE) != 0) {
        if (top_data->scrollbar_hidden) {
            flags |= (nk_uint)NK_WINDOW_NO_SCROLLBAR;
        }
        else {
            flags &= ~(nk_uint)NK_WINDOW_NO_SCROLLBAR;
        }
    }

    // The console never scrolls sideways, so don't leave room at the bottom for a horizontal scrollbar. A scalable
    // window still needs it for its scaler.
    no_footer = (flags & NK_WINDOW_SCALABLE) == 0;
    if (no_footer) {
        nk_style_push_vec2(console->ctx, &console->ctx->style.window.scrollbar_size, nk_vec2(console->ctx->style.window.scrollbar_size.x, 0.0f));
    }

    // Process the Nuklear window.
    struct nk_style_window_header header = console->ctx->style.window.header;
    nk_console_window_header_style(console, &console->ctx->style.window.header);
    nk_bool shown = nk_begin_titled(console->ctx, name, title, bounds, flags);
    console->ctx->style.window.header = header;
    if (shown) {
        nk_console_render(console);
    }

    // Hidden windows have no layout.
    if (console->ctx->current->layout == NULL) {
        nk_end(console->ctx);
        if (no_footer) {
            nk_style_pop_vec2(console->ctx);
        }
        return bounds;
    }

    // After all elements have been rendered, update the layout flags.
    if ((flags & NK_WINDOW_SCROLL_AUTO_HIDE) != 0) {
        // Measure to the bottom of the last row, against the height available without the scrollbar's footer.
        struct nk_panel* layout = console->ctx->current->layout;
        float content_h = layout->at_y + layout->row.height - console->ctx->style.window.spacing.y - layout->bounds.y;
        top_data->scrollbar_hidden = content_h <= layout->bounds.h + layout->footer_height;
        if (top_data->scrollbar_hidden) {
            layout->flags |= (nk_uint)NK_WINDOW_NO_SCROLLBAR;
        }
        else {
            layout->flags &= ~(nk_uint)NK_WINDOW_NO_SCROLLBAR;
        }
    }

    // Calculate the content size and scroll bounds.
    {
        struct nk_rect content = nk_window_get_content_region(console->ctx);
        float rendered_h = console->ctx->current->layout->at_y - console->ctx->current->layout->bounds.y + console->ctx->current->layout->row.height;
        window_bounds = nk_window_get_bounds(console->ctx);
        window_bounds.h = window_bounds.h - content.h + rendered_h;
    }
    nk_console_update_drag_scroll(console, top_data);

    // Finish the window processing.
    nk_end(console->ctx);
    if (no_footer) {
        nk_style_pop_vec2(console->ctx);
    }
    return window_bounds;
}

/**
 * Free the given nk_console's data.
 */
NK_API void nk_console_free(nk_console* console) {
    if (console == NULL) {
        return;
    }
    nk_handle handle = {0};
    nk_console* top = nk_console_get_top(console);
    nk_console_top_data* top_data = top != console ? (nk_console_top_data*)top->data : NULL;

    // While rendering, the widget may still be in use, so detach it now and release it once rendering finishes.
    nk_console_top_data* main_data = nk_console_window_main_data(console);
    nk_bool deferred = main_data != NULL && main_data->rendering;
    if (deferred) {
        NK_ASSERT(console->type != NK_CONSOLE_PARENT && "The top-level console can't be freed while rendering");
        if (console->type == NK_CONSOLE_WINDOW) {
            nk_console_window_close(console);
            return;
        }
        for (size_t i = 0; i < cvector_size(main_data->pending_free); ++i) {
            if (main_data->pending_free[i] == console) {
                return;
            }
        }
        cvector_push_back(main_data->pending_free, console);
    }

    // Free the additional windows, or remove this one from the main console.
    if (console->type == NK_CONSOLE_PARENT && console->data != NULL) {
        nk_console_windows_free(console);
    }
    else if (console->type == NK_CONSOLE_WINDOW && console->data != NULL) {
        nk_console_window_detach(console);
    }

    // Detach from the parent. When freed through nk_console_free_children(), the parent's children are already detached.
    nk_console* parent = console->parent;
    if (parent != NULL) {
        for (size_t i = 0; i < cvector_size(parent->children); ++i) {
            if (parent->children[i] != console) {
                continue;
            }
            cvector_erase(parent->children, i);

            // Keep the row's active child index pointing at the same widget.
            if (parent->type == NK_CONSOLE_ROW && parent->data != NULL) {
                nk_console_row_data* row_data = (nk_console_row_data*)parent->data;
                if (row_data->activeChild > (int)i) {
                    row_data->activeChild--;
                }
            }

            // Move focus to the nearest selectable sibling, preferring the one that took its place.
            if (parent->activeWidget == console) {
                parent->activeWidget = NULL;
                nk_console_set_active_widget(nk_console_find_nearest_selectable(parent, i, i));
            }
            break;
        }
        if (parent->activeWidget == console) {
            parent->activeWidget = NULL;
        }
    }

    // Make sure the top doesn't keep dangling pointers to this widget.
    if (top_data != NULL) {
        if (top_data->scroll_to_widget == console) {
            top_data->scroll_to_widget = NULL;
        }
        if (top_data->tooltip_last != NULL && top_data->tooltip_last == console->tooltip) {
            top_data->tooltip_last = NULL;
        }

        // When the active parent is this widget or one of its descendants, switch to the closest navigable ancestor.
        for (nk_console* p = top_data->active_parent; p != NULL; p = p->parent) {
            if (p == console) {
                nk_console* destination = parent;
                while (destination != top && (destination->type == NK_CONSOLE_ROW || destination->type == NK_CONSOLE_TREE)) {
                    destination = destination->parent != NULL ? destination->parent : top;
                }
                nk_console_set_active_parent(destination);
                break;
            }
        }
    }
    if (deferred) {
        // Trees and tabs show widgets that are still in the parent, so detach those too.
        if (console->type == NK_CONSOLE_TREE || console->type == NK_CONSOLE_TAB || console->type == NK_CONSOLE_TABS) {
            nk_console_free_children(console);
        }
        return;
    }

    if (top_data != NULL) {
        // The widget is no longer pending. Release its pending children first, as they still refer to it.
        for (size_t i = cvector_size(main_data->pending_free); i-- > 0;) {
            if (main_data->pending_free[i] == console) {
                cvector_erase(main_data->pending_free, i);
            }
            else if (main_data->pending_free[i]->parent == console) {
                nk_console_free(main_data->pending_free[i]);
                i = cvector_size(main_data->pending_free);
            }
        }

        // Drop its post-render events that haven't been invoked, as they're stored on the top.
        for (size_t i = cvector_size(top->events); i-- > 0;) {
            if (top->events[i].type == NK_CONSOLE_EVENT_POST_RENDER_ONCE && top->events[i].widget == console) {
                nk_console_event_handler handler = top->events[i];
                cvector_erase(top->events, i);
                nk_console_event_handler_destroy(console, &handler);
            }
        }
    }

    // Clean up the events
    if (console->events != NULL) {
        nk_console_trigger_event(console, NK_CONSOLE_EVENT_DESTROYED);

        // Destroy all event handlers.
        for (size_t i = 0; i < cvector_size(console->events); ++i) {
            nk_console_event_handler_destroy(console, &console->events[i]);
        }

        cvector_free(console->events);
        console->events = NULL;
    }

    // Clear any component-specific data.
    if (console->data != NULL) {
        // Free the top data.
        if (console->type == NK_CONSOLE_PARENT || console->type == NK_CONSOLE_WINDOW) {
            nk_console_top_data* data = (nk_console_top_data*)console->data;
            if (data->messages != NULL) {
                cvector_free(data->messages);
                data->messages = NULL;
            }
            cvector_free(data->pending_free);
        }

        nk_console_mfree(handle, console->data);
        console->data = NULL;
    }

    // Clear all the children
    nk_console_free_children(console);

    nk_console_set_label(console, NULL, 0);
    nk_console_set_tooltip(console, NULL);
    nk_console_mfree(handle, console);
}

NK_API void* nk_console_user_data(nk_console* console) {
    nk_console* top = nk_console_window_main(console);
    NK_ASSERT(top != NULL);

    return ((nk_console_top_data*)top->data)->user_data;
}

NK_API void nk_console_set_user_data(nk_console* console, void* user_data) {
    nk_console* top = nk_console_window_main(console);
    NK_ASSERT(top != NULL);

    nk_console_top_data* data = (nk_console_top_data*)top->data;
    data->user_data = user_data;
}

NK_API void nk_console_set_disabled(nk_console* widget, nk_bool disabled) {
    NK_ASSERT(widget != NULL);
    widget->disabled = disabled;
}

NK_API nk_bool nk_console_is_disabled(nk_console* widget) {
    NK_ASSERT(widget != NULL);
    return widget->disabled;
}

NK_API void nk_console_free_children(nk_console* console) {
    NK_ASSERT(console != NULL);

    // Trees and tabs show widgets that are siblings in their parent, so free those too.
    if (console->data != NULL && console->type == NK_CONSOLE_TREE) {
        nk_console_tree_free_referenced(console);
    }
    else if (console->data != NULL && console->type == NK_CONSOLE_TAB) {
        nk_console_tab_free_referenced(console);
    }

    if (console->children == NULL) {
        return;
    }

    // Since there won't be any children, make sure to unselect any active child.
    console->activeWidget = NULL;

    // Detach the children first so that nk_console_free() doesn't erase them while iterating.
    struct nk_console** children = console->children;
    console->children = NULL;

    // Clear them all.
    for (struct nk_console** it = cvector_begin(children); it != cvector_end(children); ++it) {
        if (*it != NULL) {
            nk_console_free(*it);
            *it = NULL;
        }
    }

    cvector_free(children);
}

/**
 * Set up the layout of a widget, based on the amount of columns specified.
 *
 * @see nk_layout_row_dynamic()
 * @see nk_layout_row_push()
 * @see nk_console::columns
 */
NK_API void nk_console_layout_widget(nk_console* widget) {
    NK_ASSERT(widget != NULL);

    // If the widget has 0 columns, don't do anything.
    if (widget->columns <= 0) {
        return;
    }

    // If we're rendering a row, use the parent's columns to determine the width of the widget.
    if (widget->parent != NULL && widget->parent->type == NK_CONSOLE_ROW) {
        // Calculate how wide the widget's column should be.
        if (widget->parent->columns > 0) { // Avoid division by 0
            nk_layout_row_push(widget->ctx, (float)widget->columns / (float)widget->parent->columns);
        }

        return;
    }

    // Since we're not within a row, the widget owns the whole row.
    nk_layout_row_dynamic(widget->ctx, nk_console_layout_height(widget), widget->columns);
}

NK_API void nk_console_set_gamepads(nk_console* console, struct nk_gamepads* gamepads) {
    nk_console* top = nk_console_window_main(console);
    NK_ASSERT(top != NULL);

    nk_console_top_data* data = (nk_console_top_data*)top->data;
    NK_ASSERT(data != NULL);

    data->gamepads = gamepads;
}

NK_API struct nk_gamepads* nk_console_get_gamepads(nk_console* console) {
    nk_console* top = nk_console_window_main(console);
    NK_ASSERT(top != NULL);

    nk_console_top_data* data = (nk_console_top_data*)top->data;
    NK_ASSERT(data != NULL);
    return data->gamepads;
}

NK_API void nk_console_set_gamepad_num(nk_console* console, int num) {
    nk_console* top = nk_console_window_main(console);
    NK_ASSERT(top != NULL);
    nk_console_top_data* data = (nk_console_top_data*)top->data;
    NK_ASSERT(data != NULL);
    data->gamepad_num = num;
}

NK_API int nk_console_get_gamepad_num(nk_console* console) {
    nk_console* top = nk_console_window_main(console);
    NK_ASSERT(top != NULL);
    nk_console_top_data* data = (nk_console_top_data*)top->data;
    NK_ASSERT(data != NULL);
    return data->gamepad_num;
}

NK_API void nk_console_navigate_back(nk_console* leaving_parent) {
    NK_ASSERT(leaving_parent != NULL);
    nk_console* top = nk_console_get_top(leaving_parent);
    nk_console_top_data* data = (nk_console_top_data*)top->data;
    if (leaving_parent == top) {
        // Still trigger the back event if we're trying to leave the top.
        nk_console_trigger_event(leaving_parent, NK_CONSOLE_EVENT_BACK);
        data->input_processed = nk_true;
        if (top->type == NK_CONSOLE_WINDOW && (((nk_console_window_data*)top->data)->flags & NK_WINDOW_CLOSABLE) != 0) {
            nk_console_window_close(top);
        }
        return;
    }

    // Traverse up until we're not on a row or tree. Rows and trees can't act as
    // active parents (their children render through the container, not directly),
    // so keep skipping them and let target track the direct child of the
    // destination, so focus lands on a navigable widget.
    nk_console* target = leaving_parent;
    while (target != top && (target->type == NK_CONSOLE_ROW || target->type == NK_CONSOLE_TREE)) {
        target = (target->parent != NULL) ? target->parent : top;
    }

    // Verify the destination, and find the target.
    nk_console* destination = (target->parent != NULL) ? target->parent : top;
    while (destination != top && (destination->type == NK_CONSOLE_ROW || destination->type == NK_CONSOLE_TREE)) {
        target = destination;
        destination = (destination->parent != NULL) ? destination->parent : top;
    }

    nk_console_set_active_parent(destination);
    nk_console_set_active_widget(target);
    if (data != NULL) {
        data->scroll_to_widget = target;
        data->input_processed = nk_true;
    }
    nk_console_trigger_event(leaving_parent, NK_CONSOLE_EVENT_BACK);
}

NK_API nk_console* nk_console_find_by_path(nk_console* console, const char* path) {
    NK_ASSERT(console != NULL);
    NK_ASSERT(path != NULL);

    nk_console* current = nk_console_get_top(console);
    if (path[0] == '\0') {
        return current;
    }
    if (path[0] == '/') {
        path++;
    }

    char segment[256];
    while (path[0] != '\0') {
        const char* slash = NK_STRCHR(path, '/');
        int len = (slash != NULL) ? (int)(slash - path) : (int)nk_strlen(path);
        if (len == 0) {
            path++;
            continue;
        }

        int copy_len = len < 255 ? len : 255;
        NK_MEMCPY(segment, path, (nk_size)copy_len);
        segment[copy_len] = '\0';

        nk_console* found = NULL;
        if (current->children != NULL) {
            for (size_t i = 0; i < cvector_size(current->children); i++) {
                nk_console* child = current->children[i];
                if (child == NULL || child->label == NULL) {
                    continue;
                }
                int label_len = child->label_length > 0
                                    ? child->label_length
                                    : (int)nk_strlen(child->label);
                if (label_len == copy_len &&
                    NK_STRNCMP(child->label, segment, (size_t)copy_len) == 0) {
                    found = child;
                    break;
                }
            }
        }
        if (found == NULL) {
            return NULL;
        }
        current = found;
        path += len;
        if (path[0] == '/') {
            path++;
        }
    }
    return current;
}

NK_API nk_bool nk_console_navigate_to_path(nk_console* console, const char* path) {
    nk_console* target = nk_console_find_by_path(console, path);
    if (target == NULL) {
        return nk_false;
    }

    if (target->children != NULL) {
        nk_console_set_active_parent(target);
    }
    else {
        // Focus the target before switching parents, so that the parent switch scrolls to it.
        nk_console_set_active_widget(target);
        if (target->parent != NULL) {
            nk_console_set_active_parent(target->parent);
        }
    }
    return nk_true;
}

NK_API nk_bool nk_console_button_pushed(nk_console* console, int button) {
    NK_ASSERT(console != NULL);

    // Get the top console.
    if (console->parent != NULL) {
        console = nk_console_get_top(console);
    }
    if (!nk_console_window_has_input(console)) {
        return nk_false;
    }

    // Gamepad
    nk_console_top_data* data = (nk_console_top_data*)console->data;
    if (nk_gamepad_is_button_released(nk_console_get_gamepads(console), nk_console_get_gamepad_num(console), (enum nk_gamepad_button)button)) {
        return nk_true;
    }

    // Keyboard/Mouse/Axis
    switch (button) {
        case NK_GAMEPAD_BUTTON_UP: return data->axis_up_fired || nk_input_is_key_released(&console->ctx->input, NK_KEY_UP);
        case NK_GAMEPAD_BUTTON_DOWN: return data->axis_down_fired || nk_input_is_key_released(&console->ctx->input, NK_KEY_DOWN);
        case NK_GAMEPAD_BUTTON_LEFT: return data->axis_left_fired || nk_input_is_key_released(&console->ctx->input, NK_KEY_LEFT);
        case NK_GAMEPAD_BUTTON_RIGHT: return data->axis_right_fired || nk_input_is_key_released(&console->ctx->input, NK_KEY_RIGHT);
        case NK_GAMEPAD_BUTTON_A: return nk_input_is_key_released(&console->ctx->input, NK_KEY_ENTER);
        case NK_GAMEPAD_BUTTON_B:
            // Escape Key
            return nk_input_is_key_released(&console->ctx->input, NK_CONSOLE_KEY_BACK) ||
                   // Mouse Back Button
                   (nk_input_is_mouse_pressed(&console->ctx->input, NK_BUTTON_X1) && nk_window_is_hovered(console->ctx));
        // case NK_GAMEPAD_BUTTON_X: return nk_input_is_key_pressed(&console->ctx->input, NK_KEY_A);
        // case NK_GAMEPAD_BUTTON_Y: return nk_input_is_key_pressed(&console->ctx->input, NK_KEY_S);
        case NK_GAMEPAD_BUTTON_LB: return nk_input_is_key_released(&console->ctx->input, NK_KEY_UP) && nk_input_is_key_down(&console->ctx->input, NK_KEY_SHIFT);
        case NK_GAMEPAD_BUTTON_RB: return nk_input_is_key_released(&console->ctx->input, NK_KEY_DOWN) && nk_input_is_key_down(&console->ctx->input, NK_KEY_SHIFT);
        case NK_GAMEPAD_BUTTON_BACK:
            return nk_input_is_key_released(&console->ctx->input, NK_KEY_SHIFT);
            // case NK_GAMEPAD_BUTTON_START: return nk_input_is_key_pressed(&console->ctx->input, NK_KEY_UP);
    }

    return nk_false;
}

NK_API nk_bool nk_console_button_down(nk_console* console, int button) {
    NK_ASSERT(console != NULL);

    if (console->parent != NULL) {
        console = nk_console_get_top(console);
    }
    if (!nk_console_window_has_input(console)) {
        return nk_false;
    }

    // Gamepad
    if (nk_gamepad_is_button_down(nk_console_get_gamepads(console), nk_console_get_gamepad_num(console), (enum nk_gamepad_button)button)) {
        return nk_true;
    }

    // Keyboard/Mouse
    switch (button) {
        case NK_GAMEPAD_BUTTON_UP: return nk_input_is_key_down(&console->ctx->input, NK_KEY_UP);
        case NK_GAMEPAD_BUTTON_DOWN: return nk_input_is_key_down(&console->ctx->input, NK_KEY_DOWN);
        case NK_GAMEPAD_BUTTON_LEFT: return nk_input_is_key_down(&console->ctx->input, NK_KEY_LEFT);
        case NK_GAMEPAD_BUTTON_RIGHT: return nk_input_is_key_down(&console->ctx->input, NK_KEY_RIGHT);
    }

    return nk_false;
}

NK_API void nk_console_add_child(nk_console* parent, nk_console* child) {
    NK_ASSERT(parent != NULL);
    NK_ASSERT(child != NULL);

    // If we are adding it to a TREE, insert child as a sibling so navigation works naturally.
    if (parent->type == NK_CONSOLE_TREE && parent->parent != NULL && parent->data != NULL) {
        // The tree shows the child only while it is expanded.
        child->container = parent;
        child->hidden = !nk_console_tree_expanded(parent);

        // Insert position: immediately after the tree and all the widgets it shows.
        int widget_index = nk_console_get_widget_index(parent);
        if (widget_index < 0) {
            child->parent = parent;
            cvector_push_back(parent->children, child);
            nk_console_tree_reference(parent, child);
            return;
        }

        // We are adding it to the middle of the parent, so insert accordingly.
        size_t insert_pos = nk_console_container_end(parent);
        child->parent = parent->parent;
        cvector_insert(parent->parent->children, insert_pos, child);
        nk_console_tree_reference(parent, child);
        return;
    }

    // If we are adding it to a TAB, insert child as a sibling of the tabs widget so navigation works naturally.
    if (parent->type == NK_CONSOLE_TAB && parent->data != NULL && parent->parent != NULL && parent->parent->parent != NULL) {
        nk_console* tabs = parent->parent;
        int widget_index = nk_console_get_widget_index(tabs);
        if (widget_index >= 0) {
            // Insert position: immediately after the tabs widget and all the widgets its tabs show.
            size_t insert_pos = nk_console_container_end(tabs);
            child->parent = tabs->parent;
            cvector_insert(tabs->parent->children, insert_pos, child);
            nk_console_tab_reference(parent, child);
            return;
        }
    }

    child->parent = parent;
    cvector_push_back(parent->children, child);

    // If we added a child to a row, make sure to let the row know a new widget was added.
    if (parent->type == NK_CONSOLE_ROW) {
        struct nk_console_row_data* data = (struct nk_console_row_data*)parent->data;
        if (data != NULL && data->widgets_added == nk_true) {
            nk_console_row_end(parent);
        }
    }
}

#ifdef __cplusplus
}
#endif

#endif
#endif
