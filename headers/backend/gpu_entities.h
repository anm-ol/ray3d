#pragma once

#include <glm/glm.hpp>
#include <unordered_map>
#include <vector>

#include "scene.h"
#include "bvh.h"


struct gpu_Sphere 
{
    glm::vec4 centerRadius;
    glm::uvec4 materialID;
};

struct gpu_Triangle
{
    glm::vec4 vertices[3];
    glm::vec4 normals[3]; // xyz = normal, w = hasNormals (0 or 1)
    glm::vec4 uvs[3];
};

struct gpu_Mesh
{
    glm::ivec4 data; 
    // x = startIdx
    // y = count
    // z = matID
    // w = rootNodeIdx (-1 for no bvh)

    glm::mat4 model;
    glm::mat4 invModel;
};

struct gpu_BVHNode
{
    glm::vec4 min;
    glm::vec4 max;
    glm::ivec4 data;

    // x = left child
    // y = right child
    // z = first triangle
    // w = triangle count
};

struct gpu_Material 
{
    glm::vec4 baseColor; // xyz = baseColor
    glm::vec4 emission; // xyz = emission, w = strength 
    glm::vec4 metallicRoughness; // y = roughness, z = metallic
    
    glm::ivec4 textureIDs;
    // x = baseColor
    // y = roughness
    // z = metallic
    // w = emissive
};

struct gpu_Scene
{
    std::vector<gpu_Sphere> spheres;
    std::vector<gpu_Mesh> meshes;
    std::vector<gpu_Triangle> triangles;
    std::vector<gpu_BVHNode> bvhNodes;
    std::vector<gpu_Material> materials;
    std::vector<Texture*> textures;
    std::unordered_map<const Texture*, int> textureMap;
    int skyBoxTextureId = -1;
};

inline int registerTexture(gpu_Scene& scene, Texture* texture)
{
    if (!texture || texture->isEmpty())
        return -1;

        auto [it, inserted] = scene.textureMap.try_emplace(
        texture,
        static_cast<int>(scene.textures.size())
    );

    if (inserted)
        scene.textures.push_back(texture);

    return it->second;
}

inline gpu_Scene parseScene(Scene& scene) 
{
    gpu_Scene g_scene;

    for (const auto& entity : scene.entities)
    {   
        // pack spheres
        if (auto sphere = dynamic_cast<const Sphere*>(entity.get()))
        {
            gpu_Sphere g_sphere{};
            g_sphere.centerRadius = glm::vec4(sphere->center, sphere->radius);
            g_sphere.materialID = glm::uvec4(sphere->materialID);
            g_scene.spheres.push_back(g_sphere);
        }

        // pack meshes
        else if (auto mesh = dynamic_cast<const Mesh*>(entity.get()))
        {
            uint32_t triangleBaseIdx = g_scene.triangles.size();
            int32_t bvhNodeIdx = mesh->bvh ? g_scene.bvhNodes.size() : -1;

            gpu_Mesh g_mesh{};
            g_mesh.data = glm::ivec4{
                triangleBaseIdx, // start index
                mesh->triangles.size(),   // count 
                mesh->materialID,
                bvhNodeIdx  // bvh rootNode index
            };

            g_mesh.model = mesh->transform.model;
            g_mesh.invModel = mesh->transform.invModel;
        
            // pack triangles
            for (const auto& triangle : mesh->triangles)
            {
                gpu_Triangle g_tri{};
                for (int i = 0; i < 3; i++)
                {   
                    g_tri.vertices[i] = glm::vec4(triangle.vertices[i], 0);
                    g_tri.normals[i] = glm::vec4(triangle.normals[i], triangle.hasVertexNormal);
                    g_tri.uvs[i] = glm::vec4(triangle.uvs[i], 0, 0);
                }
                g_scene.triangles.push_back(g_tri);
            }

            // pack bvh nodes
            if (mesh->bvh)
            { 
                for (const auto& node: mesh->bvh->getNodes())
                {
                    gpu_BVHNode g_node{};
                    g_node.min = glm::vec4(node.bbox.min, 0);
                    g_node.max = glm::vec4(node.bbox.max, 0);

                    if (node.isLeafNode()) 
                    {
                        // leaf nodes with triangles
                        g_node.data = glm::ivec4(
                            -1, -1,
                            triangleBaseIdx + node.triangleStartIndex,
                            node.triangleCount
                        );
                    } 
                    else
                    {
                        // parent node with children
                        g_node.data = glm::ivec4(
                            bvhNodeIdx + node.leftChildIndex,
                            bvhNodeIdx + node.rightChildIndex,
                            0, 0
                        );
                    }
                    g_scene.bvhNodes.push_back(g_node);
                }
            }
            g_scene.meshes.push_back(g_mesh);
        }
    }

    // pack materials
    for (const auto& material : scene.materials)
    {
        gpu_Material g_mat{};
        g_mat.baseColor = glm::vec4(material.baseColorFactor, 1.0f);
        g_mat.emission = glm::vec4(material.emissiveFactor, material.emissiveStrength);
        g_mat.metallicRoughness = glm::vec4(0.0f, material.roughnessFactor, material.metallicFactor, 0.0f);

        g_mat.textureIDs = glm::ivec4(
            registerTexture(g_scene, material.baseColorTexture.get()),
            registerTexture(g_scene, material.roughnessTexture.get()),
            registerTexture(g_scene, material.metallicTexture.get()),
            registerTexture(g_scene, material.emissiveTexture.get())
        );
        g_scene.materials.push_back(g_mat);
    }

    // register the skybox
    g_scene.skyBoxTextureId = registerTexture(g_scene, scene.skybox.getTexture());

    return g_scene;
}
