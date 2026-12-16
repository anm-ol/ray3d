#include "world.h"
#include <random>
#include <iostream>
#include <string>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/string_cast.hpp>

using namespace std;

World::World()
{
// default world setup, should probably add stuff later to 
// actually init attributes of the world

    float ar = 9/16.0f;
    float f = 1.0f;
    skybox.setTexture("models/kloofendal_48d_partly_cloudy_puresky_2k.hdr");
    cam = Camera(f, ar, 80, 512);

    Material mat;
    mat = Material(glm::vec3(0.6f, 0.0f, 0.0f), 0, 0.0f);
    materials.push_back(mat);
    mat = Material(glm::vec3(1.0f), 1, 0.0f);
    materials.push_back(mat); 
    mat = Material(glm::vec3(0.8f, 0.8f, 0.7f), 1, 0.01f);
    materials.push_back(mat);
    mat = Material(glm::vec3(0.7f, 0.02f, 0.02f), 1, 0.01f);
    materials.push_back(mat); 
    mat = Material(glm::vec3(1.0f), 10.0f);
    materials.push_back(mat); 

    // Spheres
    auto s0 = std::make_shared<Sphere>(glm::vec3(2, 42, 2), 40.0f);
    s0->materialID = 0;
    // entities.push_back(s0);

    auto s1 = std::make_shared<Sphere>(glm::vec3(2, 1, -0.2f), 1.0f);
    s1->materialID = 4;
    entities.push_back(s1);

    auto s2 = std::make_shared<Sphere>(glm::vec3(2, -41, 2), 40.0f);
    s2->materialID = 2;
    entities.push_back(s2);

    auto s3 = std::make_shared<Sphere>(glm::vec3(-1.5f, 1, -1.0f), 0.5f);
    s3->materialID = 3;
    entities.push_back(s3);
}