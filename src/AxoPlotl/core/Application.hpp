#pragma once

#include <AxoPlotl/core/Scene.hpp>
#include <AxoPlotl/core/Viewport.hpp>
#include "AxoPlotl/core/picking.hpp"
#include "AxoPlotl/rendering/PickingTextureVis.hpp"
#include <webgpu/webgpu.hpp>
#include <AxoPlotl/rendering/RenderContext.hpp>
#include <AxoPlotl/Config.hpp>
#include <AxoPlotl/utils/ViewSize.hpp>

#include <GLFW/glfw3.h>
#include <glfw3webgpu.h>

namespace AxoPlotl
{

class Application
{
public:
    enum class State {
        UNINITIALIZED,
        INITIALIZED,
        RENDER_SCENE_TICK,
        DRAW_UI_TICK,
        UPDATE_TICK,
        FIXED_UPDATE_TICK,
        FINISHED_RUN_OK,
        FINISHED_RUN_ERROR,
        CLEARED
    };

private:
    State state_ = State::UNINITIALIZED;

    struct Time {
        unsigned long long tick_counter_ = 0;
        float delta_time_ = 0;
        float ticks_per_second_ = 0;
        float seconds_since_last_tick_ = 0;
        float time_of_last_frame_ = 0;
        float fixed_delta_time_ = 1.0f / 60.0f; // target 60 fps for logic
        float fixed_time_accumulator_ = 0.0f;
        void tick();
        bool should_update_fixed();
    } time_;

    struct Requests {
        bool reset_layout = false;
        bool switch_scene_tab = false;
    } requests_;

    Config config_;

    GLFWcursor* cursor_ = nullptr;

    RenderContext render_context_;

    PickingTextureVis picking_renderer_;

    Picker picker_;
    Vec3 mouse_world_position_;

    // Processed at the end of a frame and then removed
    std::vector<std::function<void()>> deferred_calls_;

    GLFWwindow* window_;
    Viewport viewport_;
    bool popup_open_ = false;

    std::vector<std::unique_ptr<Scene>> scenes_;
    uint32_t current_scene_index_ = 0;

public:
    Application();

    ~Application();

    State state() const {return state_;}

    // init everything and return true if it went all right
    bool init(Config _cfg = Config());

    void run(const std::optional<unsigned long long> _num_ticks = std::nullopt);

    void cleanup();

    void on_window_resize(float width, float height);

    Scene* scene(int _index) {
        if (_index >= 0 && _index < scenes_.size()) {
            return scenes_[_index]->deleted_? nullptr : scenes_[_index].get();
        }
        return nullptr;
    }

    Scene& scene() {return *scenes_.at(current_scene_index_);}

    Scene& add_scene(const std::string& _name = "New Scene");

    std::optional<int> scene_index(const std::string& _name);

    bool set_scene(int _scene_index);

    bool set_scene(const std::string& _name);

    bool delete_scene(int _scene_index);

    bool delete_scene(const std::string& _name);

    const int selected_scene_index() const {return current_scene_index_;}

    constexpr bool has_scene() const {
        return current_scene_index_ < scenes_.size();
    }

    constexpr size_t num_scenes() const {
        return scenes_.size();
    }

    GLFWwindow* window() {return window_;}

    ViewSize framebuffer_size() const {
        int fbWidth, fbHeight;
        glfwGetFramebufferSize(window_, &fbWidth, &fbHeight);
        return ViewSize{
            .width = static_cast<uint32_t>(fbWidth),
            .height = static_cast<uint32_t>(fbHeight)
        };
    }

    const RenderContext& render_context() const {return render_context_;}

    const Viewport& viewport() const {return viewport_;}
    Viewport& viewport() {return viewport_;}

    bool save_viewport_screenshot(const std::filesystem::path& _path, const ViewSize _size, bool _transparent_background = false);

    void call_deferred(std::function<void()> _f) {
        deferred_calls_.push_back(_f);
    }

    void set_inspector_callback(InspectorCallback _callback) {
        this->config_.inspector_callback = _callback;
    }

    const Config& config() const {
        return config_;
    }

    constexpr float ticks_per_second() const {
        return time_.ticks_per_second_;
    }

    constexpr float fixed_ticks_per_second() const {
        return 1.0f/time_.fixed_delta_time_;
    }

    void render_picking_texture_ui() {
        picking_renderer_.resize(viewport_.size());
        picking_renderer_.draw_ui();
    }

    const Picker::Pixel& picked_pixel() const {
        return picker_.pixel();
    }

    const Vec3& mouse_world_position() const {return mouse_world_position_;}

private:
    // Draw a frame and handle events
    void frame_tick();

    bool init_glfw();

    bool init_imgui();

    void draw_viewport_ui();

    void draw_inspector_ui();

    void draw_main_menu_bar_ui();

    // Calls the individual ui functions (Viewport/Scenes Tab/Inspector/...)
    void draw_editor_ui();

    void render_scene(
        wgpu::CommandEncoder& _encoder,
        Viewport& _viewport);

    void render_gui(wgpu::CommandEncoder& _encoder,
                    wgpu::TextureView& _target_view);

    void build_default_layout(ImGuiID dockspace_id);
};

}
