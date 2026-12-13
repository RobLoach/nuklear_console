# pntr_tcl, for pntr_app's TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG c0d8c2b6fafa9578e8dab122a55103c734242995
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
