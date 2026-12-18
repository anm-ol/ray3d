#pragma once 

#include <filesystem>
#include <string>
#include <vector>
#include <glm/glm.hpp>

#include "backend/render_backend.h"
#include "backend/opengl/compute_buffer.h"
#include "backend/opengl/compute_shader.h"
#include "backend/opengl/texture_register.h"
#include "backend/gpu_entities.h"

class OpenGLBackend : public RenderBackend 
{
public:
    OpenGLBackend(Scene& scene);

    void initBuffers();
    void loadScene();

    void render(bool accumulate) override;
    void reset() override;
    std::vector<glm::vec4> getPixels() override;

    void initQuery();
    void startQuery();
    void endQuery();
    void retrieveQuery();

private:
    ComputeShader shader;
    
    ComputeBuffer outputBuffer;
    ComputeBuffer accumBuffer;

    ComputeBuffer sphereBuffer;
    ComputeBuffer meshBuffer;
    ComputeBuffer bvhBuffer;
    ComputeBuffer triangleBuffer;
    ComputeBuffer materialBuffer;

    TextureRegister textureRegister;

    gpu_Scene g_scene;
    Scene& scene;

    int sampleCount = 0;
    const int LOCAL_SIZE = 16;

    GLuint renderQuery = 0;
    bool query_pending = false;
};