#include <imgui/imgui.h>
#include <imgui/imgui_impl_glfw.h>
#include <imgui/imgui_impl_opengl3.h>

#include <GLFW/glfw3.h>

#include "../globals.h"

namespace wm
{
    void render();
    void init(GLFWwindow *window);

    inline GLFWwindow *glfw_window = nullptr;
}
