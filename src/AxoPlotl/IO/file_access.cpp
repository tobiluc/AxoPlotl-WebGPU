#include "file_access.hpp"
#include "OpenVolumeMesh/FileManager/FileManager.hh"
#include "OpenVolumeMesh/IO/ovmb_read.hh"
#include <OpenVolumeMesh/FileManager/VtkColorReader.hh>
#include <AxoPlotl/io/happly_to_ovm.hpp>
#include <AxoPlotl/properties/OVMPropertyCodecsGLM.hpp>
#include <AxoPlotl/io/rapidobj_to_ovm.hpp>
#include <AxoPlotl/io/om_to_ovm.hpp>

namespace AxoPlotl
{

io::ReadMeshResult io::read_mesh(const std::filesystem::path& _path)
{
    io::ReadMeshResult res;
    res.status = ReadMeshStatus::READ_ERROR;

    //---------------------
    // RapidOBJ
    //---------------------
    #ifdef AXOPLOTL_WITH_RAPIDOBJ
    if (_path.extension() == ".obj") {
        const auto& robj = rapidobj::ParseFile(_path);
        if (!robj.error) {
            rapidobj_to_openvolumemesh(robj, res.mesh);
            res.status = ReadMeshStatus::OK;
            res.format = MeshFormat::OBJ;
        }
        return res;
    }
    #endif

    //---------------------
    // HapPLY
    //---------------------
    if (_path.extension() == ".ply") {
        try {
            happly::PLYData plyIn(_path);
            happly_to_openvolumemesh(plyIn, res.mesh);
            res.status = ReadMeshStatus::OK;
            res.format = MeshFormat::PLY;
        } catch (std::runtime_error& _err) {
            std::cerr << _err.what() << std::endl;
        }
        return res;
    }

    //---------------------
    // OpenVolumeMesh
    //---------------------
    if (_path.extension() == ".ovmb") {
        auto codecs = OVM::IO::g_default_property_codecs;
        OVM::IO::register_glm_codecs(codecs);
        if (OVM::IO::ovmb_read(_path.c_str(), res.mesh, OVM::IO::ReadOptions(), codecs)
            ==OVM::IO::ReadResult::Ok) {
            res.status = ReadMeshStatus::OK;
            res.format = MeshFormat::OVM;
        }
        return res;
    } else if (_path.extension() == ".ovm") {
        OVM::IO::FileManager fm;
        if (fm.readFile(_path, res.mesh)) {
            res.status = ReadMeshStatus::OK;
            res.format = MeshFormat::OVM;
        }
        return res;
    } else if (_path.extension() == ".vtk") {
        OVM::Reader::VtkColorReader fm;
        if (fm.readFile(_path, res.mesh, true, true)) {
            res.status = ReadMeshStatus::OK;
            res.format = MeshFormat::VTK;
        }
        return res;
    }
    
    //---------------------
    // OpenMesh Fallback
    //---------------------
    #ifdef AXOPLOTL_WITH_OPENMESH 
    OpenMesh::PolyMesh_ArrayKernelT<OpenMesh::DefaultTraits> mesh;
    mesh.request_vertex_colors();
    mesh.request_vertex_texcoords2D();
    mesh.request_face_normals();

    OpenMesh::IO::Options opt;
    opt += OpenMesh::IO::Options::VertexColor;
    opt += OpenMesh::IO::Options::FaceNormal;
    opt += OpenMesh::IO::Options::VertexTexCoord;
    opt += OpenMesh::IO::Options::Custom;
    if (OpenMesh::IO::read_mesh(mesh, _path, opt)) {
        openmesh_to_openvolumemesh(mesh, res.mesh);
        res.status = ReadMeshStatus::OK;
        res.format = MeshFormat::OM;
    }
    #endif //!AXOPLOTL_WITH_OPENMESH

    return res;
}

}
