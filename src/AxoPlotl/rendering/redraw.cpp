#include "redraw.hpp"

static uint32_t n_frames_ = 10;

void AxoPlotl::internal::trigger_scene_redraw(uint32_t _n_frames)
{
    n_frames_ = _n_frames;
}

bool AxoPlotl::internal::should_redraw_scene()
{
    n_frames_ -= (n_frames_>0);
    return (n_frames_>0);
}

uint32_t AxoPlotl::internal::num_scene_redraw_frames()
{
    return n_frames_;
}
