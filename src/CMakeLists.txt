
add_library(AxoPlotlCore
    AxoPlotl/geometry/spherical_harmonics.cpp

    AxoPlotl/AxoPlotl.cpp

    AxoPlotl/core/Application.cpp
    AxoPlotl/core/Scene.cpp
    AxoPlotl/core/Viewport.cpp
    AxoPlotl/core/picking.cpp
    AxoPlotl/core/Camera.cpp

    AxoPlotl/core/objects/ObjectBase.cpp
    AxoPlotl/core/objects/OpenVolumeMeshObject.cpp
    AxoPlotl/core/objects/SphericalHarmonicsObject.cpp
    AxoPlotl/core/objects/TetrahedronObject.cpp
    AxoPlotl/core/objects/SegmentObject.cpp

    AxoPlotl/input/Mouse.cpp

    AxoPlotl/core/mesh/VolMeshBuffers.cpp
    AxoPlotl/rendering/redraw.cpp
    AxoPlotl/gui/widgets/draw_histogram.cpp
    AxoPlotl/rendering/ColorMap.cpp
    AxoPlotl/properties/property_calculations.cpp
    AxoPlotl/properties/Histogram.cpp
    AxoPlotl/gui/themes.cpp

    AxoPlotl/rendering/renderers/MeshVertexRenderer.cpp
    AxoPlotl/rendering/renderers/MeshHalfEdgeRenderer.cpp
    AxoPlotl/rendering/renderers/MeshHalfFaceRenderer.cpp
    AxoPlotl/rendering/renderers/MeshCellRenderer.cpp
    AxoPlotl/rendering/renderers/Vector3Renderer.cpp
    AxoPlotl/rendering/renderers/Matrix3x3Renderer.cpp
    AxoPlotl/rendering/renderers/SphericalHarmonicsRenderer.cpp

    AxoPlotl/gui/widgets/input_slider.cpp
    AxoPlotl/gui/fonts.cpp

    AxoPlotl/gui/widgets/draw_range_sliders.cpp
    AxoPlotl/gui/widgets/draw_texture.cpp
    AxoPlotl/gui/widgets/draw_basic_renderer_settings.cpp

    AxoPlotl/gui/properties/property_settings.cpp
    AxoPlotl/gui/properties/PropertyRendererSettingsBool.cpp
    AxoPlotl/gui/properties/PropertyRendererSettingsVec3.cpp
    AxoPlotl/gui/properties/PropertyRendererSettingsMat3x3.cpp

    AxoPlotl/tools/PlottingTool.cpp
    AxoPlotl/tools/ObjectsControlTool.cpp
    AxoPlotl/tools/ScreenshotTool.cpp
    AxoPlotl/tools/DebugTool.cpp
    AxoPlotl/tools/ScenesControlTool.cpp
    AxoPlotl/tools/tools.cpp

    AxoPlotl/IO/rapidobj_to_ovm.cpp
    AxoPlotl/IO/happly_to_ovm.cpp
    AxoPlotl/IO/om_to_ovm.cpp
    AxoPlotl/IO/read_shader.cpp
    AxoPlotl/IO/file_access.cpp
    AxoPlotl/IO/texture_io.cpp

    AxoPlotl/rendering/MyGpuContext.cpp
    AxoPlotl/rendering/PickingTextureVis.cpp
    AxoPlotl/core/mesh/VolMeshBits.cpp
    AxoPlotl/gui/cursors.cpp
)

#============================
# Link mandatory dependencies
#============================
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

#============================
# Optional Dependencies
#============================
option(AXOPLOTL_WITH_OPENMESH "OpenMesh Support for AxoPlotl" ON)
if (AXOPLOTL_WITH_OPENMESH)
    include("${PROJECT_SOURCE_DIR}/cmake/deps/openmesh.cmake")
    if (TARGET OpenMeshCore) 
        target_link_libraries(AxoPlotlCore PUBLIC OpenMeshCore)
        target_compile_definitions(AxoPlotlCore PUBLIC AXOPLOTL_WITH_OPENMESH)
    else()
        message(WARNING "OpenMesh requested but target OpenMeshCore was not found.")
    endif()
endif()
option(AXOPLOTL_WITH_RAPIDOBJ "RapidOBJ Support for AxoPlotl" ON)
if (AXOPLOTL_WITH_RAPIDOBJ)
    include("${PROJECT_SOURCE_DIR}/cmake/deps/rapidobj.cmake")
    if (TARGET rapidobj::rapidobj) 
        target_link_libraries(AxoPlotlCore PUBLIC rapidobj::rapidobj)
        target_compile_definitions(AxoPlotlCore PUBLIC AXOPLOTL_WITH_RAPIDOBJ)
    else()
        message(WARNING "RapidOBJ requested but target rapidobj::rapidobj was not found.")
    endif()
endif()

#======================================================
# Main Executable if you're using AxoPlotl standalone
#======================================================
add_executable(AxoPlotlApp
    main.cpp
)

#========================
# For the AxoLogo :D
#========================
if(APPLE)
    set_target_properties(AxoPlotlApp PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "AxoPlotl"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.tobiluc.axoplotl"
        MACOSX_BUNDLE_ICON_FILE "AppIcon.icns"
    )
    set_source_files_properties(
        "${CMAKE_CURRENT_SOURCE_DIR}/../assets/MacOS/AppIcon.icns"
        PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources"
    )
    target_sources(AxoPlotlApp PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../assets/MacOS/AppIcon.icns"
    )
endif()


target_link_libraries(AxoPlotlApp PUBLIC
    AxoPlotlCore   
)

target_include_directories(AxoPlotlCore PUBLIC
    ${iconfontcppheaders_SOURCE_DIR}
    # "${AXOPLOTL_EXTERNAL_DIR}/webgpu-dawn/include"
)

#==================================================
# For convenience some folders are predefined s.t.
# we don't have to specify the full path when
# loading certain assets.
#==================================================
target_compile_definitions(AxoPlotlCore PUBLIC
AXOPLOTL_FONTS_DIR="${CMAKE_SOURCE_DIR}/assets/fonts/"
AXOPLOTL_SHADERS_DIR="${CMAKE_SOURCE_DIR}/assets/shaders/"
AXOPLOTL_IMAGES_DIR="${CMAKE_SOURCE_DIR}/assets/images/"
)

if (XCODE)
    set_target_properties("${PROJECT_NAME}" PROPERTIES
        XCODE_GENERATE_SCHEME ON
        XCODE_SCHEME_ENABLE_GPU_FRAME_CAPTURE_MODE "Metal"
    )
endif()

include(GNUInstallDirs)
install(TARGETS AxoPlotlCore
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# target_include_directories(glfw3webgpu PUBLIC
#     ${WEBGPU_INCLUDE_DIR}
# )
