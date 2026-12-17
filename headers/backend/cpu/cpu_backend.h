#pragma once

#include <glm/glm.hpp>
#include "backend/render_backend.h"

class CPUBackend : public RenderBackend
{   
public:
    CPUBackend(World& world) : world(world) { reset(); }

    void render(bool accumulate) override
    {      
        sampleCount++;
        Camera& cam = world.cam;

        for(int heightIndex = 0; heightIndex < cam.image_height; heightIndex++)
        {
            for(int widthIndex = 0; widthIndex < cam.image_width; widthIndex++)
            {
                int i = heightIndex * cam.image_width + widthIndex;
                ray r = cam.getRay(widthIndex, heightIndex);
                glm::vec4 pixelColor = glm::vec4(0);
                for(int j=0; j<world.num_samples; j++)
                    pixelColor += glm::vec4(trace(r, world.max_bounces), 1.0);

                pixelColor /= float(world.num_samples);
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
        if (!accumulate)
            sampleCount = 0;
    }

    void reset() override
    {
        size_t new_size = world.cam.image_width * world.cam.image_height;
        pixels.assign(new_size, glm::vec4(0.0,0,0,1));
        accumPixels.assign(new_size, glm::vec4(0.0,0,0,1));
        sampleCount = 0;
    }

    std::vector<glm::vec4> getPixels() override { return pixels; }

private:
    World& world;
    std::vector<glm::vec4> pixels;
    std::vector<glm::vec4> accumPixels;

    int sampleCount = 0;

    bool ray_hit(ray& r, hitInfo& hit, uint32_t& entityID)
    {
        float last_t;
        for(size_t i = 0; i< world.entities.size(); i++)
        {   
            last_t = hit.closest_t;
            auto e = world.entities[i];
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

    glm::vec3 trace(ray& r, int max_bounces)
    {
        hitInfo hit(r);
        glm::vec3 inLight(0, 0, 0);

        for(int numBounce = 1; numBounce <= max_bounces; numBounce++)
        {       
            uint32_t closestEntity; 
            if(!ray_hit(hit.r_in, hit, closestEntity))
            {
                inLight += world.skybox.sampleColor(hit.r_in.dir) * hit.rayColor;
                return inLight;

            }  
            auto materialID = world.entities[closestEntity]->materialID;
            auto material = world.materials[materialID];

            // Evaluate material properties at the intersection UV
            glm::vec3 albedo = material.getBaseColor(hit.uv);
            glm::vec3 emission = material.getEmission(hit.uv);
            material.scatter(hit);

            inLight += emission * hit.rayColor;
            hit.rayColor *= albedo;
            hit = hitInfo(hit.r_out, hit.rayColor);
        }
        return inLight;
    }
};
