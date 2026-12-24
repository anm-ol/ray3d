#include "scene/scene.h"

#include <cmath>

using namespace std;

Scene::Scene()
{
    float ar = 9/16.0f;
    float f = 1.0f;
    // Very dim blue sky: keeps shadows from going pure black
    skybox.setTexture(glm::vec3(0.02f, 0.025f, 0.045f));
    cam = Camera(f, ar, 80, 800);

    materials.clear();
    entities.clear();

    // Material helpers, each returns the new material's ID
    auto surface = [&](glm::vec3 color, float metallic, float roughness)
    {
        materials.emplace_back(color, metallic, roughness);
        return static_cast<int>(materials.size()) - 1;
    };
    auto light = [&](glm::vec3 color, float strength)
    {
        materials.emplace_back(color, strength);
        return static_cast<int>(materials.size()) - 1;
    };

    int floorMat = surface({0.22f, 0.22f, 0.24f}, 0.0f, 0.35f);
    int marble   = surface({0.80f, 0.78f, 0.74f}, 0.0f, 0.25f);
    int silver   = surface({0.90f, 0.92f, 0.95f}, 1.0f, 0.05f);
    int gold     = surface({0.95f, 0.65f, 0.20f}, 1.0f, 0.18f);
    int copper   = surface({0.90f, 0.45f, 0.30f}, 1.0f, 0.30f);
    int red      = surface({0.75f, 0.03f, 0.03f}, 0.0f, 0.15f);
    int blue     = surface({0.03f, 0.15f, 0.75f}, 0.0f, 0.30f);
    int teal     = surface({0.02f, 0.45f, 0.45f}, 0.0f, 0.60f);
    int orange   = surface({0.90f, 0.30f, 0.03f}, 0.0f, 0.50f);
    int green    = surface({0.08f, 0.55f, 0.15f}, 0.0f, 0.40f);
    int purple   = surface({0.35f, 0.08f, 0.60f}, 0.0f, 0.10f);

    int warmLight = light({1.0f, 0.82f, 0.60f}, 10.0f);
    int coolLight = light({0.55f, 0.70f, 1.0f}, 6.0f);

    auto addSphere = [&](glm::vec3 center, float radius, int materialID)
    {
        auto sphere = std::make_shared<Sphere>(center, radius);
        sphere->materialID = materialID;
        entities.push_back(sphere);
    };

    // Half the edge length of cube.obj: 1.0 for a cube spanning -1..1,
    // 0.5 for one spanning -0.5..0.5
    const float CUBE_HALF = 1.0f;

    // "base" is the centre of the cube's bottom face, "size" is its edge length
    auto addCube = [&](glm::vec3 base, float size, float yaw, int materialID)
    {
        glm::vec3 pos = base + glm::vec3(0.0f, size * 0.5f, 0.0f);
        glm::vec3 rot(0.0f, yaw, 0.0f);
        glm::vec3 scale(size * 0.5f / CUBE_HALF);
        Transform transform(pos, rot, scale);

        auto cube = std::make_shared<Mesh>("assets/models/cube.obj", transform);
        cube->materialID = materialID;
        entities.push_back(cube);
    };

    // Ground
    addSphere({0.0f, -1000.0f, 0.0f}, 1000.0f, floorMat);

    // Centerpiece: silver sphere on a marble block
    addCube({0.0f, 0.0f, -2.0f}, 1.2f, 45.0f, marble);
    addSphere({0.0f, 2.0f, -2.0f}, 0.8f, silver);

    // Left: large glossy red sphere
    addSphere({-2.4f, 0.9f, -1.6f}, 0.9f, red);

    // Right: gold sphere on a blue cube
    addCube({2.4f, 0.0f, -1.7f}, 1.4f, 30.0f, blue);
    addSphere({2.4f, 1.85f, -1.7f}, 0.45f, gold);

    // Background blocks at different heights
    addCube({-2.2f, 0.0f, -4.5f}, 1.6f,  20.0f, teal);
    addCube({ 0.0f, 0.0f, -5.2f}, 1.0f, -10.0f, orange);
    addCube({ 2.0f, 0.0f, -4.8f}, 2.2f, -25.0f, gold);

    // Small foreground objects
    addCube({-1.2f, 0.0f, -0.2f}, 0.6f, 45.0f, green);
    addSphere({-0.25f, 0.35f, 0.3f}, 0.35f, purple);
    addSphere({ 0.60f, 0.25f, 0.5f}, 0.25f, copper);
    addCube({1.35f, 0.0f, 0.1f}, 0.4f, -20.0f, marble);

    const int palette[] = {red, orange, gold, green, teal, blue, purple};

    // Twisted tower on the left, topped with a silver sphere
    float height = 0.0f;
    for (int i = 0; i < 7; ++i)
    {
        float size = 0.9f - 0.08f * i;
        addCube({-4.2f, height, -3.2f}, size, 15.0f * i, palette[i]);
        height += size;
    }
    addSphere({-4.2f, height + 0.25f, -3.2f}, 0.25f, silver);

    // Stepped pyramid on the right: 3x3, 2x2, then 1
    const float block = 0.45f;
    for (int level = 0; level < 3; ++level)
    {
        int count = 3 - level;
        float start = -0.5f * (count - 1) * block;
        for (int x = 0; x < count; ++x)
            for (int z = 0; z < count; ++z)
                addCube({4.3f + start + x * block, level * block, -3.3f + start + z * block},
                        block, 0.0f, level % 2 == 0 ? marble : copper);
    }
    addSphere({4.3f, 3 * block + 0.22f, -3.3f}, 0.22f, gold);

    // Ring of beads around the centerpiece
    for (int i = 0; i < 16; ++i)
    {
        float angle = glm::radians(22.5f * i);
        addSphere({1.25f * std::cos(angle), 0.13f, -2.0f + 1.25f * std::sin(angle)},
                  0.13f, palette[i % 7]);
    }

    // Arch of metal spheres behind the main group
    for (int i = 0; i <= 16; ++i)
    {
        float angle = glm::radians(180.0f * i / 16);
        addSphere({3.6f * std::cos(angle), 0.25f + 3.6f * std::sin(angle), -6.3f},
                  0.25f, i % 2 == 0 ? gold : silver);
    }

    // Row of pillars at the back
    for (int i = 0; i < 7; ++i)
    {
        float x = -6.0f + 2.0f * i;
        for (int j = 0; j < 3; ++j)
            addCube({x, 0.6f * j, -7.8f}, 0.6f, 0.0f, marble);
        addSphere({x, 2.15f, -7.8f}, 0.35f, palette[i]);
    }

    // Extra foreground details
    addCube({-3.3f, 0.0f, -0.6f}, 0.7f, 25.0f, orange);
    addSphere({-3.3f, 0.95f, -0.6f}, 0.25f, silver);
    addSphere({-2.2f, 0.2f, 0.1f}, 0.2f, teal);
    addSphere({2.2f, 0.3f, -0.2f}, 0.3f, red);
    addCube({3.3f, 0.0f, -0.5f}, 0.5f, 35.0f, purple);

    // Warm key light and cool fill light
    addSphere({-3.0f, 5.0f,  0.0f}, 0.8f, warmLight);
    addSphere({ 4.0f, 3.5f, -3.0f}, 0.5f, coolLight);
}