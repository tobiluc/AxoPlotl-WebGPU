#include "AxoPlotl/input/Gamepad.hpp"
#define IMGUI_DEFINE_MATH_OPERATORS
#include "Application.hpp"
#include "AxoPlotl/gui/fonts.hpp"
#include "AxoPlotl/gui/themes.hpp"
#include "AxoPlotl/input/Mouse.hpp"
#include "AxoPlotl/rendering/redraw.hpp"
#include "ImGuiFileDialog.h"
#include <cassert>
#include <imgui.h>
#include <backends/imgui_impl_wgpu.h>
#include <backends/imgui_impl_glfw.h>
#include <mach/task_info.h>
#include <mach/mach.h>
#include <AxoPlotl/rendering/wgpu_commons.hpp>
#include <OpenVolumeMesh/IO/ovmb_write.hh>
#include <imgui_internal.h>
#include <AxoPlotl/io/texture_io.hpp>
#include <AxoPlotl/utils/ScopeExit.hpp>
#include "AxoPlotl/gui/cursors.hpp"

#ifdef WEBGPU_BACKEND_WGPU
#  include <webgpu/wgpu.h>
#endif // WEBGPU_BACKEND_WGPU

void wgpuPollEvents(
    [[maybe_unused]] wgpu::Device _device,
    [[maybe_unused]] bool _yield_to_browser) {
#if defined(WEBGPU_BACKEND_DAWN)
    _device.tick();
#elif defined(WEBGPU_BACKEND_WGPU)
    _device.poll(false, nullptr);
#endif
}

namespace AxoPlotl
{

Application::Application() :
current_scene_index_(0),
viewport_(this)
{
    auto default_scene = std::make_unique<Scene>(this);
    scenes_.push_back(std::move(default_scene));
}

Application::~Application()
{
    cleanup();
    glfwTerminate();
}

Scene& Application::add_scene(const std::string& _name)
{
    auto new_scene = std::make_unique<Scene>(this);
    new_scene->name = _name;
    new_scene->init();
    scenes_.push_back(std::move(new_scene));
    set_scene(scenes_.size()-1);
    return *scenes_.back();
}

std::optional<int> Application::scene_index(const std::string& _name)
{
    for (uint32_t scene_idx = 0; scene_idx < scenes_.size(); ++scene_idx) {
        if (scenes_.at(scene_idx)->name == _name) {
            return scene_idx;
        }
    }
    return std::nullopt;
}

bool Application::set_scene(int _scene_index)
{
    if (_scene_index < 0 || _scene_index >= scenes_.size()) {return false;}
    if (_scene_index != current_scene_index_) {
        current_scene_index_ = _scene_index;
        requests_.switch_scene_tab = true;
    }
    return true;
}

bool Application::set_scene(const std::string& _name)
{
    auto i = scene_index(_name);
    if (!i.has_value()) {return false;}
    return set_scene(i.value());
}

bool Application::delete_scene(int _scene_index)
{
    if (scenes_.size() <= 1lu || _scene_index >= scenes_.size()) {return false;}
    scenes_[_scene_index]->deleted() = true;
    set_scene((_scene_index>0)? (_scene_index-1) : 0);
    return true;
}

bool Application::delete_scene(const std::string& _name)
{
    auto i = scene_index(_name);
    if (!i.has_value()) {return false;}
    return delete_scene(i.value());
}

void Application::Time::tick()
{
    const float current_time = static_cast<float>(glfwGetTime());

    delta_time_ = current_time - time_of_last_frame_;
    time_of_last_frame_ = current_time;
    delta_time_ = std::min(delta_time_, 0.1f); // Prevent huge time steps after a pause or breakpoint.

    fixed_time_accumulator_ += delta_time_;
    seconds_since_last_tick_ += delta_time_;

    // FPS counter
    if (seconds_since_last_tick_ >= 1.0f) {
        ticks_per_second_ = 1.0f / delta_time_;
        seconds_since_last_tick_ -= 1.0f;
    }

    ++tick_counter_;
}

bool Application::Time::should_update_fixed()
{
    if (fixed_time_accumulator_ >= fixed_delta_time_) {
        fixed_time_accumulator_ -= fixed_delta_time_;
        return true;
    }
    return false;
}

bool Application::init_glfw()
{
    if (window_) {
        glfwDestroyWindow(window_);
    }

    glfwInit();
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    window_ = glfwCreateWindow(640, 480, config_.window_title.c_str(), nullptr, nullptr);

    //-----------
    // Callbacks
    //-----------
    // Handle Resizing
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwSetWindowUserPointer(window_, this);
    glfwSetFramebufferSizeCallback(window_, [](GLFWwindow* window, int width, int height) {
        auto app_ptr = reinterpret_cast<AxoPlotl::Application*>(glfwGetWindowUserPointer(window));
        if (app_ptr) {
            app_ptr->on_window_resize(width, height);
        }
    });

    // Input
    glfwSetCursorPosCallback(window_, mouse_callback);
    glfwSetScrollCallback(window_, scroll_callback);
    glfwSetMouseButtonCallback(window_, [](GLFWwindow*,int,int,int) {trigger_scene_redraw();});
    glfwSetKeyCallback(window_, [](GLFWwindow*,int,int,int,int) {trigger_scene_redraw();});
    glfwSetJoystickCallback(joystick_callback);

    // Drop Callback -> Drag in Files to load them
    glfwSetDropCallback(window_, [](GLFWwindow* window, int count, const char** paths) {

        auto app_ptr = static_cast<AxoPlotl::Application*>(glfwGetWindowUserPointer(window));
        if (!app_ptr) {return;}

        for (int i = 0; i < count; ++i) {
            app_ptr->scene().add_mesh(std::filesystem::path(paths[i]));
        }
    });

    GameController::load_gamepad_mappings();

    int major, minor, revision;
    glfwGetVersion(&major, &minor, &revision);
    std::cout << "GLFW version: " << major << "." << minor << "." << revision << '\n';

    return window_;
}

bool Application::init(Config _cfg)
{
    this->config_ = _cfg;

    // Create Window
    if (state_ != State::UNINITIALIZED) {
        std::cerr << "Calling init() when state is not UNINITIALIZED. Call init() -> run() -> cleanup()" << std::endl;
        return false;
    }
    if (!init_glfw()) {return false;}

    state_ = State::UNINITIALIZED;

    //------------------
    // Render Context
    //------------------
    render_context_.init(window_);

    //-------------------
    // Special Textures
    //-------------------
    wgpu::DepthStencilState depthStencilState = create_default_depth_state();
    viewport_.resize(render_context_.device, render_context_.surface_format, framebuffer_size());

    //----------
    // Gui
    //----------
    if (!init_imgui()) {
        return false;
    }

    //----------
    // Scenes
    //----------
    for (auto& scene : scenes_) {
        scene->init();
    }

    //----------
    // Picker
    //----------
    picker_.init(render_context_.device);
    picking_renderer_.init(render_context_.device, ViewSize{.width=256, .height=256});

    //-----------
    // Cursors
    //-----------
    cursor_ = gui::load_cursor(config_.cursor);

    state_ = State::INITIALIZED;
    std::cout << "AxoPlotlApp initialized." << std::endl;
    return true;
}

void Application::frame_tick()
{
    //------------------
    // Frame Update
    //------------------
    state_ = State::UPDATE_TICK;
    time_.tick();
    Mouse::reduce_deltas();
    glfwPollEvents();
    Mouse::update(window_);
    GameController::update();
    GameController::update_mouse(window(), time_.delta_time_);
    if (!scene().deleted()) {
        scene().update(time_.delta_time_);
        state_ = State::FIXED_UPDATE_TICK;
        while (time_.should_update_fixed()) {
            scene().fixed_update(time_.fixed_delta_time_);
        }
    }

    //------------------
    // Frame Maintenance
    //------------------
    auto frame_cleanup = ScopeExit([&]() noexcept
    {
        // We take a snapshot of deferred calls such
        // that one deferred call can schedule another one
        // without a concurrent modification exception.
        auto deferred = std::exchange(deferred_calls_, {});
        for (auto& fn : deferred) {
            try {fn();}
            catch (const std::exception& e) {
                std::cerr << "Deferred call failed: " << e.what() << '\n';
            } catch (...) {
                std::cerr << "Deferred call failed: unknown exception\n";
            }
        }

        try {
            wgpuPollEvents(render_context_.device, false);
        } catch (...) {
            std::cerr << "GPU polling failed\n";
        }
    });

    if (!should_redraw_scene()) {return;}

    //------------------
    // Acquire Surface
    //------------------
    wgpu::SurfaceTexture surface_texture{};
    render_context_.surface.getCurrentTexture(&surface_texture);
    if (surface_texture.status != wgpu::SurfaceGetCurrentTextureStatus::SuccessOptimal)
    {
        // No rendering this frame, Frame maintenance still runs through ScopeExit.
        return;
    }

    //------------------
    // Surface Texture Cleanup
    //------------------
// #ifndef WEBGPU_BACKEND_WGPU
    auto surface_texture_cleanup = ScopeExit([&]() noexcept {
        if (surface_texture.texture) {
            wgpuTextureRelease(surface_texture.texture);
            surface_texture.texture = nullptr;
        }
    });
// #endif

    //------------------
    // Build UI
    //------------------
    state_ = State::DRAW_UI_TICK;
    draw_editor_ui();

    //------------------
    // Surface View
    //------------------
    wgpu::TextureViewDescriptor view_desc{};

    view_desc.format = render_context_.surface_format;
    view_desc.dimension = wgpu::TextureViewDimension::_2D;
    view_desc.baseMipLevel = 0;
    view_desc.mipLevelCount = 1;
    view_desc.baseArrayLayer = 0;
    view_desc.arrayLayerCount = 1;
    view_desc.aspect = wgpu::TextureAspect::All;

    auto target_view =
        static_cast<wgpu::TextureView>(
            wgpuTextureCreateView(
                surface_texture.texture,
                &view_desc
                )
            );

    auto target_view_cleanup = ScopeExit([&]() noexcept {
        save_release(target_view);
    });

    //------------------
    // Command Encoder
    //------------------
    auto encoder = render_context_.device.createCommandEncoder();

    auto encoder_cleanup = ScopeExit([&]() noexcept {
        save_release(encoder);
    });

    //------------------
    // Render Scene
    //------------------
    if (viewport_.visible() && viewport_.valid())
    {
        state_ = State::RENDER_SCENE_TICK;

        render_scene(
            encoder,
            viewport_
            );

        //------------------
        // Click to Pick
        //------------------
        const auto just_released = Mouse::get_button_just_released();
        const auto just_pressed = Mouse::get_button_just_pressed();
        const auto down = Mouse::get_button_down();
        if (!popup_open_ && viewport().hovered())
        {
            const auto pos = viewport().mouse_to_local();

            if (pos.has_value())
            {
                auto res = picker_.request_pixel(
                    viewport(),
                    scene().camera(),
                    pos->x,
                    pos->y
                );
                if (res.success && picker_.pixel().entity.object_id < UINT32_MAX) {
                    mouse_world_position_ = picker_.pixel().position;
                    if (auto obj = scene().get_object(picker_.pixel().entity.object_id)) {
                        if (just_pressed.has_value()) {
                            obj->on_mouse_just_pressed(res.pixel, just_pressed.value());
                        } else if (down.has_value()) {
                            obj->on_mouse_down(res.pixel, down.value());
                        } else if (just_released.has_value()) {
                            obj->on_mouse_just_released(res.pixel, just_released.value());
                        }
                    }
                }
            }
        }

        // Compute the current mouse world position if NOT on an object
        if (picker_.pixel().entity.object_id == UINT32_MAX) {
            const auto& p = scene().camera().mouse_plane_intersection(
                viewport_.size(),
                {Mouse::position()[0],Mouse::position()[1]},
                picker_.valid_pixel().position);
            if (p.has_value()) {
                mouse_world_position_ = *p;
            }
        }

        //------------------
        // Picking Debug
        //------------------
        picking_renderer_.render(
            encoder,
            viewport_.picking_view()
            );
    }

    //------------------
    // Render GUI
    //------------------
    render_gui(
            encoder,
            target_view
            );

    //------------------
    // Submit
    //------------------
    auto cmd_buffer = encoder.finish();

    auto cmd_buffer_cleanup = ScopeExit([&]() noexcept {
        save_release(cmd_buffer);
    });

    render_context_.queue.submit(
        1,
        &cmd_buffer
        );

    //------------------
    // Present
    //------------------
    render_context_.surface.present();

    //------------------
    // Remove marked scenes
    //------------------
    call_deferred([this]() {
        scenes_.erase(
            std::remove_if(scenes_.begin(), scenes_.end(), [&](const std::unique_ptr<Scene>& _scene) {
                return _scene->deleted();
            }), scenes_.end());
    });
}

void Application::run(const std::optional<unsigned long long> _num_ticks)
{
    if (state_ != State::INITIALIZED && state_ != State::FINISHED_RUN_OK) {
        std::cerr << "Calling run() when state is not INITIALIZED or FINISHED_RUN_OK. Call init() -> run() -> cleanup()" << std::endl;
        return;
    }

    int status = 0;
    auto n_ticks = _num_ticks;
    glfwSetWindowShouldClose(window(), GLFW_FALSE); // reopen window
    if (n_ticks.has_value()) {
        *n_ticks = std::max(*n_ticks, 1llu);
    }
    while (!glfwWindowShouldClose(window()) && (!n_ticks.has_value() || (--(*n_ticks) > 0llu))) {
        try {
            frame_tick();
        } catch (const std::exception& _e) {
            std::cerr << "AxoPlotl - FATAL ERROR: " << _e.what() << std::endl;
            state_ = State::FINISHED_RUN_ERROR;
            return;
        }
    }
    state_ = State::FINISHED_RUN_OK;
}

void Application::on_window_resize(float width, float height)
{
    if (width <= 0|| height <= 0) {return;} // window minimized

    //const auto fb_size = framebuffer_size();
    render_context_.configure_surface(width, height);

    wgpuPollEvents(render_context_.device, true);

    trigger_scene_redraw();
}

void Application::cleanup()
{
    if (state_ != State::INITIALIZED &&
        state_ != State::FINISHED_RUN_OK &&
        state_ != State::FINISHED_RUN_ERROR)
    {
        return;
    }

    ImGui_ImplGlfw_Shutdown();
    ImGui_ImplWGPU_Shutdown();
    ImGui::DestroyContext();

    for (auto& scene : scenes_) {
        scene->cleanup();
    }

    viewport_.cleanup();
    render_context_.cleanup();

    if (window_) {
        glfwDestroyWindow(window_);
        window_ = nullptr;
    }

    std::cout << "AxoPlotlApp cleared." << std::endl;

    state_ = State::CLEARED;
}

bool Application::init_imgui()
{
    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOther(window_, true);
    wgpu::SurfaceCapabilities surf_caps = render_context_.get_surface_capabilities();

    // new imgui init
    ImGui_ImplWGPU_InitInfo imgui_init_info{};
    imgui_init_info.Device = render_context_.device;
    imgui_init_info.NumFramesInFlight = 3;
    imgui_init_info.RenderTargetFormat = surf_caps.formats[0];
    //imgui_init_info.RenderTargetFormat = wgpu::TextureFormat::BGRA8Unorm;
    // imgui_init_info.DepthStencilFormat = depth_texture_format_;
    imgui_init_info.DepthStencilFormat = WGPUTextureFormat_Undefined;
    imgui_init_info.PipelineMultisampleState.count = 1;
    if (!ImGui_ImplWGPU_Init(&imgui_init_info)) {
        std::cerr << "Failed to initialize ImGui WebGPU backend\n";
        return false;
    }
    surf_caps.freeMembers();

    // This is with the older imgui version from Learn WebGPU
    //ImGui_ImplWGPU_Init(device_, 3, surf_caps.formats[0], depthTextureFormat);

    // Font
    gui::load_fonts(config_.font, config_.icon_font);

    return true;
}

void Application::draw_viewport_ui()
{
    viewport_.draw_ui(render_context_.device, render_context_.surface_format);
    scene().draw_viewport_ui();
    if (cursor_) {glfwSetCursor(window(), cursor_);}
}

void Application::draw_main_menu_bar_ui()
{
    //--------------------
    // Top Menu Bar
    //--------------------
    ImGui::SetNextWindowPos(ImVec2(-100,-100));
    ImGui::SetNextWindowSize(ImVec2(0,0));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration |
                             ImGuiWindowFlags_NoSavedSettings |
                             ImGuiWindowFlags_NoInputs |
                             ImGuiWindowFlags_MenuBar;
    ImGui::Begin("MenuBar", nullptr, flags);
    //ImGui::SetWindowFontScale(font_scale_);

    //ImGui::Text("Render Settings");
    //ImGui::ColorEdit3("Background", clear_color_);
    if (ImGui::BeginMainMenuBar())
    {
        // AxoPlotl Menu
        if (ImGui::BeginMenu("AxoPlotl"))
        {
            if (ImGui::BeginMenu("Settings")) {
                if (GameController::connected() && ImGui::BeginMenu("Controller")) {
                    GameController::draw_settings_ui();
                    ImGui::EndMenu();
                }
                ImGui::EndMenu();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Close Application", "Alt+F4")) {
                glfwSetWindowShouldClose(window_, GLFW_TRUE);
            }
            ImGui::EndMenu();
        }

        // File menu
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("Load Scene", "Ctrl+O")) {
                IGFD::FileDialogConfig config;
                config.path = "..";
                ImGuiFileDialog::Instance()->openDialog(
                    "LoadSceneDialogKey", "Choose File",
                    "(*.json){.json}",
                    config);
            }
            if (ImGui::MenuItem("Save Scene", "Ctrl+S")) {
                IGFD::FileDialogConfig config;
                config.path = "..";
                ImGuiFileDialog::Instance()->openDialog(
                    "SaveSceneDialogKey", "Choose File",
                    "(*.json){.json}",
                    config);
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Appearance"))
        {
            if (ImGui::BeginMenu("Layout")) {
                ImGui::Checkbox("Enable Inspector", &config_.inspector_enabled);
                requests_.reset_layout |= ImGui::Button("Reset Layout");
                ImGui::EndMenu(); //!Inspector Settings
            }

            if (ImGui::BeginMenu("Theme")) {
                if (ImGui::MenuItem("Dark")) {gui::apply_theme(gui::Theme::Dark);}
                if (ImGui::MenuItem("Light")) {gui::apply_theme(gui::Theme::Light);}
                if (ImGui::MenuItem("Classic")) {gui::apply_theme(gui::Theme::Classic);}
                if (ImGui::MenuItem("Modern Dark")) {gui::apply_theme(gui::Theme::ModernDark);}
                if (ImGui::MenuItem("Modern Light")) {gui::apply_theme(gui::Theme::ModernLight);}

                ImGui::EndMenu(); //!Theme Settings
            }

            ImGui::EndMenu(); // !Settings
        }
        ImGui::EndMainMenuBar();
    }

    // Load Scene File Dialog
    if (ImGuiFileDialog::Instance()->display("LoadSceneDialogKey")) {
        if (ImGuiFileDialog::Instance()->isOk()) {
            std::filesystem::path filepath = ImGuiFileDialog::Instance()->getFilePathName();
            scene().load_from_file(filepath);
        }
        ImGuiFileDialog::Instance()->close();
    }

    // Save Scene File Dialog
    if (ImGuiFileDialog::Instance()->display("SaveSceneDialogKey")) {
        if (ImGuiFileDialog::Instance()->isOk()) {
            std::filesystem::path filepath = ImGuiFileDialog::Instance()->getFilePathName();
            scene().save_to_file(filepath);
        }
        ImGuiFileDialog::Instance()->close();
    }

    ImGui::End(); //!MenuBar
}

void Application::draw_inspector_ui()
{
    if (!config_.inspector_enabled) {return;}

    if (!ImGui::Begin("Inspector")) {
        ImGui::End();
        return;
    }

    config_.inspector_callback(this);

    ImGui::End();
}

void Application::build_default_layout(ImGuiID dockspace_id)
{
    ImGuiViewport* viewport = ImGui::GetMainViewport();

    // Remove the existing layout.
    ImGui::DockBuilderRemoveNode(dockspace_id);

    // Create a new dockspace.
    ImGui::DockBuilderAddNode(
        dockspace_id,
        ImGuiDockNodeFlags_DockSpace
        );

    ImGui::DockBuilderSetNodeSize(
        dockspace_id,
        viewport->WorkSize
        );

    // Inspector on the right (25%).
    ImGuiID inspector_id;
    ImGuiID viewport_id;

    ImGui::DockBuilderSplitNode(
        dockspace_id,
        ImGuiDir_Right,
        0.25f,
        &inspector_id,
        &viewport_id
        );

    // Dock the windows.
    ImGui::DockBuilderDockWindow("Inspector", inspector_id);
    ImGui::DockBuilderDockWindow("Viewport", viewport_id);

    // Hide Tab Bar (with node title) as Default
    ImGui::DockBuilderGetNode(inspector_id)->LocalFlags |=
        ImGuiDockNodeFlags_HiddenTabBar;
    ImGui::DockBuilderGetNode(viewport_id)->LocalFlags |=
        ImGuiDockNodeFlags_HiddenTabBar;

    ImGui::DockBuilderFinish(dockspace_id);
}

void Application::draw_editor_ui()
{
    ImGui_ImplWGPU_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    draw_main_menu_bar_ui();

    ImGuiID dockspace_id = ImHashStr("AxoPlotlDockSpace");

    ImGui::DockSpaceOverViewport(
        dockspace_id,
        ImGui::GetMainViewport()
        );

    // Rebuild the layout when requested.
    if (requests_.reset_layout) {
        config_.inspector_enabled = true;
        build_default_layout(dockspace_id);
        requests_.reset_layout = false;
    }

    draw_viewport_ui();
    
    draw_inspector_ui();

    popup_open_ = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId);

    ImGui::Render();
}

void Application::render_gui(
    wgpu::CommandEncoder& encoder,
    wgpu::TextureView& target_view)
{
    wgpu::RenderPassColorAttachment attachment{};

    attachment.view = target_view;
    attachment.loadOp = wgpu::LoadOp::Clear;
    attachment.storeOp = wgpu::StoreOp::Store;
    attachment.clearValue = {
        scene().settings.clear_color[0],
        scene().settings.clear_color[1],
        scene().settings.clear_color[2],
        1.0f
    };

    wgpu::RenderPassDescriptor desc{};
    desc.colorAttachmentCount = 1;
    desc.colorAttachments = &attachment;

    auto pass = encoder.beginRenderPass(desc);

    ImGui_ImplWGPU_RenderDrawData(
        ImGui::GetDrawData(),
        pass
        );

    pass.end();
    save_release(pass);
}

void Application::render_scene(wgpu::CommandEncoder& encoder, Viewport& _viewport)
{
    wgpu::RenderPassColorAttachment attachments[2]{};

    attachments[0].view = _viewport.color_view();
    attachments[0].loadOp = wgpu::LoadOp::Clear;
    attachments[0].storeOp = wgpu::StoreOp::Store;
    attachments[0].clearValue = {
        scene().settings.clear_color[0],
        scene().settings.clear_color[1],
        scene().settings.clear_color[2],
        1.0f};

    attachments[1].view = _viewport.picking_view();
    attachments[1].loadOp = wgpu::LoadOp::Clear;
    attachments[1].storeOp = wgpu::StoreOp::Store;
    attachments[1].clearValue = {
        0xFFFFFFFF,
        0xFFFFFFFF,
        0xFFFFFFFF,
        0xFFFFFFFF
    };

    wgpu::RenderPassDepthStencilAttachment depth{};
    depth.view = _viewport.depth_view();
    depth.depthClearValue = 1.0f;
    depth.depthLoadOp = wgpu::LoadOp::Clear;
    depth.depthStoreOp = wgpu::StoreOp::Discard;
    depth.depthReadOnly = false;
    depth.stencilClearValue = 0;
    depth.stencilReadOnly = true;

// Match the stencil operations to your existing depth format.
#ifdef WEBGPU_BACKEND_DAWN
    depth.stencilLoadOp = wgpu::LoadOp::Undefined;
    depth.stencilStoreOp = wgpu::StoreOp::Undefined;
#endif

    wgpu::RenderPassDescriptor desc{};
    desc.colorAttachmentCount = 2;
    desc.colorAttachments = attachments;
    desc.depthStencilAttachment = &depth;

    auto pass = encoder.beginRenderPass(desc);

    pass.setViewport(
        0, 0,
        _viewport.size().width, _viewport.size().height,
        0, 1
        );

    pass.setScissorRect(0, 0, _viewport.size().width, _viewport.size().height);

    scene().render(pass, _viewport.size(), viewport().hovered());

    pass.end();
    save_release(pass);
}

bool Application::save_viewport_screenshot(
    const std::filesystem::path& _path,
    const ViewSize _size,
    bool _transparent_background)
{
    assert(render_context_.surface_format == viewport_.color_texture().getFormat());
    wgpu::CommandEncoder encoder = render_context_.device.createCommandEncoder();
    const auto prev_scene_size = viewport().size();
    const auto prev_pick_size = picking_renderer_.size();
    const auto prev_scene_settings = scene().settings;

    // Resize to desired size
    if (_transparent_background) {
        picking_renderer_.resize(_size);
        picking_renderer_.mode() = PickingTextureVis::Mode::ObjectID;
    }
    viewport_.resize(render_context_.device, render_context_.surface_format, _size);

    // Render
    scene().settings.show_orbit_target_cross = false;
    scene().settings.show_axis_cross = false;
    render_scene(encoder, viewport_);
    if (_transparent_background) {
        picking_renderer_.render(encoder, viewport_.picking_view());
    }
    scene().settings = prev_scene_settings;

    wgpu::CommandBuffer cb = encoder.finish();
    render_context_.queue.submit(1, &cb);
    save_release(cb, encoder);

    // Save Texture
    std::optional<wgpu::Texture> mask_texture = std::nullopt;
    if (_transparent_background) {mask_texture = picking_renderer_.texture();}
    bool res = save_texture_to_file(_path, render_context_.device,
        viewport_.color_texture(), _size.width, _size.height,
        mask_texture
    );

    // Reset Size
    viewport_.resize(render_context_.device, render_context_.surface_format, prev_scene_size);
    if (_transparent_background) {
        picking_renderer_.resize(prev_pick_size);
    }
    return res;
}

}
