# pntr_tcl, for pntr_app's TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG 4f3ffd4633f94cdf9eac5760200559c43c513d0f
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
