#pragma once
#include <webgpu/webgpu.hpp>

namespace AxoPlotl::internal
{

static constexpr uint32_t msaa_samples = 4;
inline wgpu::MultisampleState get_multisample_state()
{
    wgpu::MultisampleState multisample{};
    multisample.count = msaa_samples;
    multisample.mask = ~0u;
    multisample.alphaToCoverageEnabled = false;
    return multisample;
}

}