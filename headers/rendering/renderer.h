#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <chrono>
#include <memory>
#include <filesystem>
#include <iostream>

#include "backend/shader.h"
#include "backend/render_backend.h"
#include "backend/cpu/cpu_backend.h"
#include "backend/opengl/opengl_backend.h"
#include "scene/scene.h"


// forward declare gui
class GUI;

class renderer
{
public:
    unsigned int VBO, VAO, texture;
    int width, height;

    float lastX, lastY;
    bool accumulate = true;

    GLFWwindow* window;
    Shader shader;

    Scene& scene;

    std::unique_ptr<RenderBackend> renderBackend;
    RenderConfig config;

    ~renderer();
    
    renderer(Scene& scene, RenderConfig config);
    void init_window();
    void render();
    void setupFrame();
    void onResize();
    void updateFrame();

    void processInput();

    void setBackend(Backend type);

    void reset();

    void saveFrame(const std::string& filename);

private:
    std::unique_ptr<GUI> m_Gui;  
};

void resizeCallback(GLFWwindow* window, int width, int height);

void mouseCallback(GLFWwindow* window, double xpos, double ypos);
