#define WEBGPU_CPP_IMPLEMENTATION
#include <AxoPlotl/AxoPlotl.hpp>

int main()
{
    AxoPlotl::Config cfg;
    cfg.inspector_callback = AxoPlotl::gui::default_inspector_callback();
    if (!AxoPlotl::AxoPlotl().init(cfg)) {
      std::cerr << "Failed to initialize AxoPlotl" << std::endl;
      return 1;
    }
    AxoPlotl::AxoPlotl().run();
    AxoPlotl::AxoPlotl().cleanup();
    return 0;
}
