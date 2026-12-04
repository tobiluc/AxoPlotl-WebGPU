#pragma once

#include "AxoPlotl/core/mesh/VolMeshRendererCollection.hpp"
#include <AxoPlotl/core/AxoPlotl_fwd.hpp>
#include <AxoPlotl/core/objects/ObjectBase.hpp>
#include <AxoPlotl/rendering/renderers/MeshCellRenderer.hpp>

namespace AxoPlotl
{

class HexObject : public ObjectBase
{
private:

    static inline VolMesh create_hex() {
        VolMesh m;
        auto f_sidename = m.create_persistent_face_property<std::string>("f_side").value();
        OVM::VH vh0 = m.add_vertex(OVMVec3(0,0,0));
        OVM::VH vh1 = m.add_vertex(OVMVec3(0,0,1));
        OVM::VH vh2 = m.add_vertex(OVMVec3(1,0,1));
        OVM::VH vh3 = m.add_vertex(OVMVec3(1,0,0));
        OVM::VH vh4 = m.add_vertex(OVMVec3(0,1,0));
        OVM::VH vh5 = m.add_vertex(OVMVec3(1,1,0));
        OVM::VH vh6 = m.add_vertex(OVMVec3(1,1,1));
        OVM::VH vh7 = m.add_vertex(OVMVec3(0,1,1));
        f_sidename[m.add_face({vh0, vh1, vh2, vh3})] = "Bottom";
        f_sidename[m.add_face({vh0, vh4, vh7, vh1})] = "Left";
        f_sidename[m.add_face({vh2, vh6, vh5, vh3})] = "Right";
        f_sidename[m.add_face({vh4, vh5, vh6, vh7})] = "Top";
        f_sidename[m.add_face({vh1, vh7, vh6, vh2})] = "Front";
        f_sidename[m.add_face({vh0, vh3, vh5, vh4})] = "Back";
        return m;
    };

    VolMeshRendererCollection renderers_;
    VolMesh mesh_;
    VolMeshBuffers mesh_data_;
    bool request_pick_popup_ = false;
public:
    HexObject(
        internal::Scene* _scene) :
        ObjectBase(_scene, ""),
        mesh_(create_hex()),
        mesh_data_(std::make_shared<VolMesh>(mesh_))
    {
        this->name_ = "Hex " + std::to_string(id_);
    }

    ~HexObject() {
        cleanup();
    }

    void render(
        wgpu::RenderPassEncoder _render_pass,
        const ViewSize& _view_size,
        const Mat4x4& _view,
        const Mat4x4& _proj) override;

    bool on_mouse_just_pressed(const Picker::Pixel& _p, const Mouse::Button _button) override;

    void draw_viewport_ui() override;

    void draw_info_ui() override;

    void draw_settings_ui() override;

    void draw_selected_ui() override;

    void init() override;

    void cleanup() override;

    void recompute_bounding_box() override;
};

using HexahedronObject = HexObject;

}
