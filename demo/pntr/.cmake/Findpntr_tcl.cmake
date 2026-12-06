# pntr_tcl, for pntr_app's TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG 53e27832dfcad3ee3d99bf7acfa65ac44c7e53a8
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
