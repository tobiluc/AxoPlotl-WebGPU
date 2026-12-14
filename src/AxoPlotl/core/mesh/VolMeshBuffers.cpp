#include "VolMeshBuffers.hpp"

namespace AxoPlotl::internal
{

void VolMeshBuffers::create_buffers(
    const VolMesh& _mesh,
    const wgpu::Device& _device,
    const Flags& _flags)
{
    this->flags_ = _flags;

#if 1
    std::ostream& os = std::cout;
#else
    struct NullOS {
        void operator<<(const char* _c) {}
    } os;
#endif
    os << flags_ << std::endl;

    // Positions
    os << "Vertex Position Buffer...\n";
    if (_mesh.n_vertices()) {
        vertices_positions.data.resize(_mesh.n_vertices());
        for (OVM::VH vh : _mesh.vertices()) {
            const auto& p = _mesh.point(vh);
            vertices_positions.data[vh.idx()] = Position(p[0], p[1], p[2], 1);
        }
        vertices_positions.create_and_write(_device);
    }

    // Edges Barycenters
    os << "Edge Barycenter Buffer...\n";
    if (_mesh.n_edges() && has_flag(_flags, Flag::INIT_EDGE_BUFFERS)) {
        edges_centers.data.resize(_mesh.n_edges());
        for (OVM::EH eh : _mesh.edges()) {
            const auto& p = _mesh.barycenter(eh);
            edges_centers.data[eh.idx()] = {p[0], p[1], p[2], 1};
        }
        edges_centers.create_and_write(_device);
    }

    // Faces Barycenters
    os << "Face Barycenter Buffer...\n";
    if (_mesh.n_faces() && has_flag(_flags, Flag::INIT_FACE_BUFFERS)) {
        faces_centers.data.resize(_mesh.n_faces());
        for (OVM::FH fh : _mesh.faces()) {
            const auto& p = _mesh.barycenter(fh);
            faces_centers.data[fh.idx()] = {p[0], p[1], p[2], 1};
        }
        faces_centers.create_and_write(_device);
    }

    // Cells Barycenters
    os << "Cell Barycenter Buffer...\n";
    if (_mesh.n_cells() && has_flag(_flags, Flag::INIT_CELL_BUFFERS)) {
        cells_centers.data.resize(_mesh.n_cells());
        for (OVM::CH ch : _mesh.cells()) {
            const auto& p = _mesh.barycenter(ch);
            cells_centers.data[ch.idx()] = {p[0], p[1], p[2], 1};
        }
        cells_centers.create_and_write(_device);
    }

    // HalfFaces Normals
    os << "Face Normal Buffer...\n";
    if (_mesh.n_faces() && has_flag(_flags, Flag::INIT_NORMAL_BUFFER)) {
        if (has_flag(_flags, Flag::SPLIT_FACES_IN_HALF))
        {
            halffaces_normals.data.resize(_mesh.n_halffaces());
            for (OVM::HFH hfh : _mesh.halffaces()) {
                const auto& n = _mesh.normal(hfh);
                halffaces_normals.data[hfh.idx()] = {n[0], n[1], n[2], 0};
            }
            halffaces_normals.create_and_write(_device);
        }
        else
        {
            halffaces_normals.data.resize(_mesh.n_faces());
            for (OVM::FH fh : _mesh.faces()) {
                OVM::HFH hfh = fh.halfface_handle(0);
                const auto& n = _mesh.normal(hfh);
                halffaces_normals.data[fh.idx()] = {n[0], n[1], n[2], 0};
            }
            halffaces_normals.create_and_write(_device);
        }
    }

    // Halfedge Instances
    os << "Edge Instance Buffer...\n";
    if (_mesh.n_halfedges() && has_flag(_flags, Flag::INIT_EDGE_BUFFERS)) {
        if (has_flag(_flags, Flag::SPLIT_EDGES_IN_HALF))
        {
            halfedges_instances.data.resize(_mesh.n_halfedges());
            for (OVM::HEH heh : _mesh.halfedges()) {
                OVM::VH vh0 = _mesh.from_vertex_handle(heh);
                OVM::VH vh1 = _mesh.to_vertex_handle(heh);
                halfedges_instances.data[heh.idx()] = HalfEdgeInstance{
                    .vh0 = vh0.uidx(),
                    .vh1 = vh1.uidx(),
                    .heh = heh.uidx()
                };
            }
            halfedges_instances.create_and_write(_device);
        }
        else
        {
            halfedges_instances.data.resize(_mesh.n_edges());
            for (OVM::EH eh : _mesh.edges()) {
                OVM::HEH heh = eh.halfedge_handle(0);
                OVM::VH vh0 = _mesh.from_vertex_handle(heh);
                OVM::VH vh1 = _mesh.to_vertex_handle(heh);
                halfedges_instances.data[eh.idx()] = HalfEdgeInstance{
                    .vh0 = vh0.uidx(),
                    .vh1 = vh1.uidx(),
                    .heh = eh.uidx()
                };
            }
            halfedges_instances.create_and_write(_device);
        }
    }

    // HalfFace Indices - Triangulated
    os << "Face Index Buffer...\n";
    if (_mesh.n_faces() && has_flag(_flags, Flag::INIT_FACE_BUFFERS)) {
        halffaces_indices.data.clear();
        halffaces_indices.data.reserve(6*_mesh.n_faces());
        if (has_flag(_flags, Flag::SPLIT_FACES_IN_HALF))
        {
            for (OVM::HFH hfh : _mesh.halffaces()) {
                std::vector<OVM::VH> vhs = _mesh.get_halfface_vertices(hfh);
                for (int i = 1; i < vhs.size()-1; ++i) {
                    halffaces_indices.data.push_back({.vh = vhs[0].uidx(), .hfh = hfh.uidx()});
                    halffaces_indices.data.push_back({.vh = vhs[i].uidx(), .hfh = hfh.uidx()});
                    halffaces_indices.data.push_back({.vh = vhs[i+1].uidx(), .hfh = hfh.uidx()});
                }
            }
            halffaces_indices.create_and_write(_device);
        }
        else
        {
            for (OVM::FH fh : _mesh.faces()) {
                OVM::HFH hfh = fh.halfface_handle(0);
                std::vector<OVM::VH> vhs = _mesh.get_halfface_vertices(hfh);
                for (int i = 1; i < vhs.size()-1; ++i) {
                    halffaces_indices.data.push_back({.vh = vhs[0].uidx(), .hfh = fh.uidx()});
                    halffaces_indices.data.push_back({.vh = vhs[i].uidx(), .hfh = fh.uidx()});
                    halffaces_indices.data.push_back({.vh = vhs[i+1].uidx(), .hfh = fh.uidx()});
                }
            }
            halffaces_indices.create_and_write(_device);
        }
    }

    // Cell Indices
    os << "Cell Index Buffer...\n";
    if (_mesh.n_cells() && has_flag(_flags, Flag::INIT_CELL_BUFFERS)) {
        cells_indices.data.clear();
        cells_indices.data.reserve(12*_mesh.n_cells());
        for (OVM::CH ch : _mesh.cells()) {
            for (OVM::HFH hfh : _mesh.cell_halffaces(ch)) {
                std::vector<OVM::VH> vhs = _mesh.get_halfface_vertices(hfh);
                for (int i = 1; i < vhs.size()-1; ++i) {
                    cells_indices.data.push_back({.vh = vhs[0].uidx(), .ch=ch.uidx(), .hfh = hfh.uidx()});
                    cells_indices.data.push_back({.vh = vhs[i].uidx(), .ch=ch.uidx(), .hfh = hfh.uidx()});
                    cells_indices.data.push_back({.vh = vhs[i+1].uidx(), .ch=ch.uidx(), .hfh = hfh.uidx()});
                }
            }
        }
        cells_indices.create_and_write(_device);
    }

    os << "Bit Buffers...\n";
    mesh_bits.resize(VolMeshEntityCounts(_mesh));
    mesh_bits.create_buffers(_device);

    this->initialized_ = true;
    os << "Initialized Buffers.\n";
}

void VolMeshBuffers::update_positions(const wgpu::Queue& _queue, const std::vector<Position>& _positions)
{
    vertices_positions.data = _positions;
    _queue.writeBuffer(
        vertices_positions.buffer,
        0,
        vertices_positions.data.data(),
        sizeof(vertices_positions.data));
}

}
