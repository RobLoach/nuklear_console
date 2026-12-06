# pntr_app
include(FetchContent)
FetchContent_Declare(
    pntr_app
    GIT_REPOSITORY https://github.com/robloach/pntr_app.git
    # TODO: Use a pntr_app release with the TCL platform, once RobLoach/pntr_app#178 is merged.
    GIT_TAG f6bcb5e420e67a8ace0d77c916389b2f6bd24a70
)
FetchContent_MakeAvailable(pntr_app)
