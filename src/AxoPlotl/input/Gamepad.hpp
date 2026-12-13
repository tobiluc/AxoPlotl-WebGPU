#pragma once

#include <GLFW/glfw3.h>
#include <optional>
#include <iostream>

namespace AxoPlotl::internal
{

class GameController
{
public:

    // mirrors glfw Gamepad buttons.
    enum class Button
    {
        A,
        B,
        X,
        Y,
        LEFT_BUMPER,
        RIGHT_BUMPER,
        BACK,
        START,
        GUIDE,
        LEFT_THUMB,
        RIGHT_THUMB,
        DPAD_UP,
        DPAD_RIGHT,
        DPAD_DOWN,
        DPAD_LEFT,
        COUNT
    };

    enum class State
    {
        DOWN,
        JUST_PRESSED,
        JUST_RELEASED
    };

    static bool connected();

    static bool connected(int jid);

    static const char* name(int jid);

    static bool& button(int jid, Button btn, State state);

    static std::array<float, 6> axes(int jid);

    static void update();

    static void update_mouse(GLFWwindow* window, float dt);

    static void update_mouse(GLFWwindow* window, int jid, float dt);

    static void update(int jid);

    static std::optional<Button> get_button_of_state(int jid, State state);

    static void load_gamepad_mappings();

    static void print_info(std::ostream& _os = std::cout);

    static bool draw_settings_ui();
};

void joystick_callback(int jid, int event);

}

