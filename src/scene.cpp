#include "scene.h"

#include <random>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/string_cast.hpp>

using namespace std;

Scene::Scene()
{
    float ar = 9/16.0f;
    float f = 1.0f;
    // skybox.setTexture("models/kloofendal_48d_partly_cloudy_puresky_2k.hdr");
    // skybox.setTexture(glm::vec3(0));
    cam = Camera(f, ar, 80, 512);

       materials.clear();

    // 0: Red, slightly rough
    materials.emplace_back(
        glm::vec3(0.8f, 0.025f, 0.015f), 0.0f, 0.35f
    );

    // 1: Gold metal
    materials.emplace_back(
        glm::vec3(0.95f, 0.65f, 0.2f), 1.0f, 0.2f
    );

    // 2: Silver metal
    materials.emplace_back(
        glm::vec3(0.85f, 0.9f, 1.0f), 1.0f, 0.08f
    );

    // 3: Blue diffuse
    materials.emplace_back(
        glm::vec3(0.025f, 0.15f, 0.8f), 0.0f, 0.25f
    );

    // 4: Green diffuse
    materials.emplace_back(
        glm::vec3(0.05f, 0.65f, 0.18f), 0.0f, 0.5f
    );

    // 5: White rough surface
    materials.emplace_back(
        glm::vec3(0.8f, 0.8f, 0.8f), 0.0f, 0.9f
    );

    // 6: Emissive material
    materials.emplace_back(glm::vec3(1.0f), 8.0f);

    entities.clear();

    auto addSphere = [&](glm::vec3 center, float radius, int materialID)
    {
        auto sphere = std::make_shared<Sphere>(center, radius);
        sphere->materialID = materialID;
        entities.push_back(sphere);
    };

    // Large ground
    addSphere(glm::vec3(0.0f, -1000.0f, 0.0f), 1000.0f, 5);

    // Main material showcase
    addSphere(glm::vec3(-2.0f, 1.0f, -2.0f), 1.0f, 0);
    addSphere(glm::vec3( 0.0f, 1.0f, -2.0f), 1.0f, 1);
    addSphere(glm::vec3( 2.0f, 1.0f, -2.0f), 1.0f, 2);

    // Smaller colored objects
    addSphere(glm::vec3(-1.0f, 0.5f, 0.0f), 0.5f, 3);
    addSphere(glm::vec3( 1.0f, 0.5f, 0.0f), 0.5f, 4);

    // Emissive light sphere
    addSphere(glm::vec3(0.0f, 5.0f, -2.0f), 0.7f, 6);

    glm::vec3 pos1{0, 0.2, 1};
    glm::vec3 rot1{0, -90, 0};
    glm::vec3 scale1{0.3};
    Transform trans(pos1, rot1, scale1);

    Material mat{};
    mat.baseColorTexture = std::make_shared<Texture>("models/scene/Base.png");
    // mat.roughnessTexture = std::make_shared<Texture>("models/tool_cart_rough_1k.png");
    mat.emissiveTexture = std::make_shared<Texture>("models/scene/emissiveMap1.png");
    mat.emissiveFactor = glm::vec3(0.7, 0, 0.2);
    mat.emissiveStrength = 100;
    materials.push_back(mat);

    std::shared_ptr<Mesh> mesh2 = std::make_shared<Mesh>("models/scene/scene.obj", trans);
    mesh2->materialID = 7;
    entities.push_back(mesh2);
}