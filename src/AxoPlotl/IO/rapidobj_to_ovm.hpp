#pragma once
#include <AxoPlotl/core/mesh/VolMesh.hpp>
#include <rapidobj/rapidobj.hpp>

namespace AxoPlotl::IO
{

void rapidobj_to_openvolumemesh(const rapidobj::Result& _robj, VolMesh &_ovm);

}
