#pragma once
#ifdef AXOPLOTL_WITH_RAPIDOBJ

#include <AxoPlotl/core/mesh/VolMesh.hpp>
#include <rapidobj/rapidobj.hpp>

namespace AxoPlotl::io
{

void rapidobj_to_openvolumemesh(const rapidobj::Result& _robj, VolMesh &_ovm);

}

#endif
