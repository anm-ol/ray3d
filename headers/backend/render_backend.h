#pragma once

#include "rendering/render_options.h"
#include "scene/scene.h"

struct RenderConfig
{   
    int init_width = 600, int_height = 800;
    int max_bounces = 3;
    int num_samples = 2;

    double currFrameTime = 0.0;
    double currGpuFrameTime = 0.0;

    Backend backendType = Backend::opengl;
    DebugMode debug_mode = DebugMode::none;
};

class RenderBackend
{
public:
    RenderBackend(Scene& scene, RenderConfig& config)
        : scene(scene), config(config) {}
    virtual ~RenderBackend() = default;
    virtual void render(bool accumulate) = 0;
    virtual void reset() = 0; // reset accumulation

    virtual std::vector<glm::vec4> getPixels() = 0;

protected:
    Scene& scene;
    RenderConfig& config;
    
    int sampleCount = 0;
};