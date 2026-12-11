#pragma once

#include "OpenVolumeMesh/IO/PropertyCodecs.hh"
#include "OpenVolumeMesh/IO/ReadOptions.hh"
#include "OpenVolumeMesh/IO/ovmb_write.hh"
#include <OpenVolumeMesh/IO/ovmb_read.hh>
#include <AxoPlotl/rendering/wgpu_commons.hpp>
#include <AxoPlotl/rendering/redraw.hpp>
#include <AxoPlotl/core/objects/ObjectBase.hpp>
#include <AxoPlotl/core/Camera.hpp>
#include <AxoPlotl/rendering/renderers/Matrix3x3Renderer.hpp>
#include <webgpu/webgpu.hpp>
#include <AxoPlotl/core/mesh/VolMesh.hpp>
#include <AxoPlotl/core/objects/OpenVolumeMeshObject.hpp>
#include <filesystem>
#include <AxoPlotl/utils/ViewSize.hpp>

namespace AxoPlotl::internal
{

class Scene
{
    friend class AxoPlotl::Application;

protected:
    void init();

    void cleanup() {
        save_destroy_release(origin_position_buffer_);
        unit_frame_renderer_.cleanup();
        objects_.clear();
    }

    bool deleted_ = false;
    Application* app_ = nullptr;
    std::vector<std::shared_ptr<ObjectBase>> objects_;

    wgpu::Buffer origin_position_buffer_;
    Matrix3x3Renderer unit_frame_renderer_;
    // OpenVolumeMeshObject* mouse_obj_;

    Camera camera_;

    auto get_objects_with_internal() const {
        return objects_ | std::views::filter([&](const std::shared_ptr<ObjectBase> _obj) {
            return !_obj->deleted();
        });;
    }

public:
    DirectionalLight directional_light;
    std::string name = "Scene";

    Scene(Application *_app) : app_(_app), unit_frame_renderer_(2)
    {};

    ~Scene() {
        cleanup();
    }

    void update(float _dt);

    void fixed_update(float _dt);

    void render(wgpu::RenderPassEncoder _render_pass,
                const ViewSize _view_size,
                bool _allow_input = true);

    void draw_viewport_ui();

    void delete_objects();

    std::shared_ptr<OpenVolumeMeshObject> add_mesh(const std::filesystem::path& _path);

    std::shared_ptr<OpenVolumeMeshObject> add_mesh(VolMesh&& _mesh) {
        return add_object<OpenVolumeMeshObject>(std::move(_mesh));
    }
    
    template<typename VecT, typename TopoKernelT>
    std::shared_ptr<OpenVolumeMeshObject> add_mesh(const OVM::GeometryKernel<VecT, TopoKernelT>& _mesh
        = OVM::GeometryKernel<VecT, TopoKernelT>())
    {
        std::stringstream ss;
        auto codecs = OVM::IO::g_default_property_codecs;
        auto write_res = OVM::IO::ovmb_write(ss, _mesh, OVM::IO::WriteOptions(), codecs);
        if (write_res != OVM::IO::WriteResult::Ok) {
            std::cerr << OVM::IO::to_string(write_res) << std::endl;
            return nullptr;
        }
        VolMesh mesh;
        auto read_res = OVM::IO::ovmb_read(ss, mesh, OVM::IO::ReadOptions(), codecs);
        if (read_res != OVM::IO::ReadResult::Ok) {
            std::cerr << OVM::IO::to_string(read_res) << std::endl;
            return nullptr;
        }
        return add_object<OpenVolumeMeshObject>(std::move(mesh));
    }

    template<typename Object, typename ...Args>
    std::shared_ptr<Object> add_object(Args&&... _args)
    {
        auto object = std::make_shared<Object>(
            this,
            std::forward<Args>(_args)...
        );

        objects_.push_back(object);
        object->init();
        object->recompute_bounding_box();

        if (settings.zoom_to_new_object) {
            zoom_to_box(object->bounding_box());
        }

        return object;
    }

    // template<typename Object, typename ...Args>
    // std::shared_ptr<Object> add_object(Args... _args)
    // {
    //     auto object = std::make_shared<Object>(
    //         this,
    //         std::forward<Args>(_args)...
    //     );
    //     objects_.push_back(object);
    //     object->init();
    //     object->recompute_bounding_box();
    //     if (settings.zoom_to_new_object) {
    //         zoom_to_box(object->bounding_box());
    //     }
    //     return object;
    // }

    auto get_objects() const {
        return objects_ | std::views::filter([&](const std::shared_ptr<ObjectBase> _obj) {
            return !_obj->deleted() && !_obj->is_internal();
        });;
    }

    auto get_target_objects() const {
        return get_objects() | std::views::filter([&](const std::shared_ptr<ObjectBase> _obj) {
            return _obj->target();
        });
    }

    std::shared_ptr<ObjectBase> get_object(int _id) const {
        for (auto obj : get_objects_with_internal()) {
            if (obj->id() == _id) {
                return obj;
            }
        }
        return nullptr;
    }

    template <typename Object>
    std::shared_ptr<Object> get_object(int _id) const {
        for (auto const& obj : get_objects_with_internal()) {
            if (obj->id() == _id) {
                return std::dynamic_pointer_cast<Object>(obj);
            }
        }
        return nullptr;
    }

    void sort_objects(
        std::function<bool(
            const std::shared_ptr<ObjectBase>&,
            const std::shared_ptr<ObjectBase>&)> _comp)
    {
        std::sort(objects_.begin(), objects_.end(), _comp);
    }

    void zoom_to_box(const BoundingBox& _bbox) {
        camera_.zoom_to_box(_bbox.min(),_bbox.max());
        trigger_scene_redraw();
    }

    Application& app() {return *app_;}
    const Application& app() const {return *app_;}

    Camera& camera() {
        return camera_;
    }

    bool& deleted() {
        return deleted_;
    }

    struct Settings
    {
        bool zoom_to_new_object = true;
        float clear_color[3] = {1,1,1};
        bool show_axis_cross = true;
        bool show_orbit_target_cross = false;
        bool light_from_camera = false;

        NLOHMANN_DEFINE_TYPE_INTRUSIVE(Settings,
            zoom_to_new_object,
            clear_color, show_axis_cross,
            show_orbit_target_cross,
            light_from_camera);
    } settings;

    bool save_to_file(const std::filesystem::path& _path) const;

    bool load_from_file(const std::filesystem::path& _path);

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Scene,
        camera_, settings, directional_light);
};


}
