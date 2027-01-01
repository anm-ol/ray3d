#pragma once

#include "backend/cpu/cpu_backend.h"

CPUBackend::CPUBackend(Scene &scene, RenderConfig& config) : RenderBackend(scene, config)
{
    reset();
}

void CPUBackend::render(bool accumulate)
{      
    if (!accumulate)
        reset();

    Camera& cam = scene.cam;

    // reset ray count
    config.totalRayCount = 0;

    for(int heightIndex = 0; heightIndex < cam.image_height; heightIndex++)
    {
        for(int widthIndex = 0; widthIndex < cam.image_width; widthIndex++)
        {
            int i = heightIndex * cam.image_width + widthIndex;
            glm::vec4 pixelColor = glm::vec4(0);

            for(int j = 0; j < config.num_samples; j++)
            {
                ray r = cam.getRay(widthIndex, heightIndex);
                pixelColor += glm::vec4(trace(r, config.max_bounces), 1.0);
            }

            pixelColor /= float(config.num_samples);
            pixelColor.w = 1.0;

            if (accumulate)
            {
                accumPixels[i] += pixelColor; 
                pixels[i] = accumPixels[i]/(float)sampleCount;
            }
            else
            {
                accumPixels[i] = glm::vec4(0, 0, 0, 0);
                pixels[i] = pixelColor;
            }
        }
    }

    sampleCount++;
}

void CPUBackend::reset() 
{
    size_t new_size = scene.cam.image_width * scene.cam.image_height;
    pixels.assign(new_size, glm::vec4(0.0,0,0,1));
    accumPixels.assign(new_size, glm::vec4(0.0,0,0,1));
    sampleCount = 0;
}

void CPUBackend::resize(int width, int height)
{
    accumPixels.resize(width * height);
    pixels.resize(width * height);
    sampleCount = 0;
}

void* CPUBackend::getPixels()
{
    return pixels.data();
}

bool CPUBackend::ray_hit(ray& r, hitInfo& hit, uint32_t& entityID)
{
    float last_t;
    for(size_t i = 0; i 
        < scene.entities.size(); i++)
    {   
        last_t = hit.closest_t;
        auto& e = scene.entities[i];
        if(e->ray_hit(r, hit))
        {
            if(last_t != hit.closest_t)
            {    
                entityID = i;
                last_t = hit.closest_t;
            }
        }
    }
    if(hit.closest_t == INFINITY)
        return false;
    return true;
}

 glm::vec3 CPUBackend::trace(ray& r, int max_bounces)
{   
    hitInfo hit(r);
    glm::vec3 inLight(0, 0, 0);

    config.totalRayCount++;
    
    for(int numBounce = 0; numBounce < max_bounces; numBounce++)
    {       
        uint32_t closestEntity; 
        if(!ray_hit(hit.r_in, hit, closestEntity))
        {
            inLight += scene.skybox.sampleColor(hit.r_in.dir) * hit.rayColor;
            return inLight;

        }  
        auto materialID = scene.entities[closestEntity]->materialID;
        auto& material = scene.materials[materialID];

        // Evaluate material properties at the intersection UV
        glm::vec3 albedo = material.getBaseColor(hit.uv);
        glm::vec3 emission = material.getEmission(hit.uv);
        material.scatter(hit);

        if (config.debugMode == DebugMode::normals)
            return hit.hitNormal * 0.5f + 0.5f;
        if (config.debugMode == DebugMode::albedo)
            return albedo;
        if (config.debugMode == DebugMode::uv)
            return glm::vec3(hit.uv, 0);
        if (config.debugMode == DebugMode::depth)
            return glm::vec3(1.0 / (1.0 + hit.closest_t));
        if (config.debugMode == DebugMode::box_tests)
            return glm::vec3(0);
        if (config.debugMode == DebugMode::triangle_tests)
            return glm::vec3(0);
        if (config.debugMode == DebugMode::combined_tests)
        {
            return glm::vec3(0);
        }

        inLight += emission * hit.rayColor;
        hit.rayColor *= albedo;
        hit = hitInfo(hit.r_out, hit.rayColor);
    }
    return inLight;
}