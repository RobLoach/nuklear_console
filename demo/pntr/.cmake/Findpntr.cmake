# pntr
include(FetchContent)
FetchContent_Declare(
    pntr
    GIT_REPOSITORY https://github.com/robloach/pntr.git
    # TODO: Use a pntr release with extensions/pntr_tcl.h, once RobLoach/pntr#282 is merged.
    GIT_TAG 14b7454b8cdef4f6571c682322473f47af15ff09
)
FetchContent_MakeAvailable(pntr)
