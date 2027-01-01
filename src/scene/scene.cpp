#include "scene/scene.h"

#include <cmath>

using namespace std;

Scene::Scene()
{
    // skybox.setTexture("assets/skyboxes/kloofendal_48d_partly_cloudy_puresky_2k.hdr");
    skybox.envLight = glm::vec3(0.08f, 0.10f, 0.14f);
    cam = Camera(1.0f, 9.0f / 16.0f, 45.0f, 800);
    cam.setPosition(glm::vec3(0.0f, 0.35f, -4.0f));

    materials.emplace_back(glm::vec3(1), 10);
    auto s0 = std::make_shared<Sphere>(glm::vec3(1.0f, 2.0f, 0.0f), 0.45f);
    s0->materialID = 0;
    entities.push_back(s0);

    materials.emplace_back(glm::vec3(0.55f, 0.58f, 0.62f), 0.0f, 0.8f);
    auto addGlassMaterial = [&](const glm::vec3& absorption) {
        Material glass{};
        glass.materialType = MaterialType::Glass;
        glass.ior = 1.5f;
        glass.roughnessFactor = 0.0f;
        glass.absorptionFactor = absorption;
        glass.absorptionStrength = glm::vec3(1.0f);
        materials.push_back(glass);
        return static_cast<uint32_t>(materials.size() - 1);
    };

    const uint32_t redGlass = addGlassMaterial({0.02f, 0.8f, 0.8f});
    const uint32_t greenGlass = addGlassMaterial({0.8f, 0.02f, 0.8f});
    const uint32_t blueGlass = addGlassMaterial({0.8f, 0.8f, 0.02f});
    const uint32_t yellowGlass = addGlassMaterial({0.02f, 0.02f, 0.8f});

    auto floor = std::make_shared<Sphere>(glm::vec3(0.0f, -1001.0f, 0.0f), 1000.0f);
    floor->materialID = 1;
    entities.push_back(floor);

    const float sphereRadius = 0.42f;
    const float sphereY = -1.0f + sphereRadius;
    const glm::vec3 positions[] = {
        {-1.2f, sphereY, 0.0f},
        {-0.4f, sphereY, 0.0f},
        { 0.4f, sphereY, 0.0f},
        { 1.2f, sphereY, 0.0f}
    };
    const uint32_t glassMaterials[] = {redGlass, greenGlass, blueGlass, yellowGlass};
    for (int i = 0; i < 4; ++i)
    {
        auto sphere = std::make_shared<Sphere>(positions[i], sphereRadius);
        sphere->materialID = glassMaterials[i];
        entities.push_back(sphere);
    }

    Material mat{};
    mat.materialType = MaterialType::Glass;
    mat.ior = 1.5f;
    mat.absorptionFactor = glm::vec3(0.8f, 0.8f, 0.8f);
    mat.absorptionStrength = glm::vec3(0.8f);
    mat.roughnessFactor = 0.0f;
    materials.push_back(mat);
    
    // Continue the original row into an open triangle of same-size balls.
    const float rackSpacing = sphereRadius * 2.0f;
    const uint32_t rackMaterials[] = {redGlass, greenGlass, blueGlass, yellowGlass};
    for (int row = 1; row < 4; ++row)
    {
        for (int col = 0; col <= row; ++col)
        {
            const float x = (col - row * 0.5f) * rackSpacing;
            const float z = row * rackSpacing * 0.8660254f;
            auto sphere = std::make_shared<Sphere>(glm::vec3(x, sphereY, z), sphereRadius);
            sphere->materialID = rackMaterials[(row + col) % 4];
            entities.push_back(sphere);
        }
    }
}
