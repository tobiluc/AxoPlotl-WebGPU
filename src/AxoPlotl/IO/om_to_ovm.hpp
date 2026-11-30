#pragma once
#ifdef AXOPLOTL_WITH_OPENMESH
#include <OpenMesh/Core/Mesh/PolyMesh_ArrayKernelT.hh>
#include <OpenMesh/Core/IO/Meshio.hh>
#include <OpenMesh/Core/IO/Options.hh>
#include <AxoPlotl/core/mesh/VolMesh.hpp>

namespace AxoPlotl::io
{

void openmesh_to_openvolumemesh(const OpenMesh::PolyMesh_ArrayKernelT<OpenMesh::DefaultTraits>& _om, VolMesh& _ovm);

}
#endif //!AXOPLOTL_WITH_OPENMESH
