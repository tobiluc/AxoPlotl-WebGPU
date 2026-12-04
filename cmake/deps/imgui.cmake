if (NOT TARGET imgui)
    # https://github.com/ocornut/imgui/archive/refs/tags/v1.89.8.zip

    #set(FETCHCONTENT_UPDATES_DISCONNECTED OFF CACHE BOOL "Force updates" FORCE)
    message(STATUS "Fetching ImGui")
    FetchContent_Declare(imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG docking
        SOURCE_DIR "${AXOPLOTL_EXTERNAL_DIR}/imgui"
    )
    FetchContent_MakeAvailable(imgui)
    #add_definitions(-DIMGUI_IMPL_WEBGPU_BACKEND_DAWN)
    #add_definitions(-DIMGUI_IMPL_WEBGPU_BACKEND_WGPU)
    #add_definitions(-DWGPU_SKIP_PROMOTED_STRUCTS)

    # Replace the fetched backend implementation
    file(COPY "${AXOPLOTL_ROOT_DIR}/replacements/imgui_impl_wgpu.cpp" DESTINATION "${imgui_SOURCE_DIR}/backends")

    set(IMGUI_DIR "${AXOPLOTL_EXTERNAL_DIR}/imgui")
    add_library(imgui STATIC
        ${IMGUI_DIR}/backends/imgui_impl_wgpu.cpp
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/misc/cpp/imgui_stdlib.cpp
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/imgui_demo.cpp
    )
    target_include_directories(imgui PUBLIC
        ${IMGUI_DIR}
        ${IMGUI_DIR}/backends
        # ${WEBGPU_INCLUDE_DIR}
    )
    target_compile_definitions(imgui PUBLIC IMGUI_IMPL_WEBGPU_BACKEND_DAWN)
    #target_compile_definitions(imgui PUBLIC IMGUI_IMPL_WEBGPU_BACKEND_WGPU)
    target_link_libraries(imgui PUBLIC webgpu webgpu_dawn glfw)

    set_source_files_properties(
        "${AXOPLOTL_EXTERNAL_DIR}/imgui/backends/imgui_impl_wgpu.cpp"
        PROPERTIES COMPILE_FLAGS "-x objective-c++"
    ) 

endif()

if (NOT TARGET ImGuiFileDialog)
    message(STATUS "Fetching ImGuiFileDialog")
    FetchContent_Declare(ImGuiFileDialog
        GIT_REPOSITORY https://github.com/aiekick/ImGuiFileDialog.git
        GIT_TAG badc2befb4083cdc3db335d7c9f2408dc25aeb03  # November 2026
        SOURCE_DIR "${AXOPLOTL_EXTERNAL_DIR}/ImGuiFileDialog"
    )
    FetchContent_MakeAvailable(ImGuiFileDialog)
    target_link_libraries(ImGuiFileDialog PUBLIC imgui)
endif()
