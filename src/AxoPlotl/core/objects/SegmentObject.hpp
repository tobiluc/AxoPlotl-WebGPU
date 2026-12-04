#pragma once

#include "AxoPlotl/rendering/renderers/MeshHalfEdgeRenderer.hpp"
#include <AxoPlotl/core/AxoPlotl_fwd.hpp>
#include <AxoPlotl/core/objects/ObjectBase.hpp>

namespace AxoPlotl
{

class SegmentObject : public ObjectBase
{
private:
    MeshHalfEdgeRenderer renderer_;
    std::shared_ptr<VolMesh> mesh_;
    VolMeshBuffers mesh_data_;
    std::array<std::array<float,4>,2> input_;

public:
    SegmentObject(
        internal::Scene* _scene) :
        ObjectBase(_scene, ""),
        mesh_(std::make_shared<VolMesh>(VolMesh())),
        mesh_data_(mesh_)
    {
        this->name_ = "Segment " + std::to_string(id());
        OVM::VH vh0 = mesh_->add_vertex(OVMVec3(0,0,0));
        OVM::VH vh1 = mesh_->add_vertex(OVMVec3(1,1,1));
        mesh_->add_edge(vh0, vh1);
        input_[0] = {0,0,0,1};
        input_[1] = {1,1,1,1};
    }

    ~SegmentObject() {
        cleanup();
    }

    void render(
        wgpu::RenderPassEncoder _render_pass,
        const ViewSize& _view_size,
        const Mat4x4& _view,
        const Mat4x4& _proj) override;

    void draw_info_ui() override;

    void draw_settings_ui() override;

    void draw_selected_ui() override;

    void init() override;

    void cleanup() override;

    void recompute_bounding_box() override;

    inline float* point(int i) {
        return input_[i].data();
    }
};

}
