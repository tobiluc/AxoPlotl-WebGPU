#pragma once
#include <GLFW/glfw3.h>
#include <glfw3webgpu.h>
#include <AxoPlotl/Config.hpp>

namespace AxoPlotl::gui
{
    GLFWcursor* load_cursor(const Config::Cursor& _cfg);

    // void set_test_cursor(GLFWwindow* _window);

}