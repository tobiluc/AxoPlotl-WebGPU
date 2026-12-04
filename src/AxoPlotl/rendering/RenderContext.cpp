#include "RenderContext.hpp"
#include <AxoPlotl/rendering/wgpu_commons.hpp>

namespace AxoPlotl::internal
{

wgpu::TextureFormat RenderContext::depth_format = wgpu::TextureFormat::Depth24Plus;
wgpu::TextureFormat RenderContext::picking_format = wgpu::TextureFormat::RGBA32Uint;

void RenderContext::init(GLFWwindow* _window)
{
    //----------------------------
    // Instance, Surface, Adapter
    //----------------------------
    instance = wgpuCreateInstance(nullptr);
    surface = glfwGetWGPUSurface(instance, _window);

    wgpu::RequestAdapterOptions adapterOpts = {};
    adapterOpts.compatibleSurface = surface;
    adapter = instance.requestAdapter(adapterOpts);

    //------------------
    // Device
    //------------------
    wgpu::Limits requiredLimits{};
    adapter.getLimits(&requiredLimits);

    wgpu::DeviceDescriptor deviceDesc = {};
    deviceDesc.label = wgpu::StringView("AxoPlotl Device");
    deviceDesc.requiredFeatureCount = 0;
    deviceDesc.requiredLimits = &requiredLimits;
    deviceDesc.defaultQueue.nextInChain = nullptr;
    deviceDesc.defaultQueue.label = wgpu::StringView("AxoPlotl Default Queue");

    deviceDesc.deviceLostCallbackInfo.callback = [](
         WGPUDevice const* _device,
         WGPUDeviceLostReason _reason,
         WGPUStringView _message,
         void* _userdata1, void* _userdata2)
    {
        std::cerr << "Device lost: " << static_cast<uint32_t>(_reason);

        if (_message.data) {
            std::cerr << " (" << std::string_view(_message.data, _message.length) << ")";
        }
        std::cerr << std::endl;
    };
    deviceDesc.uncapturedErrorCallbackInfo.callback = [](
                                                          WGPUDevice const* _device,
                                                          WGPUErrorType _type,
                                                          WGPUStringView _message,
                                                          void* _userdata1, void* _userdata2)
    {
        std::cerr << "WebGPU Error (" << static_cast<uint32_t>(_type) << "): "
                  << _message.data << std::endl;
        std::exit(1);
    };
    deviceDesc.uncapturedErrorCallbackInfo.userdata1 = nullptr;
    deviceDesc.uncapturedErrorCallbackInfo.userdata2 = nullptr;

    device = adapter.requestDevice(deviceDesc);
    queue = device.getQueue();

    //------------------
    // Configure Surface
    //------------------
    int fbWidth, fbHeight;
    glfwGetFramebufferSize(_window, &fbWidth, &fbHeight);
    configure_surface(fbWidth, fbHeight);
}

void RenderContext::print_report()
{
    WGPUGlobalReport report;
    wgpuGenerateReport(instance, &report);
    // std::cout << "Surfaces ElementSize: " << report.surfaces.elementSize << std::endl;
    // std::cout << "Surfaces NumAllocated: " << report.surfaces.numAllocated << std::endl;
    // std::cout << "Buffers ElementSize: " << report.hub.buffers.elementSize << std::endl;
    // std::cout << "Buffers NumAllocated: " << report.hub.buffers.numAllocated << std::endl;
    // std::cout << "RenderBundles ElementSize: " << report.hub.renderBundles.elementSize << std::endl;
    // std::cout << "RenderBundles NumAllocated: " << report.hub.renderBundles.numAllocated << std::endl;
    std::cout << "Textures ElementSize: " << report.hub.textures.elementSize << std::endl;
    std::cout << "Textures NumAllocated: " << report.hub.textures.numAllocated << std::endl;
    std::cout << "Textures KeptFromUser: " << report.hub.textures.numKeptFromUser << std::endl;
    std::cout << "Textures ReleasedFromUser: " << report.hub.textures.numReleasedFromUser << std::endl;
    // std::cout << "TextureViews ElementSize: " << report.hub.textureViews.elementSize << std::endl;
    // std::cout << "TextureViews NumAllocated: " << report.hub.textureViews.numAllocated << std::endl;
}

wgpu::SurfaceCapabilities RenderContext::get_surface_capabilities() const {
    wgpu::SurfaceCapabilities surf_caps{};
    surface.getCapabilities(adapter, &surf_caps);
    return surf_caps;
}

void RenderContext::cleanup() {
    auto queue = device.getQueue();
    save_release(queue, adapter, device);
    save_unconfigure_release(surface);
    surface_format = wgpu::TextureFormat::Undefined;
}

void RenderContext::configure_surface(const int _width, const int _height)
{
    if (_width <= 0 || _height <= 0) {return;}

    // Configure the surface
    wgpu::SurfaceConfiguration config = {};

    // Configuration of the textures created for the underlying swap chain
    config.width = static_cast<uint32_t>(_width);
    config.height = static_cast<uint32_t>(_height);
    config.usage = wgpu::TextureUsage::RenderAttachment;
    auto capabilities = get_surface_capabilities();
    config.format = capabilities.formats[0];
    for (size_t i = 0; i < capabilities.formatCount; ++i) {
        auto format = capabilities.formats[i];
        if (format == wgpu::TextureFormat::BGRA8UnormSrgb) {
            config.format = format;
            break;
        }
        if (format == wgpu::TextureFormat::RGBA8UnormSrgb) {
            config.format = format;
        }
}
    surface_format = config.format;

    // And we do not need any particular view format:
    config.viewFormatCount = 0;
    config.viewFormats = nullptr;
    config.device = device;
    config.presentMode = wgpu::PresentMode::Fifo;
    config.alphaMode = capabilities.alphaModes[0];

    surface.unconfigure();
    surface.configure(config);
    capabilities.freeMembers();
}

}
