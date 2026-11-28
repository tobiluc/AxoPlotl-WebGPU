#define WEBGPU_CPP_IMPLEMENTATION
#include <AxoPlotl/AxoPlotl.hpp>

int main()
{
    AxoPlotl::Application axoplotl;
    AxoPlotl::Config cfg;
    cfg.inspector_callback = AxoPlotl::gui::default_inspector_callback();
    if (!axoplotl.init(cfg)) {
      std::cerr << "Failed to initialize AxoPlotl" << std::endl;
      return 1;
    }
    axoplotl.run();
    return 0;
}
