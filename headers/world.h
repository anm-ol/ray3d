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

    int num_samples, max_bounces;

    Camera cam;
    Skybox skybox;
    
    World();
};

