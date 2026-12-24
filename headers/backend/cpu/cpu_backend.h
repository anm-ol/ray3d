#pragma once

#include <vector>
#include <glm/glm.hpp>

#include "backend/render_backend.h"

class CPUBackend : public RenderBackend
{
public:
    CPUBackend(Scene& scene, RenderConfig& config);

    void render(bool accumulate) override;
    void reset() override;
    void resize(int width, int height) override;

    void* getPixels() override;

private:
    std::vector<glm::vec4> pixels;
    std::vector<glm::vec4> accumPixels;

    bool ray_hit(ray& r, hitInfo& hit, uint32_t& entityID);
    glm::vec3 trace(ray& r, int max_bounces);
};