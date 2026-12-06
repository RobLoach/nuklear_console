# pntr_app
include(FetchContent)
FetchContent_Declare(
    pntr_app
    GIT_REPOSITORY https://github.com/robloach/pntr_app.git
    # TODO: Use a pntr_app release with the script platform, once RobLoach/pntr_app#178 is merged.
    GIT_TAG 047e2b165ec12ccae5deea4f1a6294bd8a70e899
)
FetchContent_MakeAvailable(pntr_app)
