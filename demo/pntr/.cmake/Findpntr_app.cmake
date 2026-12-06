# pntr_app
include(FetchContent)
FetchContent_Declare(
    pntr_app
    GIT_REPOSITORY https://github.com/robloach/pntr_app.git
    # TODO: Use a pntr_app release with the TCL platform, once RobLoach/pntr_app#178 is merged.
    GIT_TAG 4565e3bf209a7703d9e1f332d2cf1e68b0bc39e8
)
FetchContent_MakeAvailable(pntr_app)
