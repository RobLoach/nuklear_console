# pntr_app
include(FetchContent)
FetchContent_Declare(
    pntr_app
    GIT_REPOSITORY https://github.com/robloach/pntr_app.git
    # TODO: Use a pntr_app release with the TCL platform, once RobLoach/pntr_app#178 is merged.
    GIT_TAG 936cc9856a0c71904f1b7d54f47fc5aea46c8b52
)
FetchContent_MakeAvailable(pntr_app)
