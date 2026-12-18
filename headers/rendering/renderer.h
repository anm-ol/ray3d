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
    int texWidth, texHeight, nrChannels;
    int width, height;
    float aspect_ratio;

    float lastX, lastY;
    bool accumulate = true;

    float vertices[18] = {
    -1.0f, -1.0f, 0.0f,
    1.0f, -1.0f, 0.0f,
    -1.0f, 1.0f, 0.0f,
    1.0f, -1.0f, 0.0f,
    -1.0f, 1.0f, 0.0f,
    1.0f, 1.0f, 0.0f    
    };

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
    void updateFrame(const std::vector<glm::vec4>& pixels);

    void processInput();

    void setBackend(Backend type);

    void reset();

private:
    std::unique_ptr<GUI> m_gui;  
};

void mouseCallback(GLFWwindow* window, double xpos, double ypos);
