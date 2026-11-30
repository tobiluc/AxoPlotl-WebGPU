# Mandatory Dependencies

include("${AXOPLOTL_ROOT_DIR}/cmake/deps/openvolumemesh.cmake")
include("${AXOPLOTL_ROOT_DIR}/cmake/deps/glm.cmake")
include("${AXOPLOTL_ROOT_DIR}/cmake/deps/nlohmann_json.cmake")
include("${AXOPLOTL_ROOT_DIR}/cmake/deps/webgpu.cmake")
include("${AXOPLOTL_ROOT_DIR}/cmake/deps/imgui.cmake")
include("${AXOPLOTL_ROOT_DIR}/cmake/deps/ibex.cmake")
include("${AXOPLOTL_ROOT_DIR}/cmake/deps/iconfontcppheaders.cmake")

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
