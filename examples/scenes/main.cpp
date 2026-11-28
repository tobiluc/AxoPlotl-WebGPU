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

    AxoPlotl::Config cfg{};
    cfg.inspector_callback = {[&]()
    {
        if (ImGui::BeginTabBar("")) {
            AxoPlotl::gui::draw_tools_tab_items_ui(&axoplotl);
            ImGui::EndTabBar();
        }
    }};

    // AxoPlotl needs to be initialized first.
    if (!axoplotl.init(cfg)) {
        std::cerr << "Failed to initialize AxoPlotl" << std::endl;
        return 1;
    }

    // Let's add the first mesh to the default scene
    axoplotl.scene().add_mesh(mesh_files[0]);
    axoplotl.scene().name = "Sphere";

    // Add another scene with the name "Cube" with another mesh
    axoplotl.add_scene("Cube").add_mesh(mesh_files[1]);

    // And another one with slightly different syntax
    auto& scene = axoplotl.add_scene("Donut");
    scene.add_mesh(mesh_files[2]);

    // Set the active scene
    axoplotl.set_scene("Cube");

    // Finally, run the application
    axoplotl.run();

    return 0;
}
