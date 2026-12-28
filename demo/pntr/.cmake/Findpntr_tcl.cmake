# pntr_tcl, for pntr_app's TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG 9b335cea79273ed2b85a72dc73211d669daea24b
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
