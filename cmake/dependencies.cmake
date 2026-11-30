# Mandatory Dependencies

include("${PROJECT_SOURCE_DIR}/cmake/deps/openvolumemesh.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/deps/glm.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/deps/nlohmann_json.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/deps/webgpu.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/deps/imgui.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/deps/ibex.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/deps/iconfontcppheaders.cmake")

target_link_libraries(AxoPlotlCore PUBLIC
    webgpu
    glfw
    glfw3webgpu
    glm
    imgui
    ImGuiFileDialog
    nlohmann_json::nlohmann_json
    OpenVolumeMesh::OpenVolumeMesh
    ibex
)
