#include "Mouse.hpp"
#include <AxoPlotl/rendering/redraw.hpp>
#include <imgui.h>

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

void Mouse::update(GLFWwindow* window)
{
    button(Button::LEFT,State::JUST_PRESSED) = !button(Button::LEFT,State::DOWN) && (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
    button(Button::LEFT,State::DOWN) = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
    button(Button::LEFT,State::JUST_RELEASED) = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_RELEASE);
    
    button(Button::RIGHT,State::JUST_PRESSED) = !button(Button::RIGHT,State::DOWN) && (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS);
    button(Button::RIGHT,State::DOWN) = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS);
    button(Button::RIGHT,State::JUST_RELEASED) = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_RELEASE);

    button(Button::MIDDLE,State::JUST_PRESSED) = !button(Button::MIDDLE,State::DOWN) && (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS);
    button(Button::MIDDLE,State::DOWN) = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS);
    button(Button::MIDDLE,State::JUST_RELEASED) = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_RELEASE);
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

    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) return; // Rotate by dragging
}

void scroll_callback(GLFWwindow* window, double dx, double dy)
{
    trigger_scene_redraw();
    scroll_[0] = dx;
    scroll_[1] = dy;
}

}
