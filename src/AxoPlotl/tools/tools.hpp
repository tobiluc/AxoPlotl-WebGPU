#pragma once
#include "ObjectsControlTool.hpp"
#include "PlottingTool.hpp"
#include "DebugTool.hpp"
#include "ScreenshotTool.hpp"
#include "ScenesControlTool.hpp"
#include <string>
#include <functional>

namespace AxoPlotl::gui
{

std::vector<InspectorTool> default_tools();

std::function<void(Application*)> inspector_tools_callback(const std::vector<InspectorTool>& _tools, int _initially_selected = 0);

std::function<void(Application*)> default_inspector_callback();

}