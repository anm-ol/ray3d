#pragma once 

#include <filesystem>
#include <string>
#include <vector>
#include <optional>
#include <glm/glm.hpp>

#include "backend/render_backend.h"
#include "backend/opengl/compute_buffer.h"
#include "backend/opengl/compute_shader.h"
#include "backend/opengl/texture_register.h"
#include "backend/gpu_entities.h"

class OpenGLBackend : public RenderBackend 
{
public:
    OpenGLBackend(Scene& scene, RenderConfig& config);

    void initBuffers();
    void loadScene();

    void render(bool accumulate) override;
    void reset() override;
    void resize(int width, int height) override;

    void initQuery(GLuint& queryId);
    void startQuery(GLuint& queryId, bool& isPending);
    void endQuery(bool& isPending);
    std::optional<GLuint64> getQueryResult(GLuint& queryId, bool& isPending);

private:
    gpu_Scene g_scene;
    int dispatches = 0;
    ComputeShader shader;

    ComputeBuffer accumBuffer;
    ComputeBuffer sphereBuffer;
    ComputeBuffer meshBuffer;
    ComputeBuffer bvhBuffer;
    ComputeBuffer triangleBuffer;
    ComputeBuffer materialBuffer;
    ComputeBuffer rayCountBuffer;

    TextureRegister textureRegister;

    const int LOCAL_SIZE = 16;

    GLuint frameTimeQuery = 0;
    bool query_pending = false;
};