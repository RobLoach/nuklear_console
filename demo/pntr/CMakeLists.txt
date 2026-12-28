cmake_minimum_required(VERSION 3.11)
project(nuklear_console_demo_pntr
    DESCRIPTION "nuklear_console_demo_pntr"
    HOMEPAGE_URL "https://github.com/robloach/nuklear_console"
    VERSION 0.0.1
    LANGUAGES C
)

# CMAKE Modules
set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/.cmake")

# Targets
option(RAYLIB "Build raylib" TRUE)
option(TCL "Build the TCL version, which the tests run without a window" FALSE)

# Sources
set(SOURCES
    main.c
)

# Libraries
find_package(pntr_nuklear REQUIRED)
list(APPEND LIBRARIES pntr_nuklear)

find_package(nuklear_gamepad REQUIRED)
list(APPEND LIBRARIES nuklear_gamepad)

# Have pntr_app_starter build the project
list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/.cmake")
find_package(pntr_app_starter)

# Tests: each script in test/ drives the demo and compares it with the images in test/expected,
# saving what's different to test/diff. They run from this directory, where the demo's
# resources are. Build with -DTCL=ON, then run ctest. To update the images after a change on
# purpose, run a script with --update, like:
#     ./build/nuklear_console_demo_pntr_tcl --update --script=test/main_menu.tcl
if (TCL AND NOT EMSCRIPTEN)
    # The images include the Theme option, which needs nuklear_tinted's own submodule.
    if (NOT EXISTS ${PROJECT_SOURCE_DIR}/../../vendor/nuklear_tinted/vendor/tinted-c/include/tinted_types.h)
        message(FATAL_ERROR "The tests need every submodule: git submodule update --init --recursive")
    endif()
    enable_testing()
    file(MAKE_DIRECTORY ${PROJECT_SOURCE_DIR}/test/diff)
    file(GLOB scripts ${PROJECT_SOURCE_DIR}/test/*.tcl)
    foreach(script ${scripts})
        get_filename_component(name ${script} NAME_WE)
        add_test(NAME ${name}
            COMMAND ${PROJECT_NAME}_tcl --script=${script}
            WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
        )
    endforeach()
endif()
