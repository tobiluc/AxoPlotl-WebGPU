#include "Camera.hpp"
#include "AxoPlotl/gui/widgets/input_slider.hpp"
#include "AxoPlotl/input/Mouse.hpp"
#include "imgui.h"
#include <AxoPlotl/AxoPlotl.hpp>

namespace AxoPlotl::internal
{

Camera::Camera()
{
    set_default_controls();
}

void Camera::set_default_controls()
{
    input_callback_ = [&]() -> Input
    {
        const float dx = Mouse::position_delta()[0];
        const float dy = Mouse::position_delta()[1];
        if (std::abs(dx)>1e-6 || std::abs(dy)>1e-6) {
            if (Mouse::is_button_down(Mouse::Button::LEFT)) {
                if (ImGui::IsKeyDown(ImGuiKey_LeftShift) ||  ImGui::IsKeyDown(ImGuiKey_RightShift)) {
                    return Input{.state=Input::State::TRANSLATE, .value=Input::Value{.translate_delta={dx,dy}}};
                } else {
                    return Input{.state=Input::State::ORBIT, .value=Input::Value{.orbit_delta={dx,dy}}};
                }
            }
        }
        const float zoom = Mouse::scroll()[1];
        if (std::abs(zoom)>1e-6) {
            return Input{.state=Input::State::ZOOM, .value=Input::Value{.zoom=zoom}};
        }
        return Input{.state=Input::State::NONE};
    };
}

void Camera::set_blender_controls()
{
    input_callback_ = [&]() -> Input
    {
        if (ImGui::IsKeyDown(ImGuiKey_LeftSuper) || ImGui::IsKeyDown(ImGuiKey_RightSuper)
    || ImGui::IsKeyDown(ImGuiKey_LeftCtrl) || ImGui::IsKeyDown(ImGuiKey_RightCtrl)) {
            const float zoom = Mouse::scroll()[1];
            if (std::abs(zoom)>1e-6) {
                return Input{.state=Input::State::ZOOM, .value=Input::Value{.zoom=zoom}};
            }
        }
        const float dx =  Mouse::scroll()[0];
        const float dy = -Mouse::scroll()[1];
        if (std::abs(dx)>1e-6 || std::abs(dy)>1e-6) {
            if (ImGui::IsKeyDown(ImGuiKey_LeftShift) || ImGui::IsKeyDown(ImGuiKey_RightShift)) {
                return Input{.state=Input::State::TRANSLATE, .value=Input::Value{.translate_delta={dx,dy}}};
            } else {
                return Input{.state=Input::State::ORBIT, .value=Input::Value{.orbit_delta={dx,dy}}};
            }
        }
        return Input{.state=Input::State::NONE};
    };
}

Vec3 Camera::eye_position() const
{
    return orbit_center_ + orientation_ * (-FORWARD * orbit_distance_);
}

Mat4x4 Camera::get_view_matrix() const {
    return glm::lookAtRH(eye_position(), orbit_center_, orientation_ * UP);
}

Mat4x4 Camera::get_perspective_projection_matrix(const ViewSize &_viewport_size) const {
    float width_over_height = _viewport_size.aspect_ratio();
    return glm::perspectiveRH_ZO(fov_, width_over_height, near_plane_, far_plane_);
}

Mat4x4 Camera::get_orthographic_projection_matrix(const ViewSize& _viewport_size) const
{
    const float width_over_height = _viewport_size.aspect_ratio();
    const float half_height = use_ortho_fixed_size_? fixed_ortho_half_height_ : (orbit_distance_ * std::tan(fov_ * 0.5f));
    const float half_width = use_ortho_fixed_size_? fixed_ortho_half_width_ : (half_height * width_over_height);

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

    const auto input = input_callback_();

    if (input.state == Input::State::ORBIT)
    {
        // Orbit
        Quat rot_pitch = glm::angleAxis(input.value.orbit_delta[1]*orbit_sensitivity_, RIGHT);
        Quat rot_yaw = glm::angleAxis(-input.value.orbit_delta[0]*orbit_sensitivity_, UP);
        t_orientation_ = glm::normalize(t_orientation_ * rot_yaw * rot_pitch);
    }
    else if (input.state == Input::State::ZOOM)
    {
        // Zoom
        float zoom_factor = std::exp(-input.value.zoom * zoom_sensitivity_);
        t_orbit_distance_ = glm::clamp(
            t_orbit_distance_ * zoom_factor,
            near_plane_,
            far_plane_
        );
    }
    else if (input.state == Input::State::TRANSLATE)
    {
        // Translate
        float pan_speed = pan_speed_ * t_orbit_distance_ * std::tan(fov_ * 0.5f);
        t_orbit_center_ -= (t_orientation_ * RIGHT) * input.value.orbit_delta[0] * pan_speed;
        t_orbit_center_ += (t_orientation_ * UP) * input.value.orbit_delta[1] * pan_speed;
    }
}

void Camera::fixed_update(float _dt)
{
    const float alpha = 1.0f - std::exp(-(1.0f/smoothness_) * _dt);

    // Smooth interpolation
    orbit_distance_ = glm::mix(orbit_distance_, t_orbit_distance_, alpha);
    orbit_center_ = glm::mix(orbit_center_, t_orbit_center_, alpha);
    orientation_ = glm::normalize(glm::slerp(orientation_, t_orientation_, alpha)); // spherical interpolation

    if (std::abs(t_orbit_distance_ - orbit_distance_) > 1e-4f ||
        glm::length(t_orbit_center_ - orbit_center_) > 1e-4f ||
        glm::abs(glm::dot(t_orientation_, orientation_)) < 0.999999f)
    {
        trigger_scene_redraw();
    }
}

void Camera::zoom_to_box(const Vec3 &min, const Vec3 &max, const float _padding)
{
    t_orbit_distance_ = near_plane_;
    t_orbit_center_ = (min + max) * 0.5f;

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

                Vec3 local = glm::inverse(t_orientation_) * (corner - t_orbit_center_);

                float required_x = std::abs(local.x) / std::tan(half_fov_x) + local.z;
                float required_y = std::abs(local.y) / std::tan(half_fov_y) + local.z;

                t_orbit_distance_ = std::max(
                    t_orbit_distance_,
                    std::max(required_x, required_y)
                );
            }
        }
    }

    t_orbit_distance_ *= (1.0f + _padding);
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

    // Choose Controls
    static const char* ctrls[]{"Default", "Blender"};
    int ctrl = static_cast<int>(controls_);
    if (ImGui::Combo("Controls", &ctrl, ctrls, 2)) {
        controls_ = static_cast<Controls>(ctrl);
        switch (controls_) {
        case DEFAULT: set_default_controls(); break;
        case BLENDER: set_blender_controls(); break;
        default: break;
        }
    }

    changed |= gui::InputSlider(
        "Smoothness", &smoothness_,
        gui::InputSliderOptions{.step=0.1f, .min=0.01f, .max=2.0f});

    changed |= gui::InputSlider(
        "Orbit Sensitivity", &orbit_sensitivity_,
        gui::InputSliderOptions{.step=0.001f, .min=0.01f, .max=0.2f});
    
    changed |= gui::InputSlider(
        "Zoom Sensitivity", &zoom_sensitivity_,
        gui::InputSliderOptions{.step=0.001f, .min=0.01f, .max=0.2f});

    changed |= gui::InputSlider(
        "Pan Speed", &pan_speed_,
        gui::InputSliderOptions{.step=0.001f, .min=0.01f, .max=0.2f});

    changed |= gui::InputSlider3(
        "Orbit Center", &t_orbit_center_[0]);

    changed |= gui::InputSlider(
        "Orbit Distance", &t_orbit_distance_,
        gui::InputSliderOptions{.step=1.0f, .min=near_plane_, .max=far_plane_});

    if (ImGui::InputFloat4("Orientation (xyzw)", &t_orientation_[0])) {
        t_orientation_ = glm::normalize(t_orientation_);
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
    Vec3 forward = glm::normalize(orbit_center_ - eye_position());
    orientation_ = glm::quatLookAtRH(forward, glm::normalize(_up));
}

Camera::Ray Camera::get_ray(const ViewSize &_viewsize, const Vec2 &_ndc) const
{
    Mat4x4 inv_vp = glm::inverse(get_projection_matrix(_viewsize) * get_view_matrix());

    Vec4 near_clip(_ndc.x, _ndc.y, 0.0f, 1.0f);
    Vec4 far_clip (_ndc.x, _ndc.y, 1.0f, 1.0f);

    Vec4 near_world = inv_vp * near_clip;
    Vec4 far_world  = inv_vp * far_clip;

    near_world /= near_world.w;
    far_world  /= far_world.w;

    return Ray{
        .origin = Vec3(near_world),
        .direction = glm::normalize(
            Vec3(far_world - near_world)
        )
    };
}

std::optional<Vec3> Camera::mouse_plane_intersection(
    const ViewSize& _view_size,
    const Vec2& _mouse_pos,
    const Vec3& _origin) const
{
    const auto& ray = get_ray(_view_size, _view_size.ndc(_mouse_pos[0], _mouse_pos[1]));

    Vec3 plane_normal = glm::normalize(orbit_center_ - eye_position());
    float denominator = glm::dot(ray.direction, plane_normal);

    if (std::abs(denominator) < 1e-6f) {return std::nullopt;}

    float t = glm::dot(_origin - ray.origin, plane_normal) / denominator;

    if (t < 0.0f) {return std::nullopt;}

    // std::cerr << "Ray Origin " << ray.origin[0] << "/" << ray.origin[1] << "/" << ray.origin[2] << std::endl;
    // std::cerr << "Ray Direction " << ray.direction[0] << "/" << ray.direction[1] << "/" << ray.direction[2] << std::endl;
    // std::cerr << "Plane Origin " << _origin[0] << "/" << _origin[1] << "/" << _origin[2] << std::endl;
    // std::cerr << "Denominator " << denominator << std::endl;
    // std::cerr << "Ray time " << t << std::endl;

    return ray.origin + t * ray.direction;
}

}
