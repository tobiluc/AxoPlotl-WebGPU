if (NOT TARGET ibex)
    message(STATUS "Fetching ibex")
    FetchContent_Declare(ibex
        GIT_REPOSITORY https://github.com/tobiluc/ibex.git
        GIT_TAG main
        SOURCE_DIR "${AXOPLOTL_EXTERNAL_DIR}/ibex"
    )
    FetchContent_MakeAvailable(ibex)
endif()
