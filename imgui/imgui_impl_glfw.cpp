// dear imgui: Platform Backend for GLFW
// This needs to be used along with a Renderer (e.g. OpenGL3, Vulkan, WebGPU..)
// (Info: GLFW is a cross-platform general purpose library for handling windows, inputs, graphics context creation, etc.)

#include <imgui/imgui.h>
#ifndef IMGUI_DISABLE
#include <imgui/imgui_impl_glfw.h>

// GLFW
#include <GLFW/glfw3.h>
#ifdef _WIN32
#undef APIENTRY
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h> // for glfwGetWin32Window
#endif
// Note: Native headers on macOS may cause issues, commented out if not needed
// #ifdef __APPLE__
// #define GLFW_EXPOSE_NATIVE_COCOA
// #include <GLFW/glfw3native.h> // for glfwGetCocoaWindow
// #endif

#ifdef _WIN32
#include <windows.h>
#endif

// GLFW Data
struct ImGui_ImplGlfw_Data
{
    GLFWwindow *Window;
    double Time;
    bool MouseJustPressed[ImGuiMouseButton_COUNT];
    GLFWcursor *MouseCursors[ImGuiMouseCursor_COUNT];
    bool InstalledCallbacks;
    bool WantUpdateMonitors;

    // Chain GLFW callbacks: our callbacks will call the user's previously installed callbacks, if any.
    GLFWwindowfocusfun PrevUserCallbackWindowFocus;
    GLFWcursorenterfun PrevUserCallbackCursorEnter;
    GLFWcursorposfun PrevUserCallbackCursorPos;
    GLFWmousebuttonfun PrevUserCallbackMousebutton;
    GLFWscrollfun PrevUserCallbackScroll;
    GLFWkeyfun PrevUserCallbackKey;
    GLFWcharfun PrevUserCallbackChar;
    GLFWmonitorfun PrevUserCallbackMonitor;

    ImGui_ImplGlfw_Data() { memset((void *)this, 0, sizeof(*this)); }
};

// Backend data stored in io.BackendPlatformUserData to allow support for multiple Dear ImGui contexts
static ImGui_ImplGlfw_Data *ImGui_ImplGlfw_GetBackendData()
{
    return ImGui::GetCurrentContext() ? (ImGui_ImplGlfw_Data *)ImGui::GetIO().BackendPlatformUserData : nullptr;
}

// Forward Declarations
static void ImGui_ImplGlfw_UpdateMonitors();
static void ImGui_ImplGlfw_UpdateMouseData();
static void ImGui_ImplGlfw_UpdateMouseCursor();

// GLFW callbacks
void ImGui_ImplGlfw_WindowFocusCallback(GLFWwindow *window, int focused)
{
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    if (bd->PrevUserCallbackWindowFocus != nullptr && window == bd->Window)
        bd->PrevUserCallbackWindowFocus(window, focused);

    ImGui::GetIO().AddFocusEvent(focused != 0);
}

void ImGui_ImplGlfw_CursorEnterCallback(GLFWwindow *window, int entered)
{
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    if (bd->PrevUserCallbackCursorEnter != nullptr && window == bd->Window)
        bd->PrevUserCallbackCursorEnter(window, entered);

    if (entered)
        ImGui_ImplGlfw_UpdateMouseData();
    else
        ImGui::GetIO().AddMousePosEvent(-FLT_MAX, -FLT_MAX);
}

void ImGui_ImplGlfw_CursorPosCallback(GLFWwindow *window, double x, double y)
{
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    if (bd->PrevUserCallbackCursorPos != nullptr && window == bd->Window)
        bd->PrevUserCallbackCursorPos(window, x, y);

    ImGui::GetIO().AddMousePosEvent((float)x, (float)y);
    ImGui_ImplGlfw_UpdateMouseData();
}

void ImGui_ImplGlfw_MouseButtonCallback(GLFWwindow *window, int button, int action, int mods)
{
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    if (bd->PrevUserCallbackMousebutton != nullptr && window == bd->Window)
        bd->PrevUserCallbackMousebutton(window, button, action, mods);

    if (action == GLFW_PRESS && button >= 0 && button < ImGuiMouseButton_COUNT)
        bd->MouseJustPressed[button] = true;
}

void ImGui_ImplGlfw_ScrollCallback(GLFWwindow *window, double xoffset, double yoffset)
{
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    if (bd->PrevUserCallbackScroll != nullptr && window == bd->Window)
        bd->PrevUserCallbackScroll(window, xoffset, yoffset);

    ImGui::GetIO().AddMouseWheelEvent((float)xoffset, (float)yoffset);
}

void ImGui_ImplGlfw_KeyCallback(GLFWwindow *window, int keycode, int scancode, int action, int mods)
{
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    if (bd->PrevUserCallbackKey != nullptr && window == bd->Window)
        bd->PrevUserCallbackKey(window, keycode, scancode, action, mods);

    ImGuiIO &io = ImGui::GetIO();
    if (keycode >= 0 && keycode < IM_ARRAYSIZE(io.KeysDown))
    {
        if (action == GLFW_PRESS)
            io.KeysDown[keycode] = true;
        if (action == GLFW_RELEASE)
            io.KeysDown[keycode] = false;
    }

    // Modifiers are not reliable across systems
    io.KeyCtrl = io.KeysDown[GLFW_KEY_LEFT_CONTROL] || io.KeysDown[GLFW_KEY_RIGHT_CONTROL];
    io.KeyShift = io.KeysDown[GLFW_KEY_LEFT_SHIFT] || io.KeysDown[GLFW_KEY_RIGHT_SHIFT];
    io.KeyAlt = io.KeysDown[GLFW_KEY_LEFT_ALT] || io.KeysDown[GLFW_KEY_RIGHT_ALT];
    io.KeySuper = io.KeysDown[GLFW_KEY_LEFT_SUPER] || io.KeysDown[GLFW_KEY_RIGHT_SUPER];
}

void ImGui_ImplGlfw_CharCallback(GLFWwindow *window, unsigned int c)
{
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    if (bd->PrevUserCallbackChar != nullptr && window == bd->Window)
        bd->PrevUserCallbackChar(window, c);

    ImGui::GetIO().AddInputCharacter(c);
}

void ImGui_ImplGlfw_MonitorCallback(GLFWmonitor *, int)
{
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    bd->WantUpdateMonitors = true;
}

static void ImGui_ImplGlfw_UpdateMouseData()
{
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    ImGuiIO &io = ImGui::GetIO();

    // Update mouse buttons
    // - We already updated mouse position in CursorPos callback
    for (int i = 0; i < IM_ARRAYSIZE(bd->MouseJustPressed); i++)
    {
        io.AddMouseButtonEvent(i, bd->MouseJustPressed[i]);
        bd->MouseJustPressed[i] = false;
    }
}

static void ImGui_ImplGlfw_UpdateMouseCursor()
{
    ImGuiIO &io = ImGui::GetIO();
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    if ((io.ConfigFlags & ImGuiConfigFlags_NoMouseCursorChange) || glfwGetInputMode(bd->Window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED)
        return;

    ImGuiMouseCursor imgui_cursor = ImGui::GetMouseCursor();
    if (imgui_cursor == ImGuiMouseCursor_None || io.MouseDrawCursor)
    {
        // Hide OS mouse cursor if imgui is drawing it or if it wants no cursor
        glfwSetInputMode(bd->Window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
    }
    else
    {
        // Show OS mouse cursor
        // FIXME-PLATFORM: Uncomment GLFW_CURSOR_NORMAL below to reset cursor
        // glfwSetInputMode(bd->Window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        if (bd->MouseCursors[imgui_cursor] != nullptr)
            glfwSetCursor(bd->Window, bd->MouseCursors[imgui_cursor]);
        else
            glfwSetCursor(bd->Window, bd->MouseCursors[ImGuiMouseCursor_Arrow]);
    }
}

static void ImGui_ImplGlfw_UpdateMonitors()
{
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    bd->WantUpdateMonitors = false;
// Monitor support may not be available in all ImGui versions
// This is optional functionality, so we'll skip it if not available
#ifdef IMGUI_HAS_VIEWPORT
    ImGuiPlatformIO &platform_io = ImGui::GetPlatformIO();
    int monitors_count = 0;
    GLFWmonitor **glfw_monitors = glfwGetMonitors(&monitors_count);
    if (monitors_count > 0)
    {
        // Only update if platform_io.Monitors exists
        // This is a simplified version that works with basic ImGui
    }
#endif
}

// Functions
bool ImGui_ImplGlfw_InitForOpenGL(GLFWwindow *window, bool install_callbacks)
{
    ImGuiIO &io = ImGui::GetIO();
    IM_ASSERT(io.BackendPlatformUserData == nullptr && "Already initialized a platform backend!");

    // Setup backend data
    ImGui_ImplGlfw_Data *bd = IM_NEW(ImGui_ImplGlfw_Data)();
    io.BackendPlatformUserData = (void *)bd;
    io.BackendPlatformName = "imgui_impl_glfw";
    io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors; // We can honor GetMouseCursor() values (optional)
    io.BackendFlags |= ImGuiBackendFlags_HasSetMousePos;  // We can honor io.WantSetMousePos requests (optional)

    bd->Window = window;
    bd->Time = 0.0;

    // Setup mouse cursors
    bd->MouseCursors[ImGuiMouseCursor_Arrow] = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_TextInput] = glfwCreateStandardCursor(GLFW_IBEAM_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_ResizeNS] = glfwCreateStandardCursor(GLFW_VRESIZE_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_ResizeEW] = glfwCreateStandardCursor(GLFW_HRESIZE_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_Hand] = glfwCreateStandardCursor(GLFW_HAND_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_ResizeAll] = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_ResizeNESW] = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_ResizeNWSE] = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
    bd->MouseCursors[ImGuiMouseCursor_NotAllowed] = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);

    // Chain GLFW callbacks
    if (install_callbacks)
    {
        bd->InstalledCallbacks = true;
        bd->PrevUserCallbackWindowFocus = glfwSetWindowFocusCallback(window, ImGui_ImplGlfw_WindowFocusCallback);
        bd->PrevUserCallbackCursorEnter = glfwSetCursorEnterCallback(window, ImGui_ImplGlfw_CursorEnterCallback);
        bd->PrevUserCallbackCursorPos = glfwSetCursorPosCallback(window, ImGui_ImplGlfw_CursorPosCallback);
        bd->PrevUserCallbackMousebutton = glfwSetMouseButtonCallback(window, ImGui_ImplGlfw_MouseButtonCallback);
        bd->PrevUserCallbackScroll = glfwSetScrollCallback(window, ImGui_ImplGlfw_ScrollCallback);
        bd->PrevUserCallbackKey = glfwSetKeyCallback(window, ImGui_ImplGlfw_KeyCallback);
        bd->PrevUserCallbackChar = glfwSetCharCallback(window, ImGui_ImplGlfw_CharCallback);
        bd->PrevUserCallbackMonitor = glfwSetMonitorCallback(ImGui_ImplGlfw_MonitorCallback);
    }

    // Update monitors the first time
    ImGui_ImplGlfw_UpdateMonitors();

    return true;
}

bool ImGui_ImplGlfw_InitForVulkan(GLFWwindow *window, bool install_callbacks)
{
    return ImGui_ImplGlfw_InitForOpenGL(window, install_callbacks);
}

bool ImGui_ImplGlfw_InitForOther(GLFWwindow *window, bool install_callbacks)
{
    return ImGui_ImplGlfw_InitForOpenGL(window, install_callbacks);
}

void ImGui_ImplGlfw_Shutdown()
{
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    IM_ASSERT(bd != nullptr && "No backend data to shutdown, or already shutdown?");
    ImGuiIO &io = ImGui::GetIO();

    if (bd->InstalledCallbacks)
    {
        glfwSetWindowFocusCallback(bd->Window, bd->PrevUserCallbackWindowFocus);
        glfwSetCursorEnterCallback(bd->Window, bd->PrevUserCallbackCursorEnter);
        glfwSetCursorPosCallback(bd->Window, bd->PrevUserCallbackCursorPos);
        glfwSetMouseButtonCallback(bd->Window, bd->PrevUserCallbackMousebutton);
        glfwSetScrollCallback(bd->Window, bd->PrevUserCallbackScroll);
        glfwSetKeyCallback(bd->Window, bd->PrevUserCallbackKey);
        glfwSetCharCallback(bd->Window, bd->PrevUserCallbackChar);
        glfwSetMonitorCallback(bd->PrevUserCallbackMonitor);
    }

    for (ImGuiMouseCursor cursor_n = 0; cursor_n < ImGuiMouseCursor_COUNT; cursor_n++)
        glfwDestroyCursor(bd->MouseCursors[cursor_n]);

    io.BackendPlatformName = nullptr;
    io.BackendPlatformUserData = nullptr;
    IM_DELETE(bd);
}

void ImGui_ImplGlfw_NewFrame()
{
    ImGuiIO &io = ImGui::GetIO();
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    IM_ASSERT(bd != nullptr && "Did you call ImGui_ImplGlfw_InitForXXX()?");

    // Setup display size
    int w, h;
    int display_w, display_h;
    glfwGetWindowSize(bd->Window, &w, &h);
    glfwGetFramebufferSize(bd->Window, &display_w, &display_h);
    io.DisplaySize = ImVec2((float)w, (float)h);
    if (w > 0 && h > 0)
        io.DisplayFramebufferScale = ImVec2((float)display_w / w, (float)display_h / h);

    // Setup time step
    double current_time = glfwGetTime();
    io.DeltaTime = bd->Time > 0.0 ? (float)(current_time - bd->Time) : (float)(1.0f / 60.0f);
    bd->Time = current_time;

    // Update mouse position
    ImGui_ImplGlfw_UpdateMouseData();

    // Update mouse cursor
    ImGui_ImplGlfw_UpdateMouseCursor();

    // Update monitors
    if (bd->WantUpdateMonitors)
        ImGui_ImplGlfw_UpdateMonitors();
}

// GLFW callbacks (installer)
void ImGui_ImplGlfw_InstallCallbacks(GLFWwindow *window)
{
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    IM_ASSERT(bd != nullptr && "No backend data to install callbacks?");
    (void)window;
    IM_ASSERT(bd->Window == window && "Callbacks can only be installed for the window passed to ImGui_ImplGlfw_InitForXXX()");
    // Already installed
    if (bd->InstalledCallbacks)
        return;
    bd->InstalledCallbacks = true;
    bd->PrevUserCallbackWindowFocus = glfwSetWindowFocusCallback(window, ImGui_ImplGlfw_WindowFocusCallback);
    bd->PrevUserCallbackCursorEnter = glfwSetCursorEnterCallback(window, ImGui_ImplGlfw_CursorEnterCallback);
    bd->PrevUserCallbackCursorPos = glfwSetCursorPosCallback(window, ImGui_ImplGlfw_CursorPosCallback);
    bd->PrevUserCallbackMousebutton = glfwSetMouseButtonCallback(window, ImGui_ImplGlfw_MouseButtonCallback);
    bd->PrevUserCallbackScroll = glfwSetScrollCallback(window, ImGui_ImplGlfw_ScrollCallback);
    bd->PrevUserCallbackKey = glfwSetKeyCallback(window, ImGui_ImplGlfw_KeyCallback);
    bd->PrevUserCallbackChar = glfwSetCharCallback(window, ImGui_ImplGlfw_CharCallback);
    bd->PrevUserCallbackMonitor = glfwSetMonitorCallback(ImGui_ImplGlfw_MonitorCallback);
}

void ImGui_ImplGlfw_RestoreCallbacks(GLFWwindow *window)
{
    ImGui_ImplGlfw_Data *bd = ImGui_ImplGlfw_GetBackendData();
    IM_ASSERT(bd != nullptr && "No backend data to restore callbacks?");
    (void)window;
    IM_ASSERT(bd->Window == window && "Callbacks can only be restored for the window passed to ImGui_ImplGlfw_InitForXXX()");
    if (!bd->InstalledCallbacks)
        return;
    glfwSetWindowFocusCallback(window, bd->PrevUserCallbackWindowFocus);
    glfwSetCursorEnterCallback(window, bd->PrevUserCallbackCursorEnter);
    glfwSetCursorPosCallback(window, bd->PrevUserCallbackCursorPos);
    glfwSetMouseButtonCallback(window, bd->PrevUserCallbackMousebutton);
    glfwSetScrollCallback(window, bd->PrevUserCallbackScroll);
    glfwSetKeyCallback(window, bd->PrevUserCallbackKey);
    glfwSetCharCallback(window, bd->PrevUserCallbackChar);
    glfwSetMonitorCallback(bd->PrevUserCallbackMonitor);
    bd->InstalledCallbacks = false;
}

// Individual callbacks (these are already implemented above as static functions)
// The header declares them, but they're implemented as static functions above
// Users can call the static versions through the installed callbacks

void ImGui_ImplGlfw_SetCallbacksChainForAllWindows(bool chain_for_all_windows)
{
    (void)chain_for_all_windows;
    // Not implemented
}

#endif // #ifndef IMGUI_DISABLE
