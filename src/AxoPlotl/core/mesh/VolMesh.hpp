#pragma once
#include <OpenVolumeMesh/Core/GeometryKernel.hh>

namespace AxoPlotl
{

namespace OVM = OpenVolumeMesh;

using OVMVec3 = OVM::Vec3f;

using VolMesh = OVM::GeometryKernel<OVMVec3, OpenVolumeMesh::TopologyKernel>;

// TODO: in future, we want to use a built-in mesh.entities<EntityTag>
template<typename EntityTag>
auto mesh_entities(const VolMesh& _mesh);
template<> auto inline mesh_entities<OVM::Entity::Vertex>(const VolMesh& _mesh) {return _mesh.vertices();}
template<> auto inline mesh_entities<OVM::Entity::Face>(const VolMesh& _mesh) {return _mesh.faces();}
template<> auto inline mesh_entities<OVM::Entity::HalfFace>(const VolMesh& _mesh) {return _mesh.halffaces();}
template<> auto inline mesh_entities<OVM::Entity::Edge>(const VolMesh& _mesh) {return _mesh.edges();}
template<> auto inline mesh_entities<OVM::Entity::HalfEdge>(const VolMesh& _mesh) {return _mesh.halfedges();}
template<> auto inline mesh_entities<OVM::Entity::Cell>(const VolMesh& _mesh) {return _mesh.cells();}

struct VolMeshEntityCounts {
    size_t n_vertices;
    size_t n_edges;
    size_t n_faces;
    size_t n_cells;
    VolMeshEntityCounts(const VolMesh& _mesh) : 
        n_vertices(_mesh.n_vertices()),
        n_edges(_mesh.n_edges()),
        n_faces(_mesh.n_faces()),
        n_cells(_mesh.n_cells())
    {}
};

}
