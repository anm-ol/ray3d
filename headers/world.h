#pragma once
#include <vector>
#include <memory>
#include "entity.h"
#include "camera.h"
#include "skybox.h"
#include "texture.h"

class World
{
public:
    std::vector<std::shared_ptr<Entity>> entities;
    std::vector<Material> materials;
    std::vector<glm::vec4> pixels;
    std::vector<glm::vec4> accumPixels;
    int sampleCount;

    int num_samples, max_bounces;

    Camera cam;
    Skybox skybox;
    
    World();
    glm::vec3 trace(ray& r, int max_bounces);
    bool ray_hit(ray& r, hitInfo& hit, uint32_t& entityID);
    void sampleRays(bool accumulate);

};

