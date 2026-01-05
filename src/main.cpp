#include <OpenGL/gl.h>

#include <GLFW/glfw3.h>

#include <imgui/imgui.h>
#include <imgui/imgui_impl_opengl3.h>
#include <imgui/imgui_impl_glfw.h>
#include <imgui/imgui_internal.h>

#include <stdio.h>

#include "WindowManager/wm.h"
#include "globals.h"

static int WindowWidth = 350;
static int WindowHeight = 450;

all_globals globals;

int main(int, char **)
{
    // Initialize GLFW
    if (!glfwInit())
    {
        printf("Error: Failed to initialize GLFW\n");
        return -1;
    }

#if defined(__APPLE__)
    // GL 3.2 Core + GLSL 150
    const char *glsl_version = "#version 150";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // Create window
    GLFWwindow *window = glfwCreateWindow(WindowWidth, WindowHeight, "Test", nullptr, nullptr);
    if (window == nullptr)
    {
        printf("Error: Failed to create GLFW window\n");
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable vsync

    // Setup Dear ImGui context
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;  // Enable Gamepad Controls

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    bool running = true;
    while (!glfwWindowShouldClose(window) && running)
    {
        glfwPollEvents();

        // Start the Dear ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        int guiWidth, guiHeight;
        glfwGetFramebufferSize(window, &guiWidth, &guiHeight);

        ImVec2 centerPoint(guiWidth * 0.5f, guiHeight * 0.5f);
        ImVec2 windowSize(guiWidth, guiHeight);
        ImVec2 windowPos(centerPoint.x - windowSize.x * 0.5f,
                         centerPoint.y - windowSize.y * 0.5f);
        ImGui::SetNextWindowPos(windowPos);
        ImGui::SetNextWindowSize(windowSize);

        {
            wm::render();
        }

        // Rendering
        ImGui::Render();
        glViewport(0, 0, guiWidth, guiHeight);
        glClearColor(0.108f, 0.122f, 0.137f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
