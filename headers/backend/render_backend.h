#pragma once

#include "rendering/render_options.h"
#include "scene/scene.h"

struct RenderConfig
{   
    int init_width = 600, init_height = 800;
    int max_bounces = 3;
    int num_samples = 2;

    double currFrameTime = 0.0;
    double currGpuFrameTime = 0.0;
    double totalRayCount = 0;

    int triangleTestsClamp = 50;
    int boxTestsClamp = 100;

    Backend backendType = Backend::opengl;
    DebugMode debugMode = DebugMode::none;
};

class RenderBackend
{
public:
    RenderBackend(Scene& scene, RenderConfig& config)
        : scene(scene), config(config) {}
    virtual ~RenderBackend() = default;
    virtual void render(bool accumulate) = 0;
    virtual void reset() = 0; // reset accumulation
    virtual void resize(int width, int height) = 0;

    virtual void* getPixels() { return nullptr; }

protected:
    Scene& scene;
    RenderConfig& config;
    
    int sampleCount = 0;
};