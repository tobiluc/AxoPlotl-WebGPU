
#include "Viewport.hpp"

#include <cmath>
#include <cstdint>
#include <AxoPlotl/core/Application.hpp>

namespace AxoPlotl::internal
{

Viewport::Viewport(Application* _app) : app_(_app)
{
}

Viewport::~Viewport()
{
    cleanup();
}

void Viewport::Resources::cleanup()
{
    // Release views before their parent textures.
    save_release(color_view_, depth_view_, picking_view_, msaa_color_view_);
    save_destroy_release(color_texture_, depth_texture_, picking_texture_, msaa_color_texture_);
}

void Viewport::cleanup()
{
    resources_.cleanup();
    size_ = {0,0};
}

void Viewport::deferred_cleanup()
{
    if (app_) [[likely]] {
        Resources old_resources = std::move(resources_);
        app_->call_deferred(
            [r = std::move(old_resources)]() mutable {
                r.cleanup();
            });
    } else {cleanup();}
}

std::optional<glm::vec2> Viewport::mouse_to_local() const
{
    const ImVec2 mouse = ImGui::GetMousePos();

    if (image_size_.x > 0.0f && image_size_.y > 0.0f) {
        // Mouse position relative to the displayed viewport image.
        const float local_x = mouse.x - image_min_.x;
        const float local_y = mouse.y - image_min_.y;

        // Convert from ImGui coordinates to texture pixel coordinates.
        const float scale_x = size().fwidth() / image_size_.x;
        const float scale_y = size().fheight() / image_size_.y;

        const float x = local_x * scale_x;
        const float y = local_y * scale_y;

        // Check bounds
        if (x >= 0.0f && y >= 0.0f && x < size().fwidth() && y < size().fheight()) {
            return glm::vec2(x, y);
        }
    }
    return std::nullopt;
}

void Viewport::resize(
    wgpu::Device _device,
    wgpu::TextureFormat _color_format,
    const ViewSize& _size)
{
    if (!_device) {
        std::cerr << "Invalid device in Viewport: Can't resize." << std::endl;
        return;
    }

    if (size_ == _size && valid()) {
        return;
    }
    size_ = _size.clamped();

    // It is important that we do not directly release Resources
    // here but at the end of the frame since there might
    // still be draws of this texture e.g. Screenshot Preview.
    deferred_cleanup();

    //------------------------------
    // Mulitisampling
    //------------------------------
    wgpu::TextureDescriptor msaa_desc{};
    msaa_desc.label = wgpu::StringView("MSAA Color");
    msaa_desc.dimension = wgpu::TextureDimension::_2D;
    msaa_desc.size = {size_.width, size_.height, 1};
    msaa_desc.format = _color_format;
    msaa_desc.mipLevelCount = 1;
    msaa_desc.sampleCount = msaa_samples;
    msaa_desc.usage = wgpu::TextureUsage::RenderAttachment;

    resources_.msaa_color_texture_ = _device.createTexture(msaa_desc);
    resources_.msaa_color_view_ = resources_.msaa_color_texture_.createView();

    //----------------------------------
    // Color texture
    //----------------------------------

    wgpu::TextureDescriptor color_desc{};

    color_desc.label = wgpu::StringView("Viewport Color");
    color_desc.dimension = wgpu::TextureDimension::_2D;
    color_desc.size = {size_.width, size_.height, 1};
    resources_.color_format_ = _color_format;
    color_desc.format = resources_.color_format_;
    color_desc.mipLevelCount = 1;
    color_desc.sampleCount = 1;

    // We need CopySrc for screenshots
    color_desc.usage =
        wgpu::TextureUsage::CopySrc |
        wgpu::TextureUsage::RenderAttachment |
        wgpu::TextureUsage::TextureBinding;

    resources_.color_texture_ = _device.createTexture(color_desc);

    wgpu::TextureViewDescriptor color_view_desc{};

    color_view_desc.format = resources_.color_format_;
    color_view_desc.dimension = wgpu::TextureViewDimension::_2D;
    color_view_desc.baseMipLevel = 0;
    color_view_desc.mipLevelCount = 1;
    color_view_desc.baseArrayLayer = 0;
    color_view_desc.arrayLayerCount = 1;
    color_view_desc.aspect = wgpu::TextureAspect::All;

    resources_.color_view_ = resources_.color_texture_.createView(color_view_desc);

    //----------------------------------
    // Depth texture
    //----------------------------------

    wgpu::TextureDescriptor depth_desc{};

    depth_desc.label = wgpu::StringView("Viewport Depth");
    depth_desc.dimension = wgpu::TextureDimension::_2D;
    depth_desc.size = {size_.width, size_.height, 1};
    depth_desc.format = RenderContext::depth_format;
    depth_desc.mipLevelCount = 1;
    depth_desc.sampleCount = 1;
    depth_desc.usage = wgpu::TextureUsage::RenderAttachment;

    resources_.depth_texture_ = _device.createTexture(depth_desc);

    wgpu::TextureViewDescriptor depth_view_desc{};

    depth_view_desc.format = RenderContext::depth_format;
    depth_view_desc.dimension = wgpu::TextureViewDimension::_2D;
    depth_view_desc.baseMipLevel = 0;
    depth_view_desc.mipLevelCount = 1;
    depth_view_desc.baseArrayLayer = 0;
    depth_view_desc.arrayLayerCount = 1;
    depth_view_desc.aspect = wgpu::TextureAspect::DepthOnly;

    resources_.depth_view_ = resources_.depth_texture_.createView(depth_view_desc);

    // ----------------------------------
    // Picking texture
    // ----------------------------------

    wgpu::TextureDescriptor picking_desc{};

    picking_desc.label = wgpu::StringView("Viewport Picking");
    picking_desc.dimension = wgpu::TextureDimension::_2D;
    picking_desc.size = {size_.width, size_.height, 1};
    picking_desc.format = RenderContext::picking_format;
    picking_desc.mipLevelCount = 1;
    picking_desc.sampleCount = 1;

    // TextureBinding is used if we want to render the texture
    // using draw_texture
    picking_desc.usage =
        wgpu::TextureUsage::RenderAttachment |
        wgpu::TextureUsage::CopySrc |
        wgpu::TextureUsage::TextureBinding;

    resources_.picking_texture_ = _device.createTexture(picking_desc);
    resources_.picking_view_ = resources_.picking_texture_.createView();
}

bool Viewport::draw_ui(
    wgpu::Device _device, wgpu::TextureFormat _color_format)
{
    visible_ = false;
    hovered_ = false;
    focused_ = false;
    right_clicked_ = false;
    left_clicked_ = false;

    if (!ImGui::Begin("Viewport")) {
        ImGui::End();
        return false;
    }

    const ImVec2 available = ImGui::GetContentRegionAvail();

    if (available.x <= 1.0f || available.y <= 1.0f) {
        ImGui::End();
        return false;
    }

    // Convert ImGui coordinates to framebuffer pixels.
    const ImGuiIO& io = ImGui::GetIO();

    const ViewSize full_size{
        .width = static_cast<uint32_t>(
            std::round(available.x * io.DisplayFramebufferScale.x)),
        .height = static_cast<uint32_t>(
            std::round(available.y * io.DisplayFramebufferScale.y))
    };

    // Resize before displaying the texture.
    resize(_device, _color_format, full_size);

    // Dawn C++ handle -> raw WebGPU handle.
    const WGPUTextureView raw_view = static_cast<WGPUTextureView>(resources_.color_view_);
    const ImTextureID texture_id = (ImTextureID)(intptr_t)raw_view;

    const ImVec2 image_pos = ImGui::GetCursorScreenPos();

    ImGui::Image(
        ImTextureRef(texture_id),
        available,
        ImVec2(0.0f, 0.0f),
        ImVec2(1.0f, 1.0f)
        );

    // Inject custom UI
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    for (const auto& callback : callbacks_) {
        callback(draw_list, image_pos);
    }

    image_min_ = ImGui::GetItemRectMin();
    image_size_ = ImGui::GetItemRectSize();

    hovered_ = ImGui::IsItemHovered();
    focused_ = ImGui::IsWindowFocused();

    right_clicked_ =
        hovered_ &&
        ImGui::IsMouseClicked(ImGuiMouseButton_Right);

    left_clicked_ =
        hovered_ &&
        ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    if (hovered_) {
        const ImVec2 mouse = io.MousePos;

        mouse_x_ =
            (mouse.x - image_min_.x) *
            static_cast<float>(size_.width) / image_size_.x;

        mouse_y_ =
            (mouse.y - image_min_.y) *
            static_cast<float>(size_.height) / image_size_.y;
    }

    visible_ = true;

    ImGui::End();

    return true;
}

}
