# pntr_tcl, for pntr_app's TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG 728b06971e5fbb936edfefeda73df5eba9844de7
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
