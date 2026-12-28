include(FetchContent)

FetchContent_Declare(
    pntr_tcl
    GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
    GIT_TAG 023e15421423e6629a5746c72a18b15460d80774
)
FetchContent_MakeAvailable(pntr_tcl)
