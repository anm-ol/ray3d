#include <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include "rendering/renderer.h"
#include "scene/scene.h"

// Adds the quad a,b,c,d as two triangles. List the corners counter-clockwise as
// seen from the side the surface should face: Triangle's normal is
// cross(b - a, c - a), and Material::scatter only bounces rays off that side.
static void addQuad(Scene& scene, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, uint32_t materialID)
{
    std::vector<Triangle> triangles;
    triangles.emplace_back(a, b, c);
    triangles.emplace_back(a, c, d);

    auto mesh = std::make_shared<Mesh>(std::move(triangles));
    mesh->materialID = materialID;

    scene.entities.push_back(mesh);
}

// Adds a closed box of the given full size, centred at `center`, rotated
// `yawDeg` about the Y axis. All faces point outward.
static void addBox(Scene& scene, glm::vec3 center, glm::vec3 size, float yawDeg, uint32_t materialID)
{
    glm::mat4 xf = glm::translate(glm::mat4(1.0f), center) *
                   glm::rotate(glm::mat4(1.0f), glm::radians(yawDeg), glm::vec3(0, 1, 0));
    glm::vec3 h = size * 0.5f;
    auto P = [&](float sx, float sy, float sz) {
        return glm::vec3(xf * glm::vec4(sx * h.x, sy * h.y, sz * h.z, 1.0f));
    };

    // Corner numbering matches models/cube.obj
    glm::vec3 c1 = P(-1, -1, -1), c2 = P(1, -1, -1), c3 = P(1, 1, -1), c4 = P(-1, 1, -1);
    glm::vec3 c5 = P(-1, -1,  1), c6 = P(1, -1,  1), c7 = P(1, 1,  1), c8 = P(-1, 1,  1);

    addQuad(scene, c1, c4, c3, c2, materialID); // -Z
    addQuad(scene, c5, c6, c7, c8, materialID); // +Z
    addQuad(scene, c1, c5, c8, c4, materialID); // -X
    addQuad(scene, c2, c3, c7, c6, materialID); // +X
    addQuad(scene, c1, c2, c6, c5, materialID); // -Y
    addQuad(scene, c4, c8, c7, c3, materialID); // +Y
}

// Replaces the scene's scene with a Cornell box.
//
// The room spans x,y in [-1, 1] and z in [0, 2]; its front face at z = 0 is
// open. The camera sits on the -Z side looking down +Z. With this camera's
// basis screen-left is +X, so the red wall is at x = +1 and the green wall at
// x = -1, matching the classic layout.
void setCornellBox(Scene& scene)
{
    scene.entities.clear();
    scene.materials.clear();
    // scene.skybox.setTexture("assets/skyboxes/kloofendal_48d_partly_cloudy_puresky_2k.hdr");
    scene.skybox.setTexture(glm::vec3(0));

    scene.cam = Camera(1.0f, 1.0f, 38.0f, 640);
    scene.cam.setPosition(glm::vec3(0.0f, 0.05f, -3.8f));

    enum : uint32_t { WHITE = 0, RED, GREEN, LIGHT, SHINY };
    scene.materials.push_back(Material(glm::vec3(0.73f), 0.0f, 1.0f));
    scene.materials.push_back(Material(glm::vec3(0.65f, 0.05f, 0.05f), 0.0f, 1.0f));
    scene.materials.push_back(Material(glm::vec3(0.12f, 0.45f, 0.15f), 0.0f, 1.0f));
    scene.materials.push_back(Material(glm::vec3(1.0f, 0.9f, 0.75f), 4.0f));
    scene.materials.push_back(Material(glm::vec3(0.7f), 0.95f, 0.01f)); // polished metal
    
    // Room walls, all facing inward.
    addQuad(scene, {-1, -1, 0}, {-1, -1, 2}, { 1, -1, 2}, { 1, -1, 0}, WHITE); // floor,   normal +Y
    addQuad(scene, {-1,  1, 0}, { 1,  1, 0}, { 1,  1, 2}, {-1,  1, 2}, WHITE); // ceiling, normal -Y
    addQuad(scene, {-1, -1, 2}, {-1,  1, 2}, { 1,  1, 2}, { 1, -1, 2}, WHITE); // back,    normal -Z
    addQuad(scene, { 1, -1, 0}, { 1, -1, 2}, { 1,  1, 2}, { 1,  1, 0}, RED);   // left,    normal -X
    addQuad(scene, {-1, -1, 0}, {-1,  1, 0}, {-1,  1, 2}, {-1, -1, 2}, GREEN); // right,   normal +X

    // Area light just below the ceiling, facing down.
    const float ly = 0.98f, ls = 0.24f;
    addQuad(scene, {-ls, ly, 1 - ls}, {ls, ly, 1 - ls}, {ls, ly, 1 + ls}, {-ls, ly, 1 + ls}, LIGHT);

    Transform t(
        glm::vec3(0.0f,-0.30f, 0.98f),
        glm::vec3(0, -45, 0),
        glm::vec3(0.6f)
    ); 

    Material mat{};
    mat.materialType = MaterialType::Glass;
    mat.ior = 1.0f;
    mat.roughnessFactor = 0.0f;
    mat.absorptionFactor = glm::vec3(0.2, 0.3, 1);
    mat.absorptionStrength = glm::vec3(0.8f);
    scene.materials.push_back(mat);

    // auto m = std::make_shared<Mesh>("assets/models/Dragon_800K.obj", t);
    auto s = std::make_shared<Sphere>(glm::vec3(0.0f), 0.6f);
    s->materialID = 5;
    scene.entities.push_back(s);
}

int main()
{
    Scene scene = Scene();
    // setCornellBox(scene);

    RenderConfig config{};
    config.backendType = Backend::opengl;

    renderer renderer(scene, config);
    renderer.render();

    return 0;
}
