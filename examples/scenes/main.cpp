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

    AxoPlotl::Config cfg{};
    cfg.inspector_callback = AxoPlotl::gui::default_inspector_callback();

    // AxoPlotl needs to be initialized first.
    if (!AxoPlotl::AxoPlotl().init(cfg)) {
        std::cerr << "Failed to initialize AxoPlotl" << std::endl;
        return 1;
    }

    // Let's add the first mesh to the default scene
    AxoPlotl::AxoPlotl().scene().add_mesh(mesh_files[0]);
    AxoPlotl::AxoPlotl().scene().name = "Sphere";

    // Add another scene with the name "Cube" with another mesh
    AxoPlotl::AxoPlotl().add_scene("Cube").add_mesh(mesh_files[1]);

    // And another one with slightly different syntax
    auto& scene = AxoPlotl::AxoPlotl().add_scene("Donut");
    scene.add_mesh(mesh_files[2]);

    // Set the active scene
    AxoPlotl::AxoPlotl().set_scene("Cube");

    // Finally, run the application
    AxoPlotl::AxoPlotl().run();

    AxoPlotl::AxoPlotl().cleanup();

    return 0;
}
