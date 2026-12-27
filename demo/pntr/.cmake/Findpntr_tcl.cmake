# pntr_tcl, for pntr_app's TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG 123e5321f9a9c2584d2cee6e1e52b5a2770c01db
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
