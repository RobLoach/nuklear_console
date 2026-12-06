# pntr_app
include(FetchContent)
FetchContent_Declare(
    pntr_app
    GIT_REPOSITORY https://github.com/robloach/pntr_app.git
    # TODO: Use a pntr_app release with the TCL platform, once RobLoach/pntr_app#178 is merged.
    GIT_TAG 474bf703061f4bcb0d62f769844cd62adfcadeae
)
FetchContent_MakeAvailable(pntr_app)
