#include "scene/camera.h"
#include <iostream>
#define PI 3.14159

glm::vec3 eulerAngleToDir(float pitch, float yaw)
{
    glm::vec3 direction;
    direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.y = sin(glm::radians(pitch));
    direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

    return direction;
}

Camera::Camera(float f, float ar, float vfov, int image_height) 
: focal_length(f), aspect_ratio(ar), vfov(glm::radians(vfov)), image_height(image_height)
{
    position = glm::vec3(0, 0, -2);

    pitch = 0;
    yaw = 90;
    frontDir = eulerAngleToDir(pitch, yaw);
    upDir = eulerAngleToDir(pitch + 90, yaw);
    antialiasing = true;

    image_width = (int)image_height * aspect_ratio;

    setOrientation();
    updateViewport();
} 

void Camera::setPosition(glm::vec3 pos)
{   
    auto offset = pos - position;
    position = pos;
    focal_center += offset;
  
    updateViewport();
}

void Camera::setOrientation()
{
    focal_center = position + glm::normalize(frontDir) * focal_length;
    updateViewport();
}

void Camera::processCameraMovement(float xoffset, float yoffset)
{

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    this->yaw   += xoffset;
    this->pitch += yoffset;

    if(pitch > 89.0f)
        pitch = 89.0f;
    if(pitch < -89.0f)
        pitch = -89.0f;

    frontDir = eulerAngleToDir(pitch, yaw);
    upDir = eulerAngleToDir(pitch + 90, yaw);
    
    setOrientation();
}

void Camera::updateViewport()
{
    viewport_height = 2.0f * glm::tan(vfov/2.0f) * focal_length; //applying vertical FOV
    viewport_width = viewport_height * aspect_ratio; // applying aspect ratio

    pixelWidth = viewport_width / image_width;
    pixelHeight = viewport_height / image_height;
    std::cout << pixelWidth << "," << pixelHeight << '\n';
    pixelX = glm::normalize(glm::cross(focal_center - position, upDir)) * pixelWidth;
    pixelY = glm::normalize(glm::cross(pixelX, focal_center - position)) * pixelHeight;
}

void Camera::resize(int width, int height)
{
    if (width <= 0 || height <= 0) return;
    
    image_width = width;
    image_height = height;
    aspect_ratio = (float)width / height;
    updateViewport();
}

ray Camera::getRay(int width, int height)
{   
    using namespace glm;

    float xoffset = glm::linearRand(-1.0f, 1.0f)/2;
    float yoffset = glm::linearRand(-1.0f, 1.0f)/2;
    
    float h = antialiasing ? (float)height + yoffset : (float)height;
    float w = antialiasing ? (float)width + xoffset : (float)width;

    auto cornerPos = focal_center + (float)image_height/2 * pixelY - (float)image_width/2 * pixelX;
    auto pixelPos = cornerPos - h * pixelY + w * pixelX;
    return ray(position, pixelPos - position);
}



