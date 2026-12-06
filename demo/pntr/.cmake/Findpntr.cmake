# pntr
include(FetchContent)
FetchContent_Declare(
    pntr
    GIT_REPOSITORY https://github.com/robloach/pntr.git
    # TODO: Use a pntr release with extensions/pntr_tcl.h, once RobLoach/pntr#282 is merged.
    GIT_TAG a1e9744e58ac0cdb7619b6040ad883e89c64ce55
)
FetchContent_MakeAvailable(pntr)
