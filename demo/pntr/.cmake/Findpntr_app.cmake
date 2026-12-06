# pntr_app
include(FetchContent)
FetchContent_Declare(
    pntr_app
    GIT_REPOSITORY https://github.com/robloach/pntr_app.git
    # TODO: Use a pntr_app release with the script platform, once RobLoach/pntr_app#178 is merged.
    GIT_TAG 9659e4514c227361651dbda5135adde48426249a
)
FetchContent_MakeAvailable(pntr_app)
