#pragma once
#include <AxoPlotl/core/Scene.hpp>
#include <AxoPlotl/core/Application.hpp>
#include <AxoPlotl/Config.hpp>
#include <AxoPlotl/tools/tools.hpp>
#include <AxoPlotl/gui/fonts.hpp>
#include <AxoPlotl/rendering/renderers/renderers.hpp>
#include <AxoPlotl/io/file_access.hpp>

namespace AxoPlotl
{

// Convenience Access to a static Application
AxoPlotl::Application& AxoPlotl();
    
float memory_usage_mb();

}
