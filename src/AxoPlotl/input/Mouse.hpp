#pragma once

#include <GLFW/glfw3.h>
#include <ostream>
#include <optional>

namespace AxoPlotl::internal
{

class Mouse
{
public:
    enum class Button {LEFT=0, RIGHT=1, MIDDLE=2};
    enum class State {DOWN=0, JUST_PRESSED=1, JUST_RELEASED=2};
private:
    static float DELTA_REDUCTION_FACTOR;
    static bool& button(Button _button, State _state);
    static std::optional<Button> get_button_of_state(State _state);
    static std::optional<State> get_state_of_button(Button _button);

    static void update_position(float x, float y);
    static void press(Button _btn);
    static void release(Button _btn);

public:
    static void update(GLFWwindow* window);
    static void reduce_deltas();

    static void touch_begin(float x, float y);
    static void touch_move(float x, float y);
    static void touch_end(float x, float y);

    static constexpr bool is_button_down(Button _btn) {return button(_btn, State::DOWN);}
    static constexpr bool is_button_just_pressed(Button _btn) {return button(_btn, State::JUST_PRESSED);}
    static constexpr bool is_button_just_released(Button _btn) {return button(_btn, State::JUST_RELEASED);}

    static constexpr std::optional<Button> get_button_down() {return get_button_of_state(State::DOWN);}
    static constexpr std::optional<Button> get_button_just_pressed() {return get_button_of_state(State::JUST_PRESSED);}
    static constexpr std::optional<Button> get_button_just_released() {return get_button_of_state(State::JUST_RELEASED);}

    static constexpr std::optional<State> get_button_left() {return get_state_of_button(Button::LEFT);}
    static constexpr std::optional<State> get_button_right() {return get_state_of_button(Button::RIGHT);}
    static constexpr std::optional<State> get_button_middle() {return get_state_of_button(Button::MIDDLE);}

    static const std::array<float,2>& scroll();
    static const std::array<float,2>& position();
    static const std::array<float,2>& position_delta();
};

void mouse_callback(GLFWwindow* window, double mouse_x, double mouse_y);

void scroll_callback(GLFWwindow* window, double dx, double dy);

inline std::ostream& operator<<(std::ostream& _os, Mouse::Button _button) {
    switch (_button) {
    case Mouse::Button::LEFT: return _os << "Mouse::Button::LEFT";
    case Mouse::Button::RIGHT: return _os << "Mouse::Button::RIGHT";
    case Mouse::Button::MIDDLE: return _os << "Mouse::Button::MIDDLE";
    default: return _os;
    }
}

}

