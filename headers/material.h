#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/random.hpp>

#include "texture.h"
#include <iostream>
template<typename T>
struct MaterialAttribute {
    T value{1};
    T strength{1};
    std::shared_ptr<Texture<T>> texture = nullptr;

    T evaluate(const glm::vec2& uv) const {
        auto result = texture ? texture->sample(uv[0], uv[1]) : value;
        return result * strength;
    }
};

struct Material
{
    MaterialAttribute<glm::vec3> albedo{glm::vec3(1)};
    MaterialAttribute<float> roughness{0.5f};
    MaterialAttribute<float> metallic{0.0f};
    MaterialAttribute<glm::vec3> emission{glm::vec3(0)};

    Material() = default;
    Material(glm::vec3 albedo, float metal, float rough): albedo{albedo}, metallic{metal}, roughness{rough} {} 
    Material(glm::vec3 emissiveColor, float emissiveStrength): emission{emissiveColor, glm::vec3(emissiveStrength)} {}
    
    void scatter(hitInfo& hit)
    {
        glm::vec3 orig;
        orig = hit.hitPoint + 0.01f*(hit.hitNormal);
        auto diffuseDir = glm::sphericalRand(1.0f) + hit.hitNormal;
        auto specularDir = glm::reflect(hit.r_in.dir, hit.hitNormal);

        float r = roughness.evaluate(hit.uv);
        // std::cout << roughness.texture->w << ", " << roughness.texture-> h << ", " <<roughness.texture->c << std::endl;

        auto outDir = glm::mix(specularDir, diffuseDir, r); 
        hit.r_out = ray(orig, outDir);  
    }
    // glm::vec3 emission() const{ return emissiveStrength*emissiveColor;}
};