#pragma once
#include <AxoPlotl/rendering/renderers/renderers.hpp>
#include <utility>

namespace AxoPlotl::internal
{

class VolMeshRendererCollection
{
private:
    internal::MeshVertexRenderer vertex_renderer_;
    internal::MeshHalfEdgeRenderer edge_renderer_;
    internal::MeshHalfFaceRenderer face_renderer_;
    internal::MeshCellRenderer cell_renderer_;
    Vector3Renderer vec3_renderer_;
    Matrix3x3Renderer mat3x3_renderer_;

public:

    ~VolMeshRendererCollection() {cleanup();}

    template<typename EntityTag>
    auto& entity_renderer();
    template<> auto& entity_renderer<OVM::Entity::Cell>() {return cell_renderer_;}
    template<> auto& entity_renderer<OVM::Entity::Face>() {return face_renderer_;}
    template<> auto& entity_renderer<OVM::Entity::HalfFace>() {return face_renderer_;}
    template<> auto& entity_renderer<OVM::Entity::Edge>() {return edge_renderer_;}
    template<> auto& entity_renderer<OVM::Entity::HalfEdge>() {return edge_renderer_;}
    template<> auto& entity_renderer<OVM::Entity::Vertex>() {return vertex_renderer_;}
    Vector3Renderer& vector3_renderer() {return vec3_renderer_;}
    Matrix3x3Renderer& matrix3x3_renderer() {return mat3x3_renderer_;}
    MeshVertexRenderer& vertex_renderer() {return vertex_renderer_;}
    MeshHalfEdgeRenderer& edge_renderer() {return edge_renderer_;}
    MeshHalfFaceRenderer& face_renderer() {return face_renderer_;}
    MeshCellRenderer& cell_renderer() {return cell_renderer_;}

    template <typename Func, typename... Args>
    void call_for_each(Func&& _func, Args&&... _args) {
        (_func(std::forward<Args>(_args)), ...);
    }

    template <typename... Renderers>
    bool has_value_mode(PropValueMode _mode, Renderers&... _renderers) {
        return ((_renderers.property_filter_options().value_mode == _mode) || ...);
    }

    void init(uint32_t _object_id, const VolMeshBuffers& _data, const RenderContext& _render_context)
    {
        const wgpu::Device& device = _render_context.device;
        assert(_data.is_initialized());

        vertex_renderer_.init(_object_id, _render_context,
            _data.vertices_positions);
        edge_renderer_.init(_object_id, _render_context,
            _data.vertices_positions,
            _data.halfedges_instances);
        face_renderer_.init(_object_id, _render_context,
            _data.vertices_positions,
            _data.halffaces_indices,
            _data.halffaces_normals);
        cell_renderer_.init(_object_id, _render_context,
            _data.vertices_positions,
            _data.cells_indices,
            _data.cells_centers,
            _data.halffaces_normals,
            _data.mesh_bits.c_bits());
    }

    void cleanup() {
        call_for_each(
            [&](auto& renderer) {renderer.cleanup();},
            cell_renderer_,
            face_renderer_,
            edge_renderer_,
            vertex_renderer_,
            vec3_renderer_,
            mat3x3_renderer_
        );
    }

    void set_directional_light(const DirectionalLight& _light) {
        call_for_each(
            [&](auto& renderer) {renderer.directional_light() = _light;},
            cell_renderer_,
            face_renderer_,
            edge_renderer_,
            vertex_renderer_
        );
    }

    void set_clip_box(const ClipBox& _cb) {
        call_for_each(
            [&](auto& renderer) {renderer.clip_box() = _cb;},
            cell_renderer_,
            face_renderer_,
            edge_renderer_,
            vertex_renderer_,
            vec3_renderer_,
            mat3x3_renderer_
        );
    }

    void configure_like(const VolMeshRendererCollection& _r) {
        vertex_renderer_.configure_like(_r.vertex_renderer_);
        edge_renderer_.configure_like(_r.edge_renderer_);
        face_renderer_.configure_like(_r.face_renderer_);
        cell_renderer_.configure_like(_r.cell_renderer_);
        vec3_renderer_.configure_like(_r.vec3_renderer_);
        mat3x3_renderer_.configure_like(_r.mat3x3_renderer_);
    }

    void render(const wgpu::RenderPassEncoder& _render_pass, const MVP& _mvp, const ViewSize& _size, const Picker::Entity& _selected_entity)
    {
        const auto& mvp_mat = _mvp.modelviewproj();

        cell_renderer_.render(_size, _render_pass, mvp_mat, _selected_entity);
        face_renderer_.render(_size, _render_pass, mvp_mat, _selected_entity);
        edge_renderer_.render(_size, _render_pass, _mvp, _selected_entity);
        vertex_renderer_.render(_size, _render_pass, _mvp, _selected_entity);

        vec3_renderer_.enabled() = has_value_mode(
            PropValueMode::VEC3,
            vertex_renderer_,
            edge_renderer_,
            face_renderer_,
            cell_renderer_
        );

        mat3x3_renderer_.enabled() = has_value_mode(
            PropValueMode::MAT3x3,
            vertex_renderer_,
            edge_renderer_,
            face_renderer_,
            cell_renderer_
        );

        vec3_renderer_.render(_size, _render_pass, mvp_mat);
        mat3x3_renderer_.render(_size, _render_pass, mvp_mat);
    }
};

}