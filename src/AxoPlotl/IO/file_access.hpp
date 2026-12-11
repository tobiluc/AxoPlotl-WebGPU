#pragma once

#include <filesystem>
#include <AxoPlotl/core/mesh/VolMesh.hpp>

namespace AxoPlotl::io
{

enum class MeshFormat {
    UNKNOWN,
    OVM,
    OM,
    OBJ,
    PLY,
    VTK
};

enum class ReadMeshStatus {
    OK = 0,
    READ_ERROR = 1
};

struct ReadMeshResult
{
    ReadMeshStatus status = ReadMeshStatus::READ_ERROR;
    std::optional<std::string> error_msg = std::nullopt;
    MeshFormat format;
};

ReadMeshResult read_mesh(
    const std::filesystem::path& _path,
    VolMesh& _mesh);

}
