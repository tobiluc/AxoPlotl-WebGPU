#pragma once
#include <AxoPlotl/core/mesh/VolMesh.hpp>
#include <AxoPlotl/IO/happly.hpp>

namespace AxoPlotl::IO
{

void happly_to_openvolumemesh(happly::PLYData& _data, VolMesh& _ovm);

}
