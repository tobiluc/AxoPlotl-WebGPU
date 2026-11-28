#define WEBGPU_CPP_IMPLEMENTATION
#include <AxoPlotl/AxoPlotl.hpp>

int main()
{
    AxoPlotl::Application axoplotl;

    AxoPlotl::Config cfg{};
    cfg.inspector_callback = {[&]() {
        if (ImGui::BeginTabBar("")) {
            AxoPlotl::gui::draw_tools_tab_items_ui(&axoplotl);
            ImGui::EndTabBar();
        }
    }};
    if (!axoplotl.init(cfg)) {
      std::cerr << "Failed to initialize AxoPlotl" << std::endl;
      return 1;
    }
    axoplotl.run();

    return 0;
}
