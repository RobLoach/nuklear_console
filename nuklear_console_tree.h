#ifndef NK_CONSOLE_TREE_H__
#define NK_CONSOLE_TREE_H__

typedef struct nk_console_tree_data {
    struct nk_console_button_data button; /** Inherited from button */
    struct nk_console** referenced_children; /** A list of the children this tree holds. */
    nk_bool accordion; /** When expanded, collapse sibling trees that also have accordion set. */
} nk_console_tree_data;

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * Create a Tree widget.
 *
 * @param parent The parent widget.
 * @param label The label for the widget
 * @param expanded The starting state of whether or not the tree should be expanded.
 *
 * @return The created widget.
 */
NK_API nk_console* nk_console_tree(nk_console* parent, const char* label, nk_bool expanded);

/**
 * Retrieves whether or not the given tree is expanded.
 *
 * @param tree The tree widget to check against.
 * @return True if the tree is opened, false otherwise.
 */
NK_API nk_bool nk_console_tree_expanded(nk_console* tree);

/**
 * Expand or collapse the given tree.
 *
 * @param tree The tree widget to expand/collapse.
 * @param expanded True to expand the tree, false to collapse.
 * @return True if the tree is now opened, false otherwise.
 */
NK_API nk_bool nk_console_tree_set_expanded(nk_console* tree, nk_bool expanded);

/**
 * Set whether or not the tree acts as part of an accordion.
 *
 * When an accordion tree is expanded, its sibling accordion trees collapse. Siblings are the trees sharing the
 * same parent and container, so trees within a row, tab or another tree only collapse their own neighbours.
 * Enabling accordion doesn't collapse anything by itself, it applies the next time the tree is expanded.
 *
 * @param tree The tree widget.
 * @param accordion True to collapse sibling accordion trees when this tree expands.
 */
NK_API void nk_console_tree_set_accordion(nk_console* tree, nk_bool accordion);

/**
 * Retrieves whether or not the tree acts as part of an accordion.
 *
 * @param tree The tree widget.
 * @return True if the tree collapses its sibling accordion trees when expanded, false otherwise.
 */
NK_API nk_bool nk_console_tree_get_accordion(nk_console* tree);

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_TREE_H__

#if defined(NK_CONSOLE_IMPLEMENTATION) && !defined(NK_CONSOLE_HEADER_ONLY)
#ifndef NK_CONSOLE_TREE_IMPLEMENTATION_ONCE
#define NK_CONSOLE_TREE_IMPLEMENTATION_ONCE

#if defined(__cplusplus)
extern "C" {
#endif

NK_API nk_bool nk_console_tree_expanded(nk_console* tree) {
    NK_ASSERT(tree != NULL);
    NK_ASSERT(tree->data != NULL);
    NK_ASSERT(tree->type == NK_CONSOLE_TREE);
    nk_console_tree_data* data = (nk_console_tree_data*)tree->data;
    return (data->button.symbol == NK_SYMBOL_TRIANGLE_DOWN) ? nk_true : nk_false;
}

/**
 * Applies the expansion or collapse of the tree.
 *
 * @param tree The tree to act on.
 * @param expanded True to expand the widget, false to collapse.
 */
static void nk_console_tree_apply_expanded(nk_console* tree, nk_bool expanded) {
    nk_console_tree_data* data = (nk_console_tree_data*)tree->data;
    data->button.symbol = expanded ? NK_SYMBOL_TRIANGLE_DOWN : NK_SYMBOL_TRIANGLE_RIGHT;

    // Show or hide the children of the tree, leaving their own visible flag to the user.
    nk_console** referenced_children = data->referenced_children;
    for (size_t i = 0; i < cvector_size(referenced_children); i++) {
        if (referenced_children[i] != NULL) {
            referenced_children[i]->hidden = !expanded;
        }
    }

    // When collapsing, move focus off of any hidden child onto the tree itself.
    if (!expanded && tree->parent != NULL && tree->parent->activeWidget != NULL && nk_console_is_within(tree->parent->activeWidget, tree)) {
        nk_console_set_active_widget(tree);
    }

    // Force the scrollbar to update if needed.
    nk_console* top = nk_console_get_top(tree);
    if (top != NULL && top->data != NULL) {
        nk_console_top_data* top_data = (nk_console_top_data*)top->data;
        top_data->scroll_to_widget = tree;
        top_data->scrollbar_hidden = nk_true;
    }
}

/**
 * When the given accordion tree expands, collapse its sibling accordion trees.
 *
 * @param tree The tree that is expanding.
 */
static void nk_console_tree_collapse_siblings(nk_console* tree) {
    nk_console_tree_data* data = (nk_console_tree_data*)tree->data;
    if (!data->accordion || tree->parent == NULL) {
        return;
    }

    // The change events may add or remove widgets, so always go through the parent's current children.
    for (size_t i = 0; i < cvector_size(tree->parent->children); i++) {
        nk_console* sibling = tree->parent->children[i];
        if (sibling == tree || sibling->type != NK_CONSOLE_TREE || sibling->data == NULL || sibling->container != tree->container) {
            continue;
        }
        if (!((nk_console_tree_data*)sibling->data)->accordion || !nk_console_tree_expanded(sibling)) {
            continue;
        }

        // Focus moves to the expanding tree rather than the header of the collapsing one.
        nk_console* active = tree->parent->activeWidget;
        if (active != NULL && nk_console_is_within(active, sibling)) {
            nk_console_set_active_widget(tree);
        }

        nk_console_tree_apply_expanded(sibling, nk_false);
        nk_console_trigger_event(sibling, NK_CONSOLE_EVENT_CHANGED);
    }
}

NK_API nk_bool nk_console_tree_set_expanded(nk_console* tree, nk_bool expanded) {
    NK_ASSERT(tree != NULL);
    NK_ASSERT(tree->data != NULL);
    NK_ASSERT(tree->type == NK_CONSOLE_TREE);

    nk_bool current = nk_console_tree_expanded(tree);
    if (expanded) {
        nk_console_tree_collapse_siblings(tree);
    }
    nk_console_tree_apply_expanded(tree, expanded);
    if (current != expanded) {
        nk_console_trigger_event(tree, NK_CONSOLE_EVENT_CHANGED);
    }
    return expanded;
}

static void nk_console_tree_event_clicked(nk_console* tree, void* user_data) {
    NK_ASSERT(tree != NULL);
    NK_ASSERT(tree->data != NULL);
    NK_UNUSED(user_data);
    nk_console_tree_set_expanded(tree, !nk_console_tree_expanded(tree));
}

NK_API void nk_console_tree_set_accordion(nk_console* tree, nk_bool accordion) {
    NK_ASSERT(tree != NULL);
    NK_ASSERT(tree->data != NULL);
    NK_ASSERT(tree->type == NK_CONSOLE_TREE);
    ((nk_console_tree_data*)tree->data)->accordion = accordion;
}

NK_API nk_bool nk_console_tree_get_accordion(nk_console* tree) {
    NK_ASSERT(tree != NULL);
    NK_ASSERT(tree->data != NULL);
    NK_ASSERT(tree->type == NK_CONSOLE_TREE);
    return ((nk_console_tree_data*)tree->data)->accordion;
}

static struct nk_rect nk_console_tree_render(nk_console* tree) {
    NK_ASSERT(tree != NULL);
    NK_ASSERT(tree->data != NULL);

    // Delegate rendering to the button renderer.
    struct nk_rect bounds = nk_console_button_render(tree);

    // Handle LEFT/RIGHT key presses to collapse/expand when this tree is active.
    if (nk_console_is_active_widget(tree)) {
        nk_console* top = nk_console_get_top(tree);
        nk_console_top_data* top_data = (nk_console_top_data*)top->data;
        if (!top_data->input_processed) {
            if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_RIGHT) && !nk_console_tree_expanded(tree)) {
                nk_console_tree_set_expanded(tree, nk_true);
                top_data->input_processed = nk_true;
            }
            else if (nk_console_button_pushed(top, NK_GAMEPAD_BUTTON_LEFT) && nk_console_tree_expanded(tree)) {
                nk_console_tree_set_expanded(tree, nk_false);
                top_data->input_processed = nk_true;
            }
        }
    }

    return bounds;
}

/**
 * Forget a widget the tree references when the widget is freed.
 */
static void nk_console_tree_child_destroyed(nk_console* child, void* user_data) {
    nk_console* tree = (nk_console*)user_data;
    nk_console_tree_data* data = (nk_console_tree_data*)tree->data;
    for (size_t i = 0; i < cvector_size(data->referenced_children); i++) {
        if (data->referenced_children[i] == child) {
            cvector_erase(data->referenced_children, i);
            break;
        }
    }
}

/**
 * Have the tree show the given widget, which is a sibling of the tree.
 */
static void nk_console_tree_reference(nk_console* tree, nk_console* child) {
    nk_console_tree_data* data = (nk_console_tree_data*)tree->data;
    cvector_push_back(data->referenced_children, child);
    nk_console_add_event_handler(child, NK_CONSOLE_EVENT_DESTROYED, &nk_console_tree_child_destroyed, tree, NULL);
}

/**
 * Free all the widgets the tree references, removing them from the parent.
 */
static void nk_console_tree_free_referenced(nk_console* tree) {
    nk_console_tree_data* data = (nk_console_tree_data*)tree->data;

    // Always take the first, as freeing a child may change the list.
    while (cvector_size(data->referenced_children) > 0) {
        nk_console* child = data->referenced_children[0];
        cvector_erase(data->referenced_children, 0);
        child->container = NULL;

        // The child is going away, so stop listening for it being destroyed.
        nk_console_remove_event_handler(child, NK_CONSOLE_EVENT_DESTROYED, &nk_console_tree_child_destroyed, tree);

        // Free it up, which also removes it from the parent. When the parent is freeing all
        // its children, they're already detached from it, and the parent frees them itself.
        if (nk_console_get_widget_index(child) >= 0) {
            nk_console_free(child);
        }
    }
}

static void nk_console_tree_event_destroyed(nk_console* tree, void* user_data) {
    NK_ASSERT(tree != NULL);
    NK_ASSERT(tree->data != NULL);
    NK_UNUSED(user_data);
    nk_console_tree_data* data = (nk_console_tree_data*)tree->data;
    if (data->referenced_children == NULL) {
        return;
    }

    nk_console_tree_free_referenced(tree);
    cvector_free(data->referenced_children);
    data->referenced_children = NULL;
}

NK_API nk_console* nk_console_tree(nk_console* parent, const char* label, nk_bool expanded) {
    NK_ASSERT(parent != NULL);
    // Create the widget data.
    nk_console_tree_data* data = (nk_console_tree_data*)NK_CONSOLE_MALLOC(nk_handle_id(0), NULL, sizeof(nk_console_tree_data));
    if (data == NULL) {
        return NULL;
    }
    nk_zero(data, sizeof(nk_console_tree_data));

    nk_console* widget = nk_console_label(parent, label);
    if (widget == NULL) {
        NK_CONSOLE_FREE(nk_handle_id(0), data);
        return NULL;
    }
    widget->type = NK_CONSOLE_TREE;
    widget->data = (void*)data;
    widget->selectable = nk_true;
    widget->columns = 1;
    widget->render = nk_console_tree_render;
    data->button.symbol = expanded ? NK_SYMBOL_TRIANGLE_DOWN : NK_SYMBOL_TRIANGLE_RIGHT;
    nk_console_add_event(widget, NK_CONSOLE_EVENT_DESTROYED, &nk_console_tree_event_destroyed);
    nk_console_add_event(widget, NK_CONSOLE_EVENT_CLICKED, &nk_console_tree_event_clicked);

    return widget;
}

#if defined(__cplusplus)
}
#endif

#endif // NK_CONSOLE_TREE_IMPLEMENTATION_ONCE
#endif // NK_CONSOLE_IMPLEMENTATION
