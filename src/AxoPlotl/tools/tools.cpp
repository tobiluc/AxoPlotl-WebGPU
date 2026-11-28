#include "tools.hpp"
#include <imgui.h>
#include <AxoPlotl/gui/fonts.hpp>
#include <AxoPlotl/core/Application.hpp>

namespace AxoPlotl::gui
{

std::vector<InspectorTool> default_tools()
{
    std::vector<InspectorTool> tools;
    tools.reserve(5);

    tools.push_back(InspectorTool{
        .name = "Scenes",
        .icon = ICON_FA_LAYER_GROUP,
        .callback = [](Application* app){AxoPlotl::ScenesControlTool::draw_ui(app);}
    });

    tools.push_back(InspectorTool{
        .name = "Objects",
        .icon = ICON_FA_SLIDERS,
        .callback = [](Application* app){AxoPlotl::ObjectsControlTool::draw_ui(app);}
    });

    tools.push_back(InspectorTool{
        .name = "Plotting",
        .icon = ICON_FA_CHART_LINE,
        .callback = [](Application* app){AxoPlotl::PlottingTool::draw_ui(app);}
    });

    tools.push_back(InspectorTool{
        .name = "Screenshot",
        .icon = ICON_FA_IMAGE,
        .callback = [](Application* app){AxoPlotl::ScreenshotTool::draw_ui(app);}
    });

    tools.push_back(InspectorTool{
        .name = "Debug",
        .icon = ICON_FA_BUG,
        .callback = [](Application* app){AxoPlotl::DebugTool::draw_ui(app);}
    });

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
                    tool.callback(app);
                    ImGui::EndTabItem();
                }
                ImGui::SetItemTooltip("%s", tool.name.c_str());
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

// static bool run_once = false;

// void draw_tools_tab_items_ui(Application* _app)
// {
//     assert(_app->is_initialized());
//     if (!_app) {return;}

//     if (ImGui::BeginTabItem(ICON_FA_LAYER_GROUP)) {
//         AxoPlotl::ScenesControlTool::draw_ui(_app);
//         ImGui::EndTabItem();
//     }
//     ImGui::SetItemTooltip("Scenes");

//     ImGuiTabItemFlags flags = ImGuiTabItemFlags_None;
//     if (!run_once) {
//         flags |= ImGuiTabItemFlags_SetSelected;
//     }
//     if (ImGui::BeginTabItem(ICON_FA_SLIDERS, nullptr, flags)) {
//         AxoPlotl::ObjectsControlTool::draw_ui(_app);
//         ImGui::EndTabItem();
//     }
//     ImGui::SetItemTooltip("Objects");
//     run_once = true;

//     if (ImGui::BeginTabItem(ICON_FA_CHART_LINE)) {
//         AxoPlotl::PlottingTool::draw_ui(_app);
//         ImGui::EndTabItem();
//     }
//     ImGui::SetItemTooltip("Plotting");

//     if (ImGui::BeginTabItem(ICON_FA_IMAGE)) {
//         AxoPlotl::ScreenshotTool::draw_ui(_app);
//         ImGui::EndTabItem();
//     }
//     ImGui::SetItemTooltip("Screenshot");

//     if (ImGui::BeginTabItem(ICON_FA_BUG)) {
//         AxoPlotl::DebugTool::draw_ui(_app);
//         ImGui::EndTabItem();
//     }
//     ImGui::SetItemTooltip("Debugging");
// }

}