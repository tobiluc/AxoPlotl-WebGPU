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

    AxoPlotl::Config cfg;
    cfg.inspector_callback = AxoPlotl::gui::default_inspector_callback();

    // AxoPlotl needs to be initialized first.
    if (!AxoPlotl::AxoPlotl().init(cfg)) {
        std::cerr << "Failed to initialize AxoPlotl" << std::endl;
        return 1;
    }

    // Load each mesh
    for (const auto& mesh_file : mesh_files)
    {
        // Don't keep the mesh from the previous iteration
        AxoPlotl::AxoPlotl().scene().delete_objects();

        // Once initialized, we can add stuff to the scene
        auto obj = AxoPlotl::AxoPlotl().scene().add_mesh(mesh_file);
        if (!obj) {
            std::cerr << "Failed to load mesh " << mesh_file << std::endl;
            continue;
        }

        // Run the application. Once you close the window, the code continues
        // with the next mesh
        AxoPlotl::AxoPlotl().run();

        std::cout << "Done with mesh " << mesh_file << std::endl;
    }

    AxoPlotl::AxoPlotl().cleanup();

    return 0;
}
