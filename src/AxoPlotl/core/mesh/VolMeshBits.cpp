#include "VolMeshBits.hpp"

namespace AxoPlotl::internal
{

void VolMeshBits::resize(const VolMeshEntityCounts& _sizes)
{
    vertex_bits_.resize(_sizes.n_vertices);
    edge_bits_.resize(_sizes.n_edges);
    face_bits_.resize(_sizes.n_faces);
    cell_bits_.resize(_sizes.n_cells);
}

void VolMeshBits::create_buffers(wgpu::Device _device)
{
    this->device_ = _device;
    vertex_bits_.create_buffer(_device);
    edge_bits_.create_buffer(_device);
    face_bits_.create_buffer(_device);
    cell_bits_.create_buffer(_device);
    vertex_bits_.write_all_bits(_device, true);
    edge_bits_.write_all_bits(_device, true);
    face_bits_.write_all_bits(_device, true);
    cell_bits_.write_all_bits(_device, true);
}

void VolMeshBits::enable_buffer_write() {
    vertex_bits_.enable_buffer_write();
    edge_bits_.enable_buffer_write();
    face_bits_.enable_buffer_write();
    cell_bits_.enable_buffer_write();
}

void VolMeshBits::disable_buffer_write() {
    vertex_bits_.disable_buffer_write();
    edge_bits_.disable_buffer_write();
    face_bits_.disable_buffer_write();
    cell_bits_.disable_buffer_write();
}

void VolMeshBits::set_vertex_bit(OVM::VH _vh, bool _b) {
    assert(device_);
    if (!_vh.is_valid()) {return;}
    vertex_bits_.write_bit(device_, _vh.idx(), _b);
}

void VolMeshBits::set_edge_bit(OVM::EH _eh, bool _b) {
    assert(device_);
    if (!_eh.is_valid()) {return;}
    edge_bits_.write_bit(device_, _eh.idx(), _b);
}

void VolMeshBits::set_face_bit(OVM::FH _fh, bool _b) {
    assert(device_);
    if (!_fh.is_valid()) {return;}
    face_bits_.write_bit(device_, _fh.idx(), _b);
}

void VolMeshBits::set_cell_bit(OVM::CH _ch, bool _b) {
    assert(device_);
    if (!_ch.is_valid()) {return;}
    cell_bits_.write_bit(device_, _ch.idx(), _b);
}

}