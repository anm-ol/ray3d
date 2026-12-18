#pragma once

#include <vector>
#include <glm/glm.hpp>

#include "backend/render_backend.h"

class CPUBackend : public RenderBackend
{
public:
    CPUBackend(Scene& scene);

    void render(bool accumulate) override;
    void reset() override;

    std::vector<glm::vec4> getPixels() override;

private:
    Scene& scene;

    std::vector<glm::vec4> pixels;
    std::vector<glm::vec4> accumPixels;

    int sampleCount = 0;

    bool ray_hit(ray& r, hitInfo& hit, uint32_t& entityID);
    glm::vec3 trace(ray& r, int max_bounces);
};