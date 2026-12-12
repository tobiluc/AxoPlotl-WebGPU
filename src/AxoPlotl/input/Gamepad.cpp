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

    // Left joystick
    float x = state.axes[GLFW_GAMEPAD_AXIS_LEFT_X];
    float y = state.axes[GLFW_GAMEPAD_AXIS_LEFT_Y];

    // Deadzone to prevent unwanted drift
    constexpr float deadzone = 0.15f;

    if (std::abs(x) < deadzone) x = 0.0f;
    if (std::abs(y) < deadzone) y = 0.0f;

    // Cursor movement speed (pixels per second)
    constexpr float speed = 700.0f;

    if (x != 0.0f || y != 0.0f) {
        float new_x = Mouse::position()[0] + x * speed * dt;
        float new_y = Mouse::position()[1] + y * speed * dt;

        // Clamp to window boundaries
        int width, height;
        glfwGetWindowSize(window, &width, &height);

        new_x = std::clamp(new_x, 0.0f, (float)width);
        new_y = std::clamp(new_y, 0.0f, (float)height);

        Mouse::update_position(new_x, new_y);
    }

    // A button simulates left mouse button
    if (state.buttons[GLFW_GAMEPAD_BUTTON_A] == GLFW_PRESS) {Mouse::press(Mouse::Button::LEFT);}
    else {Mouse::release(Mouse::Button::LEFT);}

    // B button simulates right mouse button
    if (state.buttons[GLFW_GAMEPAD_BUTTON_B] == GLFW_PRESS) {Mouse::press(Mouse::Button::RIGHT);}
    else {Mouse::release(Mouse::Button::RIGHT);}

    // Update ImGui cursor position
    if (ImGui::IsWindowHovered()) {
        // Put Mouse cursor to where mouse tells it is.
        ImGui::GetIO().AddMousePosEvent(
            Mouse::position()[0],
            Mouse::position()[1]
        );

        // Simulate left and right clicks
        ImGui::GetIO().AddMouseButtonEvent(
            ImGuiMouseButton_Left,
            state.buttons[GLFW_GAMEPAD_BUTTON_A] == GLFW_PRESS
        );

        ImGui::GetIO().AddMouseButtonEvent(
            ImGuiMouseButton_Right,
            state.buttons[GLFW_GAMEPAD_BUTTON_B] == GLFW_PRESS
        );
    }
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
            _os << "Slot " << jid << ": " << glfwGetJoystickName(jid) << std::endl;
            _os << "Axes: " << axisCount << ", isGamepad: " << glfwJoystickIsGamepad(jid) << std::endl;

            _os
            << "Joystick ID: " << jid << '\n'
            << "Name: " << glfwGetJoystickName(jid) << '\n'
            << "GUID: " << glfwGetJoystickGUID(jid) << '\n'
            << "Is gamepad: " << glfwJoystickIsGamepad(jid) << '\n';
        }
    }
}

void joystick_callback(int jid, int event)
{
    std::cout << "Joystick event: "
                  << jid << " "
                  << (event == GLFW_CONNECTED
                      ? "CONNECTED"
                      : "DISCONNECTED")
                  << '\n';
}

}
