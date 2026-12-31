# pntr
find_package(pntr QUIET)
if (NOT pntr_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        pntr
        GIT_REPOSITORY https://github.com/RobLoach/pntr.git
        GIT_TAG e35ee91d2fdeb5402173a07ba367c2529a4af820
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
        GIT_TAG fc5bb0c1a0cb02093466bafcd1a9e1766a9d1c59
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

# nuklear_console_tcl_test
find_package(MicroTCL QUIET)
if (NOT MicroTCL_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        MicroTCL
        GIT_REPOSITORY https://github.com/RobLoach/MicroTCL.git
        GIT_TAG v0.3.2
    )
    set(FETCHCONTENT_QUIET NO)
    FetchContent_MakeAvailable(MicroTCL)
endif()
add_executable(nuklear_console_tcl_test nuklear_console_tcl_test.c)
target_link_libraries(nuklear_console_tcl_test PRIVATE
    nuklear_console
    pntr
    pntr_nuklear
    MicroTCL::MicroTCL
)
if (NOT NUKLEAR_CONSOLE_GAMEPAD)
    target_compile_definitions(nuklear_console_tcl_test PRIVATE NK_CONSOLE_NO_GAMEPAD)
endif()
add_test(NAME nuklear_console_tcl_test
    COMMAND nuklear_console_tcl_test
)
