#ifndef NK_CONSOLE_HPP__
#define NK_CONSOLE_HPP__

#include <new>
#include <type_traits>
#include <utility>

template <typename T>
void nk_console_event_handler_call(nk_console* widget, void* user_data) {
    T* t = reinterpret_cast<T*>(user_data);
    (*t)(widget);
}

template <typename T>
void nk_console_event_handler_destroy(nk_console*, void* user_data) {
    T* t = reinterpret_cast<T*>(user_data);
    t->~T();
    nk_console_mfree(nk_handle_id(0), user_data);
}

template <typename T>
void nk_console_add_event_handler(nk_console* widget, nk_console_event_type type, T&& t) {
    // Store a copy of named callables, and move temporary ones.
    typedef typename std::decay<T>::type Callable;
    void* memory = nk_console_malloc(nk_handle_id(0), nullptr, sizeof(Callable));
    Callable* user_data = new (memory) Callable(std::forward<T>(t));
    nk_console_add_event_handler(widget, type, &nk_console_event_handler_call<Callable>, user_data, &nk_console_event_handler_destroy<Callable>);
}

template <typename T>
nk_console* nk_console_button_onclick_handler(nk_console* parent, const char* text, T&& t) {
    nk_console* button = nk_console_button(parent, text);
    nk_console_add_event_handler(button, NK_CONSOLE_EVENT_CLICKED, std::forward<T>(t));
    return button;
}

#endif  // NK_CONSOLE_HPP__
