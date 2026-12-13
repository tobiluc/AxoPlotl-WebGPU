#include "Gamepad.hpp"
#include <array>
#include <iostream>
#include <fstream>
#include <sstream>
#include "Mouse.hpp"
#include <imgui.h>

namespace AxoPlotl::internal
{

static constexpr int num_buttons = static_cast<int>(GameController::Button::COUNT);
static constexpr int num_states = 3;
static constexpr int num_axes = 6;

static std::array<std::array<std::array<bool, num_states>, num_buttons>,GLFW_JOYSTICK_LAST + 1> buttons_ {};

static float move_sensitivity_ = 5.0f;
static float scroll_sensitivity_ = 2.0f;
static float deadzone_ = 0.2f;
static int left_mouse_button_ = GLFW_GAMEPAD_BUTTON_A;
static int right_mouse_button_ = GLFW_GAMEPAD_BUTTON_B;

bool GameController::connected() {
    for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) {
        if (GameController::connected(jid)) {
            return true;
        }
    }
    return false;
}

bool GameController::connected(int jid) {
    return glfwJoystickIsGamepad(jid);
}

const char* GameController::name(int jid) {
    return glfwGetGamepadName(jid);
}

bool& GameController::button(int jid, Button btn, State state)
{
    return buttons_[jid][static_cast<int>(btn)][static_cast<int>(state)];
}

void GameController::update()
{
    for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) {
        if (GameController::connected(jid)) {
            GameController::update(jid);
        }
    }
}

void GameController::update(int jid)
{
    if (!connected(jid)) {return;}

    GLFWgamepadstate state;

    if (!glfwGetGamepadState(jid, &state)) {return;}

    for (int b = 0; b < num_buttons; ++b)
    {
        auto btn = static_cast<Button>(b);

        bool down = state.buttons[b] == GLFW_PRESS;
        bool was_down = button(jid, btn, State::DOWN);

        button(jid, btn, State::JUST_PRESSED) = down && !was_down;
        button(jid, btn, State::JUST_RELEASED) = !down && was_down;
        button(jid, btn, State::DOWN) = down;
    }
}

void GameController::update_mouse(GLFWwindow* window, float dt)
{
    for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) {
        if (GameController::connected(jid)) {
            update_mouse(window, jid, dt);
        }
    }
}

void GameController::update_mouse(GLFWwindow* window, int jid, float dt)
{
    if (!glfwJoystickIsGamepad(jid)) {return;}

    GLFWgamepadstate state;

    if (!glfwGetGamepadState(jid, &state)) {return;}

    // Right joystick for scroll
    float x = state.axes[GLFW_GAMEPAD_AXIS_RIGHT_X];
    float y = state.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y];
    if (std::max(std::abs(x),std::abs(y)) > deadzone_) {
        scroll_callback(window, x*scroll_sensitivity_, y*scroll_sensitivity_);
    }

    // Left joystick
    x = state.axes[GLFW_GAMEPAD_AXIS_LEFT_X];
    y = state.axes[GLFW_GAMEPAD_AXIS_LEFT_Y];

    if (std::abs(x) < deadzone_) {x = 0.0f;}
    if (std::abs(y) < deadzone_) {y = 0.0f;}

    // Cursor movement speed (pixels per second)
    if (x != 0.0f || y != 0.0f) {
        float new_x = Mouse::position()[0] + x * move_sensitivity_;
        float new_y = Mouse::position()[1] + y * move_sensitivity_;
        glfwSetCursorPos(window, new_x, new_y);
        Mouse::update_position(new_x, new_y);
    }

    // A button simulates left mouse button
    if (state.buttons[left_mouse_button_] == GLFW_PRESS) {Mouse::press(Mouse::Button::LEFT);}
    else {Mouse::release(Mouse::Button::LEFT);}

    // B button simulates right mouse button
    if (state.buttons[right_mouse_button_] == GLFW_PRESS) {Mouse::press(Mouse::Button::RIGHT);}
    else {Mouse::release(Mouse::Button::RIGHT);}

    // Update ImGui cursor position
    // Put Mouse cursor to where mouse tells it is.
    ImGui::GetIO().AddMousePosEvent(
        Mouse::position()[0],
        Mouse::position()[1]
    );

    // Simulate left and right clicks
    ImGui::GetIO().AddMouseButtonEvent(
        ImGuiMouseButton_Left,
        state.buttons[left_mouse_button_] == GLFW_PRESS
    );

    ImGui::GetIO().AddMouseButtonEvent(
        ImGuiMouseButton_Right,
        state.buttons[right_mouse_button_] == GLFW_PRESS
    );
}

std::array<float, 6> GameController::axes(int jid)
{
    std::array<float, 6> result {};

    if (!connected(jid)) {return result;}

    GLFWgamepadstate state;

    if (!glfwGetGamepadState(jid, &state)) {return result;}

    for (int i = 0; i < num_axes; ++i) {
        result[i] = state.axes[i];
    }

    return result;
}

std::optional<GameController::Button> GameController::get_button_of_state(int jid, State state)
{
    for (int b = 0; b < num_buttons; ++b) {
        auto btn = static_cast<Button>(b);
        if (button(jid, btn, state)) {return btn;}
    }
    return std::nullopt;
}

void GameController::load_gamepad_mappings()
{
    std::ifstream file(std::filesystem::path(AXOPLOTL_ASSETS_DIR)/"gamecontrollerdb.txt");

    if (!file) {
        std::cerr << "Could not load gamepad mappings\n";
        return;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    if (!glfwUpdateGamepadMappings(buffer.str().c_str())) {
        std::cerr << "Could not update gamepad mappings\n";
    }
}

void GameController::print_info(std::ostream& _os)
{
    glfwPollEvents();

    for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) {
        if (glfwJoystickPresent(jid)) {
            int axisCount = 0;
            const float* axes = glfwGetJoystickAxes(jid, &axisCount);
            _os << "ID " << jid << ": " << glfwGetJoystickName(jid) << std::endl;
            _os << "GUID: " << glfwGetJoystickGUID(jid) << std::endl;
            _os << "#AXES: " << axisCount << std::endl;
            _os << "GAMEPAD?: " << glfwJoystickIsGamepad(jid) << std::endl;
        }
    }
}

bool GameController::draw_settings_ui()
{
    bool changed = false;
    changed |= ImGui::SliderFloat("Move Sensitivity", &move_sensitivity_, 0.01f, 20.0f);
    changed |= ImGui::SliderFloat("Scroll Sensitivity", &scroll_sensitivity_, 0.01f, 20.0f);
    changed |= ImGui::SliderFloat("Deadzone", &deadzone_, 0.0f, 0.99f);

    ImGui::SeparatorText("Mouse Mappings");
    static const char* btns[]{"A", "B", "X", "Y"};
    changed |= ImGui::Combo("Left Click", &left_mouse_button_, btns, 4);
    changed |= ImGui::Combo("Right Click", &right_mouse_button_, btns, 4);

    return changed;
}

void joystick_callback(int jid, int event)
{
    std::cout << "Joystick event: "
                  << jid << " "
                  << (event == GLFW_CONNECTED
                      ? "CONNECTED"
                      : "DISCONNECTED")
                  << std::endl;
}

}
