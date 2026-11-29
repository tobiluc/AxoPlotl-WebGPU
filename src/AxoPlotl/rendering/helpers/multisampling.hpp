#pragma once
#include <webgpu/webgpu.hpp>

namespace AxoPlotl::internal
{

static constexpr uint32_t msaa_samples = 4;

inline wgpu::MultisampleState get_multisample_state(uint32_t _msaa_samples)
{
    wgpu::MultisampleState multisample{};
    multisample.count = _msaa_samples;
    multisample.mask = ~0u;
    multisample.alphaToCoverageEnabled = false;
    return multisample;
}

}