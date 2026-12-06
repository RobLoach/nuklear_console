# pntr
include(FetchContent)
FetchContent_Declare(
    pntr
    GIT_REPOSITORY https://github.com/robloach/pntr.git
    # TODO: Use a pntr release with pntr_script.h, once RobLoach/pntr#282 is merged.
    GIT_TAG 603c09d5a18073e10af3450023d5696fa511d253
)
FetchContent_MakeAvailable(pntr)
