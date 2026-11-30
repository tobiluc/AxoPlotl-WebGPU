if (NOT TARGET glm)
    message(STATUS "Fetching glm")
    FetchContent_Declare(glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG 6f14f4792a0cde5d0cf2c910506724d61cb95834 # April 2026
        SOURCE_DIR "${AXOPLOTL_EXTERNAL_DIR}/glm"
    )
    FetchContent_MakeAvailable(glm)
endif()
