#include "Scene.hpp"
#include "AxoPlotl/core/gizmos/TranslateGizmo.hpp"
#include "AxoPlotl/io/file_access.hpp"
#include <AxoPlotl/core/Application.hpp>
#include <fstream>

namespace AxoPlotl::internal
{

void Scene::init()
{
    // Coordinate Axes Cross

    origin_position_buffer_ = create_and_write_bufferT<Vec4>(
        app_->render_context().device, {Vec4(0,0,0,1)});

    unit_frame_renderer_.init(UINT32_MAX,
                        app_->render_context(),
                        origin_position_buffer_);
    glm::mat3x4 m;
    m[0] = {1,0,0,1};
    m[1] = {0,1,0,1};
    m[2] = {0,0,1,1};
    unit_frame_renderer_.update_matrix_data({m});

    auto tg = this->add_object<TranslateGizmo>();
    tg->visible() = false;

    VolMesh temp;
    temp.add_vertex({0,0,0});
    // mouse_obj_ = this->add_mesh(temp).get();
}

void Scene::delete_objects()
{
    for (auto& obj : objects_) {obj->deleted() = true;}
}

std::shared_ptr<OpenVolumeMeshObject> Scene::add_mesh(const std::filesystem::path& _path)
{
    VolMesh mesh;
    auto rr = io::read_mesh(_path, mesh);
    if (rr.status != io::ReadMeshStatus::OK) {
        if (rr.error_msg.has_value()) {
            std::cerr << *(rr.error_msg) << std::endl;
        }
        return nullptr;
    }
    return add_object<OpenVolumeMeshObject>(std::move(mesh), _path);
}

void Scene::update(float _dt)
{
    if (app_->viewport().hovered()) {
        camera_.process_input(_dt);
    }

    // mouse_obj_->transform() = glm::translate(Mat4x4(1), app().mouse_world_position());

    // Update Scene Objects
    for (const auto& obj : objects_) {
        if (!obj->deleted()) {
            obj->update(_dt);
        }
    }
}

void Scene::fixed_update(float _dt)
{
    // The light can point in the camera forward direction
    if (settings.light_from_camera) {
        directional_light.direction = camera_.orientation() * Camera::FORWARD;
    }

    camera_.fixed_update(_dt);

    // Update Scene Objects
    for (const auto& obj : objects_) {
        if (!obj->deleted()) {
            obj->fixed_update(_dt);
        }
    }

    // Remove deleted objects
    // This is deferred to avoid buffers being destroyed
    // before the command buffer is submitted
    app().call_deferred([this]() {
        objects_.erase(
            std::remove_if(objects_.begin(), objects_.end(), [&](const std::shared_ptr<ObjectBase>& _obj) {
                return _obj->deleted();
            }), objects_.end());
    });
}

void Scene::render(wgpu::RenderPassEncoder _render_pass, const ViewSize _view_size, bool _allow_input)
{
    // Get View and Projection Matrix
    const auto& view = camera_.get_view_matrix();
    const auto& proj = camera_.get_projection_matrix(_view_size);
    const auto view_proj = proj * view;

    // Render Coordinate Axis Cross at Origin
    unit_frame_renderer_.draw_symmetric() = false;
    unit_frame_renderer_.enabled() = settings.show_axis_cross;
    unit_frame_renderer_.vector_scale() = 1.0f;
    unit_frame_renderer_.axis_colors() = {{{1,0,0,1},{0,1,0,1},{0,0,1,1}}};
    unit_frame_renderer_.render(_view_size,
        _render_pass,
        view_proj);

    // Render Camera Target at Orbit Target
    unit_frame_renderer_.enabled() = settings.show_orbit_target_cross;
    unit_frame_renderer_.draw_symmetric() = true;
    unit_frame_renderer_.vector_scale() = 0.0002f;
    unit_frame_renderer_.axis_colors() = {{{0,0,0,1},{0,0,0,1},{0,0,0,1}}};
    unit_frame_renderer_.render(_view_size,
        _render_pass, proj
         * glm::translate(glm::mat4(1),
            Camera::FORWARD*camera().near_plane()));

    // Render Scene Objects
    for (const auto& obj : objects_) {
        if (!obj->deleted()) {
            obj->render(_render_pass, _view_size, view, proj);
        }
    }
}

void Scene::draw_viewport_ui()
{
    for (const auto& obj : objects_) {
        if (!obj->deleted()) {
            obj->draw_viewport_ui();
        }
    }
}

bool Scene::save_to_file(const std::filesystem::path& _path) const
{
    std::ofstream file(_path);
    if (!file) {return false;}

    try
    {
        nlohmann::json j(*this);

        // std::vector<Objectio> out;
        // out.reserve(num_objects());
        // for (const auto& obj : objects_) {
        //     if (obj->deleted()) {continue;}
        //     Objectio o;
        //     o.path =
        //         std::to_string(obj->id()) +
        //         "_" + obj->name() +
        //         obj->io_traits().file_ext;
        //     o.traits = obj->io_traits();
        //     if (obj->save_to_file(o.path)) {
        //         out.push_back(o);
        //     }
        // }
        // j["objects"] = out;

        file << j.dump(4);
        return true;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error saving Scene: " << e.what() << std::endl;
        return false;
    }
}

bool Scene::load_from_file(const std::filesystem::path& _path)
{
    std::ifstream file(_path);
    if (!file) {return false;}

    try
    {
        // nlohmann::json j;
        // file >> j;
        // auto scene = j.get<Scene>(app_);
        // this->camera_ = scene.camera();
        // this->settings = scene.settings;
        // this->directional_light = scene.directional_light;

        // for (auto& obj : objects_) {
        //     obj->deleted() = true;
        // }
        // if (j.contains("objects")) {
        //     for (const Objectio& i : j.at("objects")) {
        //         if (i.traits.type_id == "ovm_obj") {
        //             this->add_mesh(i.path);
        //         }
        //     }
        // }

        return true;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error loading Scene: " << e.what() << std::endl;
        return false;
    }
}

}
