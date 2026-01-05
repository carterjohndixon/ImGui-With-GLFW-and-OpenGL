#include "wm.h"
#include <stdio.h>

void wm::render()
{
    ImGui::Begin("Test", &globals.win_active, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoTitleBar);

    ImGui::Text("Hello from ImGui!");
    ImGui::Spacing();

    if (ImGui::Button("Click me!"))
    {
        printf("hello world\n");
    }

    ImGui::Spacing();

    if (ImGui::Button("Another button"))
    {
        printf("hello world\n");
    }

    ImGui::End();
}

void wm::init(GLFWwindow *window)
{
    glfw_window = window;
    ImVec4 *colors = ImGui::GetStyle().Colors;

    ImGui::GetStyle().WindowRounding = 5.0f;
    ImGui::GetStyle().FrameRounding = 5.0f;

    colors[ImGuiCol_WindowBg].w = 1.0f;
    colors[ImGuiCol_Border].w = 0.0f;
    colors[ImGuiCol_Button] = ImColor(171, 92, 255);         // Darkest
    colors[ImGuiCol_ButtonHovered] = ImColor(179, 114, 247); // Light
    colors[ImGuiCol_ButtonActive] = ImColor(190, 136, 247);  // Lighter
}
