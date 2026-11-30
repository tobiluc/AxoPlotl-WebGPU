#define WEBGPU_CPP_IMPLEMENTATION
#include <AxoPlotl/AxoPlotl.hpp>
#include <random>

int main()
{
    int num_points = 10000;
    std::shared_ptr<AxoPlotl::OpenVolumeMeshObject> my_mesh_obj;

    // Get the default tools
    auto tools = AxoPlotl::gui::default_tools();

    // Add a custom tool with a name (used as tooltip), icon, and custom callback code.
    tools.push_back(AxoPlotl::gui::InspectorTool{
        .name = "Random Points",
        .icon = ICON_FA_CLOUD,
        .inspector_callback = [&](AxoPlotl::Application* app)
        {
            if (ImGui::Button("Generate Random Points")) {
                if (my_mesh_obj) {my_mesh_obj->deleted() = true;}

                AxoPlotl::VolMesh mesh;
                auto v_prop = mesh.request_vertex_property<int>("Value");
                mesh.set_persistent(v_prop);

                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_real_distribution<double> pos_dist(-250.0, 250.0);
                std::uniform_int_distribution<int> prop_dist(-25, 25);

                for (int i = 0; i < num_points; ++i) {
                     AxoPlotl::OVMVec3 p(
                        pos_dist(gen),
                        pos_dist(gen),
                        pos_dist(gen)
                    );
                    auto vh = mesh.add_vertex(p);
                    v_prop[vh] = prop_dist(gen);
                }

                my_mesh_obj = app->scene().add_mesh(std::move(mesh));
                my_mesh_obj->name() = "My Mesh";
                my_mesh_obj->renderers().vertex_renderer().point_size() = 20.0f;
            }
            ImGui::SameLine();
            if (ImGui::InputInt("NPoints", &num_points)) {
                num_points = std::clamp(num_points, 3, 10000000);
            }

            if (ImGui::Button("Visualize Value Property")) {
                my_mesh_obj->visualize_property("Value");
            } 
        }
    });

    // Set the inspector to a menubar of tools.
    AxoPlotl::Config cfg;
    cfg.inspector_callback = AxoPlotl::gui::inspector_tools_callback(tools);

    // Initialize and run
    if (!AxoPlotl::AxoPlotl().init(cfg)) {
      std::cerr << "Failed to initialize AxoPlotl" << std::endl;
      return 1;
    }
    AxoPlotl::AxoPlotl().run();

    AxoPlotl::AxoPlotl().cleanup();

    return 0;
}
