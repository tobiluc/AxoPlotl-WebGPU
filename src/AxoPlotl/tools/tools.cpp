#include "tools.hpp"
#include <imgui.h>
#include <AxoPlotl/gui/fonts.hpp>
#include <AxoPlotl/core/Application.hpp>

namespace AxoPlotl::gui
{

std::vector<InspectorTool> default_tools()
{
    std::vector<InspectorTool> tools = {
        ScenesControlTool(),
        ObjectsControlTool(),
        PlottingTool(),
        ScreenshotTool(),
        DebugTool()
    };
    return tools;
}

static bool run_once = false;

std::function<void(Application*)> inspector_tools_callback(const std::vector<InspectorTool>& _tools, int _initially_selected)
{
    return [_tools, _initially_selected](Application* app) {
        if (ImGui::BeginTabBar("")) {
            for (int i = 0; i < _tools.size(); ++i) {
                const auto& tool = _tools[i];
                ImGui::PushID(&tool);

                ImGuiTabItemFlags flags = ImGuiTabItemFlags_None;
                if (!run_once && i == _initially_selected) {
                    flags |= ImGuiTabItemFlags_SetSelected;
                }

                if (ImGui::BeginTabItem(tool.icon, nullptr, flags)) {
                    tool.inspector_callback(app);
                    ImGui::EndTabItem();
                } else {
                    ImGui::SetItemTooltip("%s", tool.name.c_str());
                }
                ImGui::PopID();
            }
            run_once = true;
            ImGui::EndTabBar();
        }
    };
}

std::function<void(Application*)> default_inspector_callback() {
    return inspector_tools_callback(default_tools(), 1);
}

}