#pragma once

#include <AxoPlotl/typedefs/glm.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <AxoPlotl/io/json_glm.hpp>
#include <AxoPlotl/utils/ViewSize.hpp>

namespace AxoPlotl::internal
{

class Camera
{
public:
    static constexpr Vec3 UP = {0,1,0};
    static constexpr Vec3 RIGHT = {1,0,0};
    static constexpr Vec3 FORWARD = {0,0,-1};

private:
    struct Input {
        enum class State {NONE, ZOOM, ORBIT, TRANSLATE} state = State::NONE;
        union Value {
            float zoom;
            std::array<float,2> orbit_delta;
            std::array<float,2> translate_delta;
        } value;
    };
    std::function<Input()> input_callback_;

    bool locked_ = false;

    float orbit_sensitivity_ = 0.01f;
    float zoom_sensitivity_ = 0.01f;
    float pan_speed_ = 0.01f;
    float smoothness_ = 0.05f;

    float near_plane_ = 1.0f/64.0f;
    float far_plane_ = (1<<11);

    Vec3 orbit_center_ = {0, 0, 0};
    float orbit_distance_ = 1;
    Quat orientation_ = {1, 0, 0, 0};

    Vec3 t_orbit_center_  = {0, 0, 0};
    float t_orbit_distance_ = 1;
    Quat t_orientation_ = {1, 0, 0, 0};

    float fov_ = 0.25*M_PI; // field of view in radians

    bool use_ortho_ = false;
    float fixed_ortho_half_width_ = 5;
    float fixed_ortho_half_height_ = 5;
    bool use_ortho_fixed_size_ = false;

    enum Controls : int {
        DEFAULT, BLENDER
    } controls_ = Controls::DEFAULT;

public:
    Camera();

    void set_default_controls();
    void set_blender_controls();

    Mat4x4 get_view_matrix() const;

    Mat4x4 get_perspective_projection_matrix(const ViewSize& _viewport_size) const;

    Mat4x4 get_orthographic_projection_matrix(const ViewSize& _viewport_size) const;

    Mat4x4 get_projection_matrix(const ViewSize& _viewport_size) const;

    void process_input(float _dt);

    void fixed_update(float _dt);

    void set_default() {*this = Camera();}

    void zoom_to_box(const Vec3& min, const Vec3& max, const float _padding = 0.1);

    bool draw_settings_ui();

    void set_orbit_distance(float _dist) {
        if (_dist <= 0) {return;}
        t_orbit_distance_ = _dist;
        orbit_distance_ = t_orbit_distance_;
    }

    float& near_plane() {return near_plane_;}

    float& far_plane() {return far_plane_;}

    const Quat& orientation() const {return orientation_;}

    Vec3 eye_position() const;

    void set_orientation(const Quat& _q) {
        t_orientation_ = glm::normalize(_q);
        orientation_ = t_orientation_;
    }

    bool& locked() {return locked_;}

    void orient_up(const Vec3& _up = UP);

    void set_orthographic() {use_ortho_ = true;}
    void set_perspective() {use_ortho_ = false;}
    void set_fixed_orthographic_size(float _width, float _height) {
        use_ortho_ = true;
        use_ortho_fixed_size_ = true;
        fixed_ortho_half_height_ = _height*0.5;
        fixed_ortho_half_width_ = _width*0.5;
    }

    struct Ray{Vec3 origin; Vec3 direction;};

    Ray get_ray(const ViewSize& _viewsize, const Vec2& _ndc) const;

    struct Plane{Vec3 origin; Vec3 normal;};

    std::optional<Vec3> mouse_plane_intersection(
        const ViewSize& _view_size,
        const Vec2& _mouse_pos,
        const Vec3& _origin) const;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Camera,
        orbit_sensitivity_, zoom_sensitivity_,
        pan_speed_, smoothness_,
        near_plane_, far_plane_,
        fov_,
        use_ortho_,
        orbit_center_, orbit_distance_,
        orientation_, controls_,
        fixed_ortho_half_width_, fixed_ortho_half_height_, use_ortho_fixed_size_
    );
};

}
