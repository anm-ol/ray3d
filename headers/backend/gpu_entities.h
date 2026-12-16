#pragma once

#include <glm/glm.hpp>
#include "world.h"

struct gpu_Sphere {
    glm::vec4 centerRadius;
    glm::uvec4 materialID;
};

struct gpu_Material {
    glm::vec4 baseColor;
    glm::vec4 emission;
    glm::vec4 metallicRoughness;
};

std::pair<std::vector<gpu_Sphere>, std::vector<gpu_Material>>
inline packScene(World& world) 
{
    std::vector<gpu_Sphere> spheres;
    std::vector<gpu_Material> materials;

    for (const auto& entity : world.entities)
    {
        auto sphere = dynamic_cast<const Sphere*>(entity.get());
        gpu_Sphere g_sphere{};

        g_sphere.centerRadius = glm::vec4(sphere->center, sphere->radius);
        g_sphere.materialID.x = sphere->materialID;

        spheres.push_back(g_sphere);
    }

    for (const auto& material : world.materials)
    {
        gpu_Material g_mat{};
        g_mat.baseColor = glm::vec4(material.baseColorFactor, 1.0f);
        g_mat.emission = glm::vec4(material.emissiveFactor * material.emissiveStrength, 0.0f);
        g_mat.metallicRoughness = glm::vec4(
            0.0f,
            material.roughnessFactor,
            material.metallicFactor,
            0.0f
        );

        materials.push_back(g_mat);
    }

    return {spheres, materials};
}