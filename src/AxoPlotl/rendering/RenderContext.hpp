#pragma once

#include <webgpu/webgpu.hpp>
#include <GLFW/glfw3.h>
#include <glfw3webgpu.h>

namespace AxoPlotl::internal
{

struct RenderContext
{
    wgpu::Instance instance;
    wgpu::Adapter adapter;
    wgpu::Device device;
    wgpu::Queue queue;
    wgpu::Surface surface;
    wgpu::SurfaceTexture surface_texture;
    wgpu::TextureFormat surface_format;

    static wgpu::TextureFormat depth_format;
    static wgpu::TextureFormat picking_format;

    void init(GLFWwindow* _window);

    wgpu::SurfaceCapabilities get_surface_capabilities() const;

    void cleanup();

    void print_report();

    void configure_surface(const int _width, const int _height);
};


}
