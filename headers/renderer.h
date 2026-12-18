#pragma once

#include <memory>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "shader.h"
#include "scene.h"

#include "backend/render_backend.h"
#include "backend/cpu/cpu_backend.h"
#include "backend/opengl/opengl_backend.h"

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

    ~renderer();
    
    renderer(Scene& scene, Backend type, int width, int height);
    void init_window();
    void render();
    void setupFrame();
    void onResize();
    void updateFrame(const std::vector<glm::vec4>& pixels);

    void processInput();
};

void mouseCallback(GLFWwindow* window, double xpos, double ypos);
