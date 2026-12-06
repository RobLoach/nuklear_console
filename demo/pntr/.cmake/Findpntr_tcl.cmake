# pntr_tcl, for pntr_app's TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG 144d40284d4c3c9ede95e45b18b98803802be93a
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
