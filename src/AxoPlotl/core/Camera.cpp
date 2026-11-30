#include "Camera.hpp"
#include "AxoPlotl/gui/widgets/input_slider.hpp"
#include "AxoPlotl/input/Mouse.hpp"
#include "imgui.h"
#include <AxoPlotl/AxoPlotl.hpp>

namespace AxoPlotl::internal
{

Mat4x4 Camera::get_view_matrix() const {
    return glm::lookAtRH(eye_position_, orbit_target_, orientation_ * UP);
}

Mat4x4 Camera::get_perspective_projection_matrix(const ViewSize &_viewport_size) const {
    float width_over_height = _viewport_size.aspect_ratio();
    return glm::perspectiveRH_ZO(fov_, width_over_height, near_plane_, far_plane_);
}

Mat4x4 Camera::get_orthographic_projection_matrix(const ViewSize& _viewport_size) const
{
    const float width_over_height = _viewport_size.aspect_ratio();
    const float distance = glm::length(eye_position_ - orbit_target_);
    const float half_height = distance * std::tan(fov_ * 0.5f);
    const float half_width = half_height * width_over_height;

    // We need to use orthoRH_ZO (zero to one)
    // as that is the webgpu clipping space (compared to OpenGL -1 to 1)
    return glm::orthoRH_ZO(
        -half_width,
        half_width,
        -half_height,
        half_height,
        near_plane_,
        far_plane_
    );
}

Mat4x4 Camera::get_projection_matrix(const ViewSize& _viewport_size) const {
    return use_ortho_? get_orthographic_projection_matrix(_viewport_size)
                      : get_perspective_projection_matrix(_viewport_size);
}

void Camera::process_input(float _dt)
{
    if (locked_) {return;}

    float orbit_distance = glm::length(orbit_target_ - eye_position_);

    // Zoom
    float scroll = Mouse::SCROLL_DELTA[1] * _dt;
    if (scroll) {
        scroll *= sensitivity_;
        orbit_distance = glm::clamp(orbit_distance * (1.0f-scroll), near_plane_, far_plane_);
    }

    // Pan
    if (Mouse::LEFT_PRESSED)
    {
        float dx = Mouse::POSITION_DELTA[0] * sensitivity_ * _dt;
        float dy = Mouse::POSITION_DELTA[1] * sensitivity_ * _dt;

        if (std::abs(dx) > 1e-6 || std::abs(dy) > 1e-6)
        {
            const bool shift_down = ImGui::IsKeyDown(ImGuiKey_LeftShift) ||
                            ImGui::IsKeyDown(ImGuiKey_RightShift);

            if (shift_down) {
                // Shift Move orbit target
                float pan_speed = pan_speed_ * orbit_distance * std::tan(fov_ * 0.5f) * _dt;

                orbit_target_ -= (orientation_ * RIGHT) * dx * pan_speed;
                orbit_target_ += (orientation_ * UP) * dy * pan_speed;
            }
            else {
                // Orbit
                Quat rot_pitch = glm::angleAxis(dy, RIGHT);
                Quat rot_yaw = glm::angleAxis(-dx, UP);
                orientation_ = glm::normalize(orientation_ * rot_yaw * rot_pitch);
            }
            trigger_scene_redraw();
        }
    }

    eye_position_ = orbit_target_ + orientation_ * (-FORWARD * orbit_distance);
}

void Camera::update(float _dt)
{
    float orbit_distance = glm::length(orbit_target_ - eye_position_);
    eye_position_ = orbit_target_ +
        orientation_ * (-FORWARD * orbit_distance);
}

void Camera::zoom_to_box(const Vec3 &min, const Vec3 &max, const float _padding)
{
    float required_distance = 0.001f;
    orbit_target_ = (min + max) * 0.5f;

    float aspect_ratio = 1; // todo - use actual ratio
    float half_fov_y = fov_ * 0.5f;
    float half_fov_x = std::atan(std::tan(half_fov_y) * aspect_ratio);

    for (int x = 0; x < 2; ++x) {
        for (int y = 0; y < 2; ++y) {
            for (int z = 0; z < 2; ++z)
            {
                Vec3 corner(
                    x? max.x : min.x,
                    y? max.y : min.y,
                    z? max.z : min.z
                );

                Vec3 local = glm::inverse(orientation_) *
                    (corner - orbit_target_);

                float required_x = std::abs(local.x) / std::tan(half_fov_x) + local.z;
                float required_y = std::abs(local.y) / std::tan(half_fov_y) + local.z;

                required_distance = std::max(
                    required_distance,
                    std::max(required_x, required_y)
                );
            }
        }
    }

    required_distance *= (1.0f + _padding);

    eye_position_ = orbit_target_ +
        orientation_ * (-FORWARD * required_distance);
}

bool Camera::draw_settings_ui()
{
    bool changed = false;

    if (ImGui::Button(ICON_FA_ROTATE)) {
        set_default();
        changed = true;
    }
    ImGui::SetItemTooltip("Reset");
    ImGui::SameLine();
    ImGui::Checkbox(ICON_FA_LOCK, &locked_);
    ImGui::SetItemTooltip("Lock");
    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_COMPASS)) {
        orient_up(UP);
    }
    ImGui::SetItemTooltip("Orient to World Up");

    changed |= ImGui::Checkbox("Orthographic", &use_ortho_);

    changed |= gui::InputSlider(
        "Sensitivity", &sensitivity_,
        gui::InputSliderOptions{.step=0.05f, .min=0.06f, .max=4.0f});

    changed |= gui::InputSlider(
        "Pan Speed", &pan_speed_,
        gui::InputSliderOptions{.step=5.0f, .min=30.0f, .max=300.0f});

    changed |= gui::InputSlider3(
        "Orbit Center", &orbit_target_[0]);

    if (ImGui::InputFloat4("Orientation (xyzw)", &orientation_[0])) {
        orientation_ = glm::normalize(orientation_);
        changed = true;
    }

    changed |= gui::InputSlider(
        "FOV", &fov_,
        gui::InputSliderOptions{.step=M_PI/100.0f, .min=0.1*M_PI, .max=0.9*M_PI});

    if (ImGui::InputFloat2("Near/Far Plane", &near_plane_)) {
        near_plane_ = std::clamp<float>(near_plane_, 1.f/256.0f, 1.f/16.0f);
        far_plane_ = std::clamp<float>(far_plane_, (1<<6), (1<<12));
        changed = true;
    }

    return changed;
}

void Camera::orient_up(const Vec3& _up)
{
    Vec3 forward = glm::normalize(orbit_target_ - eye_position_);
    orientation_ = glm::quatLookAtRH(forward, glm::normalize(_up));
}

}
