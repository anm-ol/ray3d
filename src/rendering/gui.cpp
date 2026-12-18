#include "rendering/gui.h"

GUI::GUI(Scene &scene, renderer &renderer) : scene(scene), currRenderer(renderer)
{
    screenHeight = currRenderer.height;
    screenWidth = currRenderer.width;
    setup();
}

void GUI::setup()
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;   // Enable keyboard controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;    // Enable Gamepad controls 
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    
    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(currRenderer.window, true);
    ImGui_ImplOpenGL3_Init();
    ImGui::StyleColorsDark();
}

// Start the Dear ImGui frame
void GUI::initFrame()
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

// draw all the UI elements
void GUI::renderUI()
{
    ImGuiIO& io = ImGui::GetIO();
    if (glfwGetInputMode(currRenderer.window, GLFW_CURSOR) == GLFW_CURSOR_NORMAL)
    {
        io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
    }
    else 
    {
        ImGui::SetWindowFocus(nullptr);
        io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
    }

    ImGuiWindowFlags flags = 0;
    flags |= ImGuiWindowFlags_NoResize;
    flags |= ImGuiWindowFlags_AlwaysAutoResize;

    RenderConfig& currConfig = currRenderer.config;
    
    int currentBackend = static_cast<int>(currConfig.backendType);
    int currDebugMode = static_cast<int>(currConfig.debug_mode);

    int* max_bounces = &currConfig.max_bounces;
    int* num_samples = &currConfig.num_samples;

    ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always); // top left
    ImGui::Begin("Settings", NULL, flags);
    if (ImGui::BeginTabBar("Settings"))
    {
        if (ImGui::BeginTabItem("Simulation"))
        {       
            if (ImGui::SliderInt("Max bounces", max_bounces, 1, 20, "%d", ImGuiSliderFlags_NoInput))
            {
               currRenderer.reset();
            }

            if (ImGui::SliderInt("Sample count", num_samples, 1, 20, "%d", ImGuiSliderFlags_NoInput))
            {
                
                currRenderer.reset();
            }

            // backend
            if (ImGui::Combo("Backend", &currentBackend, backendNames.data(), backendNames.size()))
            {   
                currRenderer.setBackend(static_cast<Backend>(currentBackend));
            }

            // debug mode
            if (ImGui::Combo("Debug mode", &currDebugMode, debugModeNames.data(), debugModeNames.size()))
            {   
                currConfig.debug_mode = static_cast<DebugMode>(currDebugMode);
                currRenderer.reset();
            }

            if (ImGui::Checkbox("Antialiasing", &scene.cam.antialiasing))
            {
                currRenderer.reset();
            }

            if (currConfig.backendType != Backend::cpu)
            {
                ImGui::Text("Gpu frame time: %.3f ms", currConfig.currGpuFrameTime);
            }

            ImGui::Text("Total rame time: %.3f ms", currConfig.currFrameTime);  
            ImGui::Text("FPS: %.1f", 1000.0 / currConfig.currFrameTime);

            if (ImGui::ColorEdit3("Skybox light", glm::value_ptr(scene.skybox.envLight), ImGuiColorEditFlags_NoInputs))
            {
                currRenderer.reset();
            }

            if (ImGui::Button("Reset"))
            {
                currRenderer.reset();
            }

            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Engine"))
        {
            ImGui::Text("Engine Settings");
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Renderer"))
        {
            ImGui::Text("Renderer Settings");
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }
    ImGui::End();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void GUI::cleanup()
{
    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}