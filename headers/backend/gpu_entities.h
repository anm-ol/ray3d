#pragma once

#include <glm/glm.hpp>
#include <unordered_map>
#include <vector>

#include "scene/scene.h"
#include "core/bvh.h"


// struct defintions for the gpu
struct gpu_Sphere 
{
    glm::vec4 centerRadius;
    glm::ivec4 data;
};

struct gpu_Triangle
{
    glm::vec4 vertices[3];
    glm::vec4 normals[3]; 
    glm::vec4 uvs[3];
};

struct gpu_Mesh
{
    glm::ivec4 data; 
    glm::mat4 model;
    glm::mat4 invModel;
};

struct gpu_BVHNode
{
    glm::vec4 min;
    glm::vec4 max;
    glm::ivec4 data;
};

struct gpu_Material 
{
    glm::vec4 baseColor; 
    glm::vec4 emission; 
    glm::vec4 metallicRoughness; 

    glm::vec4 properties;
    glm::vec4 absorptionFactor;
    glm::vec4 absorptionStrength;

    glm::ivec4 textureIDs;
};

struct gpu_Scene
{
    std::vector<gpu_Sphere> spheres;
    std::vector<gpu_Mesh> meshes;
    std::vector<gpu_Triangle> triangles;
    std::vector<gpu_BVHNode> bvhNodes;
    std::vector<gpu_Material> materials;

    std::vector<Texture*> textures;
    int skyBoxTextureId = -1;
};

// gpu_Sphere
    // data.x = matID

// gpu_Triangle
    // xyz = normal 
    // w = hasNormals (0 or 1)

// gpu_Mesh
    // x = startIdx
    // y = triangle count
    // z = matID
    // w = bvhRootIndex (-1 for no bvh)

// gpu_BVHNode
    // x = left child index
    // y = right child index
    // z = first triangle index (global)
    // w = triangle count

// gpu_Material

    // baseColor
        // xyz = baseColor
    
    // emission
        // xyz = emission
        // w = strength 

    // metallicRoughness
        // y = roughness
        // z = metallic

    // properties
        // x = flag (0 = diffuse, 1 = glass)
        // y = ior

    // textureIDs
        // x = baseColor
        // y = roughness
        // z = metallic
        // w = emissive

inline gpu_Sphere packSphere(Sphere& s)
{
    gpu_Sphere g_sphere{};
    g_sphere.centerRadius = glm::vec4(s.center, s.radius);
    g_sphere.data = glm::ivec4(s.materialID);
    return g_sphere;
}

inline gpu_Triangle packTriangle(Triangle& t)
{
    gpu_Triangle g_tri{};
    for (int i = 0; i < 3; i++)
    {   
        g_tri.vertices[i] = glm::vec4(t.vertices[i], 0);
        g_tri.normals[i] = glm::vec4(t.normals[i], t.hasVertexNormal);
        g_tri.uvs[i] = glm::vec4(t.uvs[i], 0, 0);
    }
    return g_tri;
}

inline gpu_BVHNode packBVHNode(BVHNode& node, int32_t tri_offset, int32_t root_offset)
{
    gpu_BVHNode g_node{};
    g_node.min = glm::vec4(node.bbox.min, 0);
    g_node.max = glm::vec4(node.bbox.max, 0);

    int leftChildIndex = node.isLeafNode() ? -1 : root_offset + node.leftChildIndex;
    int rightChildIndex = node.isLeafNode() ? -1 : root_offset + node.rightChildIndex;
    int triangleStartIndex = node.isLeafNode() ? tri_offset + node.triangleStartIndex : -1;
    int triangleCount = node.triangleCount;

    g_node.data = glm::ivec4(
        leftChildIndex,
        rightChildIndex,
        triangleStartIndex, 
        triangleCount
    );
    
    return g_node;
}

inline gpu_Mesh packMesh(Mesh& mesh, int32_t tri_offset, int32_t root_offset)
{
    gpu_Mesh g_mesh;

    g_mesh.model = mesh.transform.model;
    g_mesh.invModel = mesh.transform.invModel;
    
    g_mesh.data = glm::ivec4(
        tri_offset, // start index
        mesh.triangles.size(),
        mesh.materialID, 
        root_offset
    );

    return g_mesh;
}

inline gpu_Material packMaterial(Material mat)
{
    gpu_Material g_mat{};
    g_mat.baseColor = glm::vec4(mat.baseColorFactor, 1.0f);
    g_mat.emission = glm::vec4(mat.emissiveFactor, mat.emissiveStrength);
    g_mat.metallicRoughness = glm::vec4(0.0f, mat.roughnessFactor, mat.metallicFactor, 0.0f);

    g_mat.absorptionFactor = glm::vec4(mat.absorptionFactor, 0.0f);
    g_mat.absorptionStrength = glm::vec4(mat.absorptionStrength, 0.0f);
    g_mat.properties = glm::vec4(mat.materialType, mat.ior, 0, 0);

    return g_mat;   
}

inline gpu_Scene parseScene(Scene& scene, TextureRegister& registry)
{
    gpu_Scene g_scene;

    // pack scene
    for (const auto& entity : scene.entities)
    {   
        // pack spheres
        if (auto sphere = dynamic_cast<Sphere*>(entity.get()))
        {
            g_scene.spheres.push_back(packSphere(*sphere));
        }

        // pack meshes
        else if (auto mesh = dynamic_cast<Mesh*>(entity.get()))
        {
            int32_t triangle_offset = g_scene.triangles.size();
            int32_t bvhRoot_offset = mesh->bvh ? g_scene.bvhNodes.size() : -1;

            for(auto& t : mesh->triangles)
            {
                g_scene.triangles.push_back(packTriangle(t));
            }
            if (mesh->bvh != nullptr)
            {  
                for (auto& node : mesh->bvh->getNodes())
                {
                    g_scene.bvhNodes.push_back(packBVHNode(node, triangle_offset, bvhRoot_offset));
                }
            }
            g_scene.meshes.push_back(packMesh(*mesh, triangle_offset, bvhRoot_offset));
        }
    }

    // pack materials
    for (const auto& mat : scene.materials)
    {
        gpu_Material g_mat = packMaterial(mat);
        
        g_mat.textureIDs = glm::ivec4(
            registry.registerTexture(mat.baseColorTexture.get()),
            registry.registerTexture(mat.roughnessTexture.get()),
            registry.registerTexture(mat.metallicTexture.get()),
            registry.registerTexture(mat.emissiveTexture.get())
        );

        g_scene.materials.push_back(g_mat);
    }

    // register the skybox
    g_scene.skyBoxTextureId = registry.registerTexture(scene.skybox.getTexture());

    return g_scene;
}
