#pragma once
#include <OpenMesh/Core/Mesh/PolyMesh_ArrayKernelT.hh>
#include <AxoPlotl/core/mesh/VolMesh.hpp>

namespace AxoPlotl::IO
{

void openmesh_to_openvolumemesh(const OpenMesh::PolyMesh_ArrayKernelT<OpenMesh::DefaultTraits>& _om, VolMesh& _ovm);

}
