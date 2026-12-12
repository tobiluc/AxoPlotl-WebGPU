#include "DebugTool.hpp"
#include "AxoPlotl/AxoPlotl.hpp"
#include "AxoPlotl/debug/meshes.hpp"
#include <AxoPlotl/core/Scene.hpp>
#include <mach/task_info.h>
#include <mach/mach.h>
#include <AxoPlotl/rendering/PickingTextureVis.hpp>
#include <AxoPlotl/core/Application.hpp>
#include <AxoPlotl/gui/fonts.hpp>
#include <AxoPlotl/input/Mouse.hpp>
#include <sstream>
#include <AxoPlotl/input/Gamepad.hpp>

namespace AxoPlotl::gui
{

InspectorTool DebugTool()
{
    static InspectorTool tool;
    tool.name = "Debug";
    tool.icon = ICON_FA_BUG;
    tool.inspector_callback = [](Application* _app)
    {
    if (ImGui::CollapsingHeader("Application"))
    {
        ImGui::Text("State: %d", _app->state());
        ImGui::Text("%f MB", AxoPlotl::memory_usage_mb());
        ImGui::Text("%f/%f FPS", _app->ticks_per_second(), _app->fixed_ticks_per_second());
        ImGui::Text("Draw Frames: %d", internal::num_scene_redraw_frames());
        ImGui::Text("Redraw Scene: %i", internal::should_redraw_scene());
    }

    if (ImGui::CollapsingHeader("Scene"))
    {
        if (ImGui::BeginMenu("Add")) {
            if (ImGui::MenuItem("Add Mesh with Inf and NaN Properties")) {
                _app->scene().add_object<OpenVolumeMeshObject>(mesh_with_nan_and_inf_props());
            }
            if (ImGui::MenuItem("Add empty Mesh")) {
                _app->scene().add_object<OpenVolumeMeshObject>(VolMesh());
            }
            ImGui::EndMenu();
        }
    }

    if (ImGui::CollapsingHeader("Input"))
    {
        ImGui::SeparatorText("Mouse");
        ImGui::Text("Pos: %f, %f", Mouse::position()[0], Mouse::position()[1]);
        ImGui::Text("dPos: %f, %f", Mouse::position_delta()[0], Mouse::position_delta()[1]);
        ImGui::Text("dScroll: %f, %f", Mouse::scroll()[0], Mouse::scroll()[1]);
        ImGui::SeparatorText("Gamepad");
        std::stringstream s;
        GameController::print_info(s);
        ImGui::TextWrapped("%s", s.str().c_str());
    }

    if (ImGui::CollapsingHeader("Picking Texture"))
    {
        _app->render_picking_texture_ui();
        const auto& p = _app->picked_pixel();
        ImGui::Text("Entity: (%u, %u, %u)", p.entity.object_id, p.entity.entity_type, p.entity.entity_index);
        ImGui::Text("Pos: (%f, %f, %f)", p.position.x, p.position.y, p.position.z);
        ImGui::Text("NDC: (%f, %f, %f)", p.ndc.x, p.ndc.y, p.ndc.z);
        ImGui::Text("f: %f", p.function_value);
    }
    };
    return tool;
}

}
