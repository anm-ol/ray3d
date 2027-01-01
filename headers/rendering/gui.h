#pragma once 

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <chrono>

#include "scene/scene.h"
#include "renderer.h"

class GUI
{
public:
    float screenHeight, screenWidth;
    Scene& scene;
    renderer& m_Renderer;

    GUI(Scene& scene, renderer& renderer);
    void setup();
    void initFrame();
    void renderUI();
    void cleanup();
};