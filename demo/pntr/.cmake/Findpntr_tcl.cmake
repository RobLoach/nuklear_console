include(FetchContent)

FetchContent_Declare(
    pntr_tcl
    GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
    GIT_TAG v0.2.0
)
FetchContent_MakeAvailable(pntr_tcl)
