#pragma once
#include <AxoPlotl/core/mesh/VolMesh.hpp>
#include <AxoPlotl/io/happly.hpp>

namespace AxoPlotl::io
{

void happly_to_openvolumemesh(happly::PLYData& _data, VolMesh& _ovm);

}
