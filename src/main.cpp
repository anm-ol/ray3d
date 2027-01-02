#include "rendering/renderer.h"
#include "scene/scene.h"

int main()
{
    Scene scene = Scene::loadScene("assets/scenes/cornell_box.yaml");

    RenderConfig config{};
    config.backendType = Backend::opengl;

    renderer renderer(scene, config);
    renderer.render();

    return 0;
}
