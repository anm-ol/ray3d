#include "rendering/gui.h"

GUI::GUI(Scene &scene, renderer &renderer) : scene(scene), m_Renderer(renderer)
{
    screenHeight = m_Renderer.height;
    screenWidth = m_Renderer.width;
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
    ImGui_ImplGlfw_InitForOpenGL(m_Renderer.window, true);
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
    if (glfwGetInputMode(m_Renderer.window, GLFW_CURSOR) == GLFW_CURSOR_NORMAL)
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

    RenderConfig& config = m_Renderer.config;
    int* max_bounces = &config.max_bounces;
    int* num_samples = &config.num_samples;

    bool needsReset = false;
    int currentBackend = static_cast<int>(config.backendType);
    int currDebugMode = static_cast<int>(config.debugMode);
    double rayThroughput;

    // frame time is in ms
    if (config.backendType == Backend::cpu)
        rayThroughput = config.totalRayCount / config.currFrameTime * 1000.0;
    if (config.backendType == Backend::opengl)
        rayThroughput = config.totalRayCount / config.currGpuFrameTime * 1000.0;

    ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always); // top left
    if (ImGui::Begin("Settings", nullptr, flags))
    {
        ImGui::SeparatorText("Renderer");

        if (ImGui::Combo("Backend", &currentBackend, backendNames.data(), static_cast<int>(backendNames.size())))
        {
            m_Renderer.setBackend(static_cast<Backend>(currentBackend));
            needsReset = true;
        }

        if (ImGui::Combo("Debug mode", &currDebugMode, debugModeNames.data(), static_cast<int>(debugModeNames.size())))
        {
            config.debugMode = static_cast<DebugMode>(currDebugMode);
            needsReset = true;
        }
        if (config.debugMode == DebugMode::box_tests || config.debugMode == DebugMode::combined_tests)
        {
            ImGui::SliderInt("Box-tests clamp", &config.boxTestsClamp, 1, 2000);
            needsReset = true;
        }
        if (config.debugMode == DebugMode::triangle_tests || config.debugMode == DebugMode::combined_tests)
        {
            ImGui::SliderInt("Triangle-tests clamp", &config.triangleTestsClamp, 1, 2000);
            needsReset = true;
        }

        needsReset |= ImGui::SliderInt("Max bounces", max_bounces, 1, 20, "%d", ImGuiSliderFlags_NoInput);
        needsReset |= ImGui::SliderInt("Samples per frame", num_samples, 1, 20, "%d", ImGuiSliderFlags_NoInput);
        needsReset |= ImGui::Checkbox("Antialiasing", &scene.cam.antialiasing);

        ImGui::SeparatorText("Skybox");
        needsReset |= ImGui::ColorEdit3("Light", glm::value_ptr(scene.skybox.getEnvLight()));
        needsReset |= ImGui::DragFloat("Rotation", &scene.skybox.rotation_angle, 0.2f, 0.0f, 360.0f, "%.1f", ImGuiSliderFlags_NoInput);

        ImGui::SeparatorText("Performance");
        const double frameMs = config.currFrameTime;
        const double fps = frameMs > 0.0 ? 1000.0 / frameMs : 0.0;
        ImGui::Text("Total frame time: %.3f ms (%.1f FPS)", frameMs, fps);

        if (config.backendType != Backend::cpu)
        {
            ImGui::Text("GPU time: %.3f ms", config.currGpuFrameTime);
        }
        ImGui::Text("Ray throughput: %.3f Mrays/s", rayThroughput/1e6);

        ImGui::Separator();
        if (ImGui::Button("Reset")) 
        {
            needsReset = true;
        }

        if (ImGui::Button("Save render"))
        {
            // create timestamp based file path
            std::filesystem::create_directories("renders");
            std::time_t now = std::time(nullptr);
            std::stringstream file_path;
            file_path << std::put_time(std::localtime(&now), "renders/render_%Y%m%d_%H%M%S.png");
            
            m_Renderer.saveFrame(file_path.str());
        }
    }
    ImGui::End();   // always call, even if Begin returned false

    if (needsReset)
        m_Renderer.reset();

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