#define WEBGPU_CPP_IMPLEMENTATION
#include <AxoPlotl/AxoPlotl.hpp>
#include <AxoPlotl/tools/tools.hpp>

int main()
{
    const std::vector<std::filesystem::path> mesh_files = {
        "../../../../assets/meshes/sphere.obj",
        "../../../../assets/meshes/cube.obj",
        "../../../../assets/meshes/torus.obj"
    };

    AxoPlotl::Application axoplotl;

    AxoPlotl::Config cfg;
    cfg.inspector_callback = {[&]()
    {
        if (ImGui::BeginTabBar("")) {
            AxoPlotl::gui::draw_tools_tab_items_ui(&axoplotl);
            ImGui::EndTabBar();
        }
    }};

    // We want the manual cleanup at the end, not automatically after each run
    cfg.manual_cleanup = true;

    // AxoPlotl needs to be initialized first.
    if (!axoplotl.init(cfg)) {
        std::cerr << "Failed to initialize AxoPlotl" << std::endl;
        return 1;
    }

    // Load each mesh
    for (const auto& mesh_file : mesh_files)
    {
        // Don't keep the mesh from the previous iteration
        axoplotl.scene().delete_objects();

        // Once initialized, we can add stuff to the scene
        auto obj = axoplotl.scene().add_mesh(mesh_file);
        if (!obj) {
            std::cerr << "Failed to load mesh " << mesh_file << std::endl;
            continue;
        }

        // Run the application. Once you close the window, the code continues
        // with the next mesh
        axoplotl.run();

        std::cout << "Done with mesh " << mesh_file << std::endl;
    }

    axoplotl.cleanup();

    return 0;
}
