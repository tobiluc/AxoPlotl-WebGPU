#pragma once
#include <string>
#include <functional>
#include <AxoPlotl/core/AxoPlotl_fwd.hpp>

namespace AxoPlotl::gui
{

struct InspectorTool {
    std::string name;
    const char* icon;
    std::function<void(Application*)> inspector_callback;
};

}