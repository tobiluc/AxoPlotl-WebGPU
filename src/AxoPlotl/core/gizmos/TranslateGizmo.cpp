#include "TranslateGizmo.hpp"
#include "AxoPlotl/io/file_access.hpp"
#include <AxoPlotl/AxoPlotl.hpp>
#include <imgui.h>

namespace AxoPlotl
{

void TranslateGizmo::init()
{
    mesh_.clear();
    line_mesh_.clear();

    f_axis_prop_ = mesh_.request_face_property<int>("AxoPlotl::Axis");

    VolMesh temp;
    auto rr = io::read_mesh(std::filesystem::path(AXOPLOTL_MODELS_DIR)/"arrow.obj", temp);
    if (rr.status == io::ReadMeshStatus::OK) {
        // Triple the arrow mesh
        for (OVM::VH vh : temp.vertices()) {
            const auto& p = -temp.point(vh);
            mesh_.add_vertex({p[2],p[1],p[0]});
            mesh_.add_vertex({p[0],p[2],p[1]});
            mesh_.add_vertex(p);
        }
        for (OVM::FH fh : temp.faces()) {
            for (int i = 0; i < 3; ++i) {
                std::vector<OVM::VH> vhs;
                for (OVM::VH vh : temp.face_vertices(fh)) {
                    vhs.push_back(OVM::VH(3*vh.idx()+i));
                }
                f_axis_prop_[mesh_.add_face(vhs)] = i;
            }
        }
    }

    f_buffers_.create_buffers(mesh_, scene().app().render_context().device,
        VolMeshBuffers::INIT_FACE_BUFFERS);
    assert(f_buffers_.halffaces_normals.data.size() == mesh_.n_faces());

    // Init Face Renderer
    f_renderer_.init(
        id(),
        scene().app().render_context(),
        f_buffers_.vertices_positions,
        f_buffers_.halffaces_indices,
        f_buffers_.halffaces_normals);

    const auto& data = get_buffer_property_data<int,OVM::Entity::Face>(mesh_, f_axis_prop_);
    f_renderer_.update_property_data(data);
    f_renderer_.color_map().set_redgreenblue();
    f_renderer_.property_filter_options().value_mode = PropValueMode::SCALAR;
    f_renderer_.property_filter_options().scalar_range = {0,2};

    // Init Line Renderer
    temp.clear();
    temp.add_edge(temp.add_vertex({-5,0,0}), temp.add_vertex({5,0,0}));
    temp.add_edge(temp.add_vertex({0,-5,0}), temp.add_vertex({0,5,0}));
    temp.add_edge(temp.add_vertex({0,0,-5}), temp.add_vertex({0,0,5}));
    l_buffers_.create_buffers(temp, scene().app().render_context().device,
        VolMeshBuffers::INIT_EDGE_BUFFERS);
    l_renderer_.init(id(), scene().app().render_context(),l_buffers_.vertices_positions, l_buffers_.halfedges_instances);
    l_renderer_.update_property_data({0,1,2});
    l_renderer_.color_map().set_redgreenblue();
    l_renderer_.property_filter_options().value_mode = PropValueMode::SCALAR;
    l_renderer_.property_filter_options().scalar_range = {0,2};
}

void TranslateGizmo::cleanup()
{
    f_renderer_.cleanup();
    l_renderer_.cleanup();
}

void TranslateGizmo::update(float _dt)
{
    if (Mouse::is_button_just_released(Mouse::Button::LEFT)) {
        dragged_axis_ = std::nullopt;
    }
    if (dragged_axis_.has_value()) {
        
    }
}

void TranslateGizmo::fixed_update(float _dt)
{
    
}
 
bool TranslateGizmo::on_mouse_just_released(const Picker::Pixel& _p, const Mouse::Button _button)
{
    dragged_axis_ = std::nullopt;
    drag_ = {0,0,0};
    return true;
}

bool TranslateGizmo::on_mouse_just_pressed(const Picker::Pixel& _p, const Mouse::Button _button)
{
    if (_button != Mouse::Button::LEFT ||
        _p.entity.object_id != id() ||
        _p.entity.entity_type != Picker::EntityType::HALFFACE) {return false;}

    const OVM::FH fh(_p.entity.entity_index);
    dragged_axis_ = f_axis_prop_[fh];
    drag_ = {0,0,0};
    prev_mouse_ = _p.position;
    curr_mouse_ = _p.position;
    return true;
}

bool TranslateGizmo::on_mouse_down(const Picker::Pixel& _p, const Mouse::Button _button)
{
    if (_button != Mouse::Button::LEFT || !dragged_axis_.has_value()) {return false;}

    // scene_->camera().lock();

    curr_mouse_ = _p.position;

    // snap to axis
    drag_ = {0,0,0};
    drag_[dragged_axis_.value()] = 1;
    if (glm::dot(curr_mouse_ - prev_mouse_, drag_) < 0) {drag_ = -drag_;}
    drag_ *= glm::length(curr_mouse_ - prev_mouse_);
    transform_ = glm::translate(transform_, drag_);
    
    prev_mouse_ = curr_mouse_;

    return true;
}

void TranslateGizmo::render(
    wgpu::RenderPassEncoder _render_pass,
    const ViewSize& _view_size,
    const Mat4x4& _view,
    const Mat4x4& _proj)
{
    if (deleted() || !visible()) {return;}

    const auto& modelview = _view * transform_;
    const auto& mvp = MVP{
        .model = transform_,
        .view = _view,
        .proj = _proj
    };
    const auto& mvp_mat = _proj * modelview;

    f_renderer_.directional_light() = scene().directional_light;
    f_renderer_.render(_view_size, _render_pass, mvp_mat, scene().app().picked_pixel().entity);

    l_renderer_.enabled() = false;
    l_renderer_.directional_light() = scene().directional_light;
    l_renderer_.render(_view_size, _render_pass, mvp, scene().app().picked_pixel().entity);
}

void TranslateGizmo::draw_info_ui()
{
}

void TranslateGizmo::recompute_bounding_box()
{
    bbox_.reset();
    bbox_.expand_with_point(Vec3(-1,-1,-1));
    bbox_.expand_with_point(Vec3(1,1,1));
}

}
