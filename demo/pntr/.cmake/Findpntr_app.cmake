# pntr_app
include(FetchContent)
FetchContent_Declare(
    pntr_app
    GIT_REPOSITORY https://github.com/robloach/pntr_app.git
    # TODO: Use a pntr_app release with the TCL platform, once RobLoach/pntr_app#178 is merged.
    GIT_TAG 9212614e80b17e6148971ce3f82c2a1a7e057cd9
)
FetchContent_MakeAvailable(pntr_app)
