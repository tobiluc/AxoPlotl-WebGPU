#include <AxoPlotl/AxoPlotl.hpp>

int main()
{
    AxoPlotl::Config cfg;
    cfg.inspector_callback = AxoPlotl::gui::default_inspector_callback();
    assert(AxoPlotl::AxoPlotl().state() == AxoPlotl::Application::State::UNINITIALIZED);
    if (!AxoPlotl::AxoPlotl().init(cfg)) {
      std::cerr << "Failed to initialize AxoPlotl" << std::endl;
      return 1;
    }
    assert(AxoPlotl::AxoPlotl().state() == AxoPlotl::Application::State::INITIALIZED);
    AxoPlotl::AxoPlotl().run();
    assert(AxoPlotl::AxoPlotl().state() == AxoPlotl::Application::State::FINISHED_RUN_OK);
    AxoPlotl::AxoPlotl().cleanup();
    assert(AxoPlotl::AxoPlotl().state() == AxoPlotl::Application::State::CLEARED);
    return 0;
}
