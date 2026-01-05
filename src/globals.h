#pragma once

#include <imgui/imgui.h>
#include <imgui/imgui_impl_glfw.h>
#include <imgui/imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>

#include <string>

class all_globals
{
public:
    bool win_active = true;
};

extern all_globals globals;
