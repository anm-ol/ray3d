#pragma once

#include "scene/scene.h"

enum class Backend { cpu, opengl, metal, cuda};

class RenderBackend
{
public:
    virtual ~RenderBackend() = default;
    virtual void render(bool accumulate) = 0;
    virtual void reset() = 0; // reset accumulation

    virtual std::vector<glm::vec4> getPixels() = 0;
};