#pragma once
#include <AxoPlotl/core/mesh/VolMeshBuffers.hpp>
#include <AxoPlotl/rendering/renderers/MeshHalfFaceRenderer.hpp>
#include <AxoPlotl/rendering/renderers/MeshHalfEdgeRenderer.hpp>
#include <AxoPlotl/core/objects/ObjectBase.hpp>

namespace AxoPlotl
{

using namespace internal;

class TranslateGizmo : public ObjectBase
{
friend class DebugPlugin;

public:
    TranslateGizmo(internal::Scene* _scene) :
        ObjectBase(_scene, "Translate", true)
    {}

    ~TranslateGizmo() {cleanup();}

    void init() override;

    void cleanup() override;

    void update(float _dt) override;

    void fixed_update(float _dt) override;
    
    bool on_mouse_just_released(const Picker::Pixel& _p, const Mouse::Button _button) override;

    bool on_mouse_just_pressed(const Picker::Pixel& _p, const Mouse::Button _button) override;

    bool on_mouse_down(const Picker::Pixel& _p, const Mouse::Button _button) override;

    void render(
        wgpu::RenderPassEncoder _render_pass,
        const ViewSize& _view_size,
        const Mat4x4& _view,
        const Mat4x4& _proj) override;

    void draw_info_ui() override;

    void recompute_bounding_box() override;

private:

protected:
    VolMesh mesh_;
    VolMesh line_mesh_;
    OpenVolumeMesh::FacePropertyT<int> f_axis_prop_;
    VolMeshBuffers f_buffers_;
    VolMeshBuffers l_buffers_;
    MeshHalfFaceRenderer f_renderer_;
    MeshHalfEdgeRenderer l_renderer_;
    std::optional<int> dragged_axis_ = std::nullopt;
    Vec3 prev_mouse_ = {0,0,0};
    Vec3 curr_mouse_ = {0,0,0};
    Vec3 drag_ = {0,0,0};
};

};
