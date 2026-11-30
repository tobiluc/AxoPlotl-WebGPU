if (NOT EMSCRIPTEN)
    set(GLFW_BUILD_SHARED_LIBS ON)
    add_subdirectory(
        "${AXOPLOTL_EXTERNAL_DIR}/glfw"
        "${AXOPLOTL_EXTERNAL_BUILD_DIR}/glfw"
    )
else()
    add_library(glfw INTERFACE)
    target_link_options(glfw INTERFACE -sUSE_GLFW=3)
endif()

FetchContent_Declare(webgpu-dawn
    GIT_REPOSITORY https://github.com/eliemichel/WebGPU-distribution.git
    GIT_TAG dawn-7069
    SOURCE_DIR "${AXOPLOTL_EXTERNAL_DIR}/webgpu-dawn"
)
FetchContent_MakeAvailable(webgpu-dawn)

# Create a "dummy" alias to satisfy hardcoded dependencies
if(TARGET webgpu AND NOT TARGET webgpu_dawn)
    add_library(webgpu_dawn INTERFACE)
    target_link_libraries(webgpu_dawn INTERFACE webgpu)
endif()

add_subdirectory(
    "${AXOPLOTL_EXTERNAL_DIR}/glfw3webgpu"
    "${AXOPLOTL_EXTERNAL_BUILD_DIR}/glfw3webgpu"
)
