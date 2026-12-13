# pntr_app
include(FetchContent)
FetchContent_Declare(
    pntr_app
    GIT_REPOSITORY https://github.com/robloach/pntr_app.git
    # TODO: Use a pntr_app release with the TCL platform, once RobLoach/pntr_app#178 is merged.
    GIT_TAG 30f48206f0e8bc4e2066bb172793fb32c7f0ffce
)
FetchContent_MakeAvailable(pntr_app)
