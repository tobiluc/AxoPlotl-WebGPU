include(FetchContent)
set(FETCHCONTENT_UPDATES_DISCONNECTED TRUE)
set(AXOPLOTL_SUBMODULES_DIR "${PROJECT_SOURCE_DIR}/submodules")
set(AXOPLOTL_EXTERNAL_DIR "${PROJECT_SOURCE_DIR}/external")

# Mandatory Dependencies

include("${PROJECT_SOURCE_DIR}/cmake/deps/openvolumemesh.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/deps/glm.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/deps/nlohmann_json.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/deps/webgpu.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/deps/imgui.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/deps/ibex.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/deps/iconfontcppheaders.cmake")
