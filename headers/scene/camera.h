#pragma once

#include <glm/gtc/random.hpp>
#include <glm/glm.hpp>
#include <vector>

#include "core/ray.h"

class Camera
{
public:
    float vfov, focal_length, aspect_ratio, viewport_width, viewport_height;
    float pixelWidth, pixelHeight;

    float pitch, yaw;
    bool antialiasing;
    glm::vec3 pixelX, pixelY;
    int image_height, image_width;


    glm::vec3 position, focal_center;
    glm::vec3 frontDir, upDir;
    
    Camera() =  default;
    Camera(float focal_length, float ar, float vfov, int image_height);

    void setPosition(glm::vec3 pos);
    void setOrientation();
    void processCameraMovement(float xoffset, float yoffset);

    void updateViewport();
    void resize(int width, int height);

    ray getRay(int width, int height);
};
