#include "Mouse.hpp"
#include <AxoPlotl/rendering/redraw.hpp>
#include <imgui.h>
#include <iostream>

namespace AxoPlotl::internal
{

float Mouse::DELTA_REDUCTION_FACTOR = 0.95f;

static std::array<float,2> position_ = {0,0};
static std::array<float,2> position_delta_ = {0,0};
static std::array<float,2> scroll_ = {0,0};

static constexpr int num_buttons_ = 3;
static constexpr int num_states_ = 3;

static std::array<std::array<bool,num_states_>,num_buttons_> buttons_;

bool& Mouse::button(Button _button, State _state)
{
    return buttons_[static_cast<int>(_button)][static_cast<int>(_state)];
}

std::optional<Mouse::Button> Mouse::get_button_of_state(State _state)
{
    for (int b = 0; b < num_buttons_; ++b) {
        auto btn = static_cast<Button>(b);
        if (button(btn, _state)) {
            return btn;
        }
    }
    return std::nullopt;
}

std::optional<Mouse::State> Mouse::get_state_of_button(Button _button)
{
    for (int s = 0; s < num_states_; ++s) {
        auto state = static_cast<State>(s);
        if (button(_button, state)) {
            return state;
        }
    }
    return std::nullopt;
}

void Mouse::update_position(float x, float y)
{
    trigger_scene_redraw();
    position_delta_[0] = x - position_[0];
    position_delta_[1] = position_[1] - y;
    position_[0] = x;
    position_[1] = y;
}

void Mouse::press(Button btn)
{
    const bool was_down = button(btn, State::DOWN);
    button(btn, State::JUST_PRESSED) = !was_down;
    button(btn, State::DOWN) = true;
    button(btn, State::JUST_RELEASED) = false;
}

void Mouse::release(Button btn)
{
    const bool was_down = button(btn, State::DOWN);
    button(btn, State::JUST_PRESSED) = false;
    button(btn, State::DOWN) = false;
    button(btn, State::JUST_RELEASED) = was_down;
}

void Mouse::update(GLFWwindow* window)
{
    std::array<int,num_buttons_> s = {
        glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT),
        glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT),
        glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE)
    };
    if (s[0] == GLFW_PRESS) {press(Button::LEFT);}
    else {release(Button::LEFT);}
    if (s[1] == GLFW_PRESS) {press(Button::RIGHT);}
    else {release(Button::RIGHT);}
    if (s[2] == GLFW_PRESS) {press(Button::MIDDLE);}
    else {release(Button::MIDDLE);}
}

void Mouse::touch_begin(float x, float y)
{
    update_position(x, y);
    press(Button::LEFT);
}

void Mouse::touch_move(float x, float y)
{
    update_position(x, y);
}

void Mouse::touch_end(float x, float y)
{
    update_position(x, y);
    release(Button::LEFT);
}

void Mouse::reduce_deltas()
{
    scroll_[0] *= DELTA_REDUCTION_FACTOR;
    scroll_[1] *= DELTA_REDUCTION_FACTOR;
    position_delta_[0] *= DELTA_REDUCTION_FACTOR;
    position_delta_[1] *= DELTA_REDUCTION_FACTOR;
}

const std::array<float,2>& Mouse::scroll() {return scroll_;}
const std::array<float,2>& Mouse::position() {return position_;}
const std::array<float,2>& Mouse::position_delta() {return position_delta_;}

void mouse_callback(GLFWwindow* window, double mouse_x, double mouse_y)
{
    trigger_scene_redraw();
    position_delta_[0] = (float)(mouse_x - position_[0]);
    position_delta_[1] = (float)(position_[1] - mouse_y); // reversed since y-coordinates range from bottom to top
    position_[0] = (float)mouse_x;
    position_[1] = (float)mouse_y;
}

void scroll_callback(GLFWwindow* window, double dx, double dy)
{
    trigger_scene_redraw();
    scroll_[0] = dx;
    scroll_[1] = dy;
}

}
