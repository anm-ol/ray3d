#pragma once 

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "scene/scene.h"
#include "renderer.h"

class GUI
{
public:
    float screenHeight, screenWidth;
    Scene& scene;
    renderer& currRenderer;

    GUI(Scene& scene, renderer& renderer);
    void setup();
    void initFrame();
    void renderUI();
    void cleanup();
};