#pragma once

#include <webgpu/webgpu.hpp>
#include <AxoPlotl/typedefs/glm.hpp>
#include <string>
#include <vector>
#include <arm_neon.h>
#include <nlohmann/json.hpp>

namespace AxoPlotl::internal
{

class ColorMap
{
public:
    using f16 = float16_t;
    using f16x3 = glm::vec<3,f16>;

private:
    std::vector<f16x3> colors_ = {};

    std::vector<f16x3> custom_colors_ = {};

public:

    ColorMap() {}

    ~ColorMap() {
        cleanup();
    }

    f16x3 sample_color(float _t) const;

    uint32_t sample_color_packed(float _t) const;

    void create(wgpu::Device _device);

    void cleanup() {
        if (texture_) {
            texture_.destroy();
            texture_.release();
            view_.release();
            sampler_.release();
            sampler_ = nullptr;
            texture_ = nullptr;
            view_ = nullptr;
        }
    }

    void set_gradient(const std::vector<f16x3>& _colors);

    void set_gradient(const f16x3& _a, const f16x3& _b);

    void set_single_color(const f16x3& _color);

    void set_viridis();

    void set_magma();

    void set_plasma();

    void set_rd_bu();

    void set_coolwarm();

    void set_rainbow();

    void set_redgreenblue();

    void update(const std::vector<f16>& _data);

    void reverse();

    std::string name_ = "";

    wgpu::Texture texture_;
    wgpu::TextureView view_;
    wgpu::Sampler sampler_;
    wgpu::Device device_;

    void draw_menu_ui();
};

}
