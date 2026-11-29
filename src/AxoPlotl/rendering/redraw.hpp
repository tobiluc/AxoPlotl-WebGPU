#pragma once

#include <cstdint>

namespace AxoPlotl::internal
{

void trigger_scene_redraw(uint32_t _n_frames = 4);

bool should_redraw_scene();

uint32_t num_scene_redraw_frames();

}
