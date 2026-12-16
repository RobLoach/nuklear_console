# pntr
find_package(pntr QUIET)
if (NOT pntr_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        pntr
        GIT_REPOSITORY https://github.com/RobLoach/pntr.git
        GIT_TAG de5863f445ca4bcd186a9824af7ef672a83d950e
    )
    set(FETCHCONTENT_QUIET NO)
    FetchContent_MakeAvailable(pntr)
endif()

# pntr_nuklear
find_package(pntr_nuklear QUIET)
if (NOT pntr_nuklear_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        pntr_nuklear
        GIT_REPOSITORY https://github.com/RobLoach/pntr_nuklear.git
        GIT_TAG 519bdafc6ee7157409369016aa56d165933943a8
    )
    set(FETCHCONTENT_QUIET NO)
    FetchContent_MakeAvailable(pntr_nuklear)
endif()

# nuklear_console_test
add_executable(nuklear_console_test nuklear_console_test.c)
target_compile_options(nuklear_console_test PRIVATE -Wall -Wextra -Wconversion -Wsign-conversion)
target_link_libraries(nuklear_console_test PUBLIC
    nuklear_console
    pntr
    pntr_nuklear
)
if (NUKLEAR_CONSOLE_TINTED)
    target_link_libraries(nuklear_console_test PUBLIC nuklear_tinted)
    target_compile_definitions(nuklear_console_test PRIVATE NK_CONSOLE_TEST_THEME)
endif()
if (NUKLEAR_CONSOLE_GAMEPAD)
    target_link_libraries(nuklear_console_test PUBLIC nuklear_gamepad)
else()
    target_compile_definitions(nuklear_console_test PRIVATE NK_CONSOLE_NO_GAMEPAD)
endif()

# Copy the resources
file(GLOB resources resources/*)
set(test_resources)
list(APPEND test_resources ${resources})
file(COPY ${test_resources} DESTINATION "resources/")

# Set up the test
add_test(NAME nuklear_console_test
    COMMAND nuklear_console_test
)
