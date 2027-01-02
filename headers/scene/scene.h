#pragma once

#include <vector>
#include <memory>
#include <random>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/string_cast.hpp>

#include <yaml-cpp/yaml.h>

#include "core/entity.h"
#include "core/texture.h"
#include "scene/camera.h"
#include "scene/skybox.h"

class Scene
{
public:
    std::vector<std::shared_ptr<Entity>> entities;
    std::vector<Material> materials;
    
    Camera cam;
    Skybox skybox;
    
    Scene() = default;

    static Scene loadScene(const std::string& file_path);
};

