#include "HexahedronObject.hpp"
#include "AxoPlotl/core/Application.hpp"
#include <AxoPlotl/core/Scene.hpp>
#include <AxoPlotl/core/mesh/VolMeshBuffers.hpp>
#include <AxoPlotl/gui/widgets/input_matrix.hpp>

namespace AxoPlotl
{

void HexObject::render(
    wgpu::RenderPassEncoder _render_pass,
    const ViewSize& _view_size,
    const Mat4x4& _view,
    const Mat4x4& _proj)

{
    if (deleted() || !visible()) {return;}
    renderers_.set_directional_light(scene()->directional_light);
    const MVP mvp{
        .model = transform_,
        .view = _view,
        .proj = _proj
    };
    renderers_.render(_render_pass, mvp, _view_size, scene()->app()->picked_pixel().entity);
}

bool HexObject::on_mouse_just_pressed(const Picker::Pixel& _p, const Mouse::Button _button)
{
    if (_button == Mouse::Button::RIGHT) {
        request_pick_popup_ = true;
        return true;
    }
    return false;
}

void HexObject::draw_viewport_ui()
{
    if (request_pick_popup_) {
        ImGui::OpenPopup("PickObjectPopup");
        request_pick_popup_ = false;
    }
    const auto& picked_pixel = scene()->app()->picked_pixel();
    if (picked_pixel.entity.object_id == id()
        && picked_pixel.entity.entity_type == Picker::EntityType::HALFFACE
        && ImGui::BeginPopup("PickObjectPopup")) {
        const auto& device = scene()->app()->render_context().device;

        OVM::FH fh = OVM::HFH(picked_pixel.entity.entity_index).face_handle();
        ImGui::Text("%d: %s", fh.idx(), mesh_.request_face_property<std::string>("f_side")[fh].c_str());
        ImGui::EndPopup();
    }
}

void HexObject::draw_info_ui()
{
    ImGui::Text("I am a Hex, helloooo :)");
}

void HexObject::draw_settings_ui()
{
    draw_name_input_ui();

    if (gui::Matrix("Transform", 4, 4, &transform_[0][0])) {
        recompute_bounding_box();
    }
}

void HexObject::draw_selected_ui()
{
}

void HexObject::init()
{
    const wgpu::Device& device = scene()->app()->render_context().device;

    mesh_data_.create_buffers(device);

    renderers_.init(id(), mesh_data_, scene()->app()->render_context());
    renderers_.cell_renderer().cell_scale() = 1;
}

void HexObject::cleanup()
{
    renderers_.cleanup();
}

void HexObject::recompute_bounding_box()
{
    bbox_ = BoundingBox();
    for (const auto& p : mesh_.vertex_positions()) {
        bbox_.expand_with_point(transform_ * Vec4(p[0],p[1],p[2],1));
    }
}

}
