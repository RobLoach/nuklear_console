# pntr_app
include(FetchContent)
FetchContent_Declare(
    pntr_app
    GIT_REPOSITORY https://github.com/robloach/pntr_app.git
    # TODO: Use a pntr_app release with the TCL platform, once RobLoach/pntr_app#178 is merged.
    GIT_TAG 67580c08958770464f0af9fcb0d1bf7120ef2eb9
)
FetchContent_MakeAvailable(pntr_app)
