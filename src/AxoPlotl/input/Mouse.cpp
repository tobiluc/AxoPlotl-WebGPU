#include "Mouse.hpp"
#include <AxoPlotl/rendering/redraw.hpp>
#include <imgui.h>

namespace AxoPlotl::internal
{

float Mouse::DELTA_REDUCTION_FACTOR = 0.95f;

float Mouse::POSITION[2] = {0,0};
float Mouse::POSITION_DELTA[2] = {0,0};
float Mouse::SCROLL_DELTA[2] = {0,0};
bool Mouse::LEFT_PRESSED = false;
bool Mouse::RIGHT_PRESSED = false;
bool Mouse::MIDDLE_PRESSED = false;
bool Mouse::LEFT_JUST_PRESSED = false;
bool Mouse::RIGHT_JUST_PRESSED = false;
bool Mouse::MIDDLE_JUST_PRESSED = false;
bool Mouse::LEFT_JUST_RELEASED = false;
bool Mouse::RIGHT_JUST_RELEASED = false;
bool Mouse::MIDDLE_JUST_RELEASED = false;

void Mouse::update(GLFWwindow* window)
{
    Mouse::LEFT_JUST_PRESSED = !Mouse::LEFT_PRESSED && (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
    Mouse::LEFT_PRESSED = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
    Mouse::LEFT_JUST_RELEASED = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_RELEASE);
    
    Mouse::RIGHT_JUST_PRESSED = !Mouse::RIGHT_PRESSED && (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS);
    Mouse::RIGHT_PRESSED = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS);
    Mouse::RIGHT_JUST_RELEASED = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_RELEASE);

    Mouse::MIDDLE_JUST_PRESSED = !Mouse::MIDDLE_PRESSED && (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS);
    Mouse::MIDDLE_PRESSED = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS);
    Mouse::MIDDLE_JUST_RELEASED = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_RELEASE);
}

void Mouse::reduce_deltas()
{
    Mouse::SCROLL_DELTA[0] *= DELTA_REDUCTION_FACTOR;
    Mouse::SCROLL_DELTA[1] *= DELTA_REDUCTION_FACTOR;
    Mouse::POSITION_DELTA[0] *= DELTA_REDUCTION_FACTOR;
    Mouse::POSITION_DELTA[1] *= DELTA_REDUCTION_FACTOR;
}

void mouse_callback(GLFWwindow* window, double mouse_x, double mouse_y)
{
    trigger_scene_redraw();
    //if (ImGui::GetIO().WantCaptureMouse) {return;}

    Mouse::POSITION_DELTA[0] = (float)(mouse_x - Mouse::POSITION[0]);
    Mouse::POSITION_DELTA[1] = (float)(Mouse::POSITION[1] - mouse_y); // reversed since y-coordinates range from bottom to top
    Mouse::POSITION[0] = (float)mouse_x;
    Mouse::POSITION[1] = (float)mouse_y;

    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) return; // Rotate by dragging
}

void scroll_callback(GLFWwindow* window, double dx, double dy)
{
    trigger_scene_redraw();
    //if (ImGui::GetIO().WantCaptureMouse) {return;}

    Mouse::SCROLL_DELTA[0] = dx;
    Mouse::SCROLL_DELTA[1] = dy;
}

}
