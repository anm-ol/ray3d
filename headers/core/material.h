#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/random.hpp>

#include "core/texture.h"

enum class MaterialType
{
    Diffuse = 0,
    Glass = 1,
    Emissive = 2,
};

struct Material
{
    glm::vec3 baseColorFactor{1.0f};
    float metallicFactor = 0.0f;
    float roughnessFactor = 1.0f;
    glm::vec3 emissiveFactor{0.0f};
    float emissiveStrength = 1.0f;

    float ior = 1.0f;
    glm::vec3 absorptionFactor{0.0f};
    glm::vec3 absorptionStrength{0.0f};
    MaterialType materialType = MaterialType::Diffuse;

    std::shared_ptr<Texture> baseColorTexture;
    std::shared_ptr<Texture> metallicTexture;
    std::shared_ptr<Texture> roughnessTexture;
    std::shared_ptr<Texture> emissiveTexture;

    Material() = default;
    Material(glm::vec3 albedo, float metal, float rough): baseColorFactor(albedo), metallicFactor(metal), roughnessFactor(rough) {} 
    Material(glm::vec3 emissiveColor, float emissiveStrength): emissiveFactor(emissiveColor), emissiveStrength(emissiveStrength) {}

    glm::vec3 getBaseColor(const glm::vec2& uv) const
    {
        glm::vec3 out = baseColorFactor;
        if (baseColorTexture)
            out *= glm::vec3(baseColorTexture->sample(uv.x, uv.y));
        return out;
    }

    float getMetallic(const glm::vec2& uv) const
    {   
        int metallicChannel = 0;
        float out = metallicFactor;
        if (metallicTexture)
            out *= metallicTexture->sample(uv.x, uv.y)[metallicChannel];
        return out;
    }

    float getRoughness(const glm::vec2& uv) const
    {   
        int roughnessChannel = 0;
        float out = roughnessFactor;
        if (roughnessTexture)
            out *= roughnessTexture->sample(uv.x, uv.y)[roughnessChannel];
        return out;
    }

    glm::vec3 getEmission(const glm::vec2& uv) const
    {
        glm::vec3 out = emissiveFactor * emissiveStrength;
        if (emissiveTexture)
            out *= glm::vec3(emissiveTexture->sample(uv.x, uv.y));
        return out;
    }
    
    void scatter(hitInfo& hit)
    {
        glm::vec3 orig;
        orig = hit.hitPoint + 0.01f*(hit.hitNormal);
        auto diffuseDir = glm::sphericalRand(1.0f) + hit.hitNormal;
        auto specularDir = glm::reflect(hit.r_in.dir, hit.hitNormal);

        float roughness = getRoughness(hit.uv);

        auto outDir = glm::mix(specularDir, diffuseDir, roughness); 
        hit.r_out = ray(orig, outDir);  
    }

    void glass(hitInfo& hit)
    {
        glm::vec3 I = glm::normalize(hit.r_in.dir);
        glm::vec3 N = glm::normalize(hit.hitNormal);

        float ior = 1.5f;
        float eta = 1.0f / ior;

        float cosTheta = glm::dot(-I, N);

        // Ray is exiting the glass
        if (cosTheta < 0.0f)
        {
            N = -N;
            eta = ior;
            cosTheta = -cosTheta;
        }

        cosTheta = glm::clamp(cosTheta, 0.0f, 1.0f);

        glm::vec3 reflected = glm::reflect(I, N);
        glm::vec3 refracted = glm::refract(I, N, eta);

        // Schlick approximation
        float r0 = (1.0f - ior) / (1.0f + ior);
        r0 *= r0;

        float fresnel = r0 + (1.0f - r0) *
                        pow(1.0f - cosTheta, 5.0f);

        // Total internal reflection
        if (glm::dot(refracted, refracted) < 0.0001f ||
            glm::linearRand(0.0f, 1.0f) < fresnel)
        {
            hit.r_out = ray(
                hit.hitPoint + N * 0.001f,
                reflected
            );
        }
        else
        {
            hit.r_out = ray(
                hit.hitPoint - N * 0.001f,
                refracted
            );
        }
    }
};