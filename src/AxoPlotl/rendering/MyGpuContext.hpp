#pragma once

#include <webgpu/webgpu.hpp>

namespace AxoPlotl::internal
{

struct GpuContext
{
    wgpu::Instance instance;
    wgpu::Adapter adapter;
    wgpu::Device device;
    wgpu::Queue queue;

    void init(wgpu::Instance _instance,
              const wgpu::Surface& _surface);

    void cleanup();

    void print_report();
};

struct RenderContext
{
    wgpu::Surface surface;
    wgpu::SurfaceTexture surface_texture;
    wgpu::TextureFormat surface_format;

    static wgpu::TextureFormat depth_format;
    static wgpu::TextureFormat picking_format;

    wgpu::SurfaceCapabilities get_surface_capabilities(const GpuContext& _gpu_context) const;

    void cleanup();

    void configure_surface(const GpuContext& _gpu_context, const int _width, const int _height);
};


}
