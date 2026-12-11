// Compiles the implementation with only nuklear.h and nuklear_console.h, so
// that any libc function used without its header fails the build.
// No NK_INCLUDE_DEFAULT_ALLOCATOR, as that would pull in <stdlib.h>.

#define NK_BUTTON_TRIGGER_ON_RELEASE
#define NK_IMPLEMENTATION
#include "nuklear.h"

static void* test_alloc(nk_handle handle, void* old, nk_size size) {
    NK_UNUSED(handle);
    NK_UNUSED(old);
    NK_UNUSED(size);
    return 0;
}

static void test_free(nk_handle handle, void* ptr) {
    NK_UNUSED(handle);
    NK_UNUSED(ptr);
}

#define NK_CONSOLE_MALLOC test_alloc
#define NK_CONSOLE_FREE test_free
#define NK_CONSOLE_IMPLEMENTATION
#include "nuklear_console.h"

int main(void) {
    return 0;
}
