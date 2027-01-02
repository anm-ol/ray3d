#include "scene/scene.h"

using namespace std;

Scene Scene::loadScene(const std::string &file_path)
{
    const YAML::Node root = YAML::LoadFile(file_path);
    Scene scene;

    auto readVec3 = [](const YAML::Node& node, const glm::vec3& fallback = glm::vec3(0.0f))
    {
        if (!node)
            return fallback;

        if (!node.IsSequence() || node.size() != 3)
            throw std::runtime_error("Expected a vec3");

        return glm::vec3(
            node[0].as<float>(),
            node[1].as<float>(),
            node[2].as<float>()
        );
    };                              

    // setup camera
    scene.cam = Camera(1.0f, 9.0f / 16.0f, 45.0f, 800); // provide a default cam
    scene.cam.setPosition(glm::vec3(0.0f));

    if (const auto camera = root["camera"])
    {
        float focal_legnth = camera["focal_legnth"].as<float>(1.0f);
        float ar = camera["aspect_ratio"].as<float>(9.0f / 16.0f);
        float fov = camera["fov"].as<float>(45.0f);
        int image_height = camera["image_height"].as<int>(800);

        scene.cam = Camera(focal_legnth, ar, fov, image_height);
        scene.cam.setPosition(readVec3(camera["position"]));
    }

    // load materials
    for (const auto& node : root["materials"])
    {
        const std::string type = node["type"].as<std::string>("diffuse");
        Material mat;
        
        if (type == "diffuse")
        {
            mat.materialType = MaterialType::Diffuse;
            mat.baseColorFactor = readVec3(node["baseColorFactor"], glm::vec3(1));
        }
        else if (type == "glass")
        {
            mat.materialType = MaterialType::Glass;
            mat.absorptionFactor = readVec3(node["absorptionFactor"]);
            mat.absorptionStrength = readVec3(node["absorptionStrength"]);
            mat.ior = node["ior"].as<float>(1.0f);
        }
        else if (type == "emissive")
        {
            mat.materialType = MaterialType::Emissive;
            mat.emissiveFactor = readVec3(node["emissiveFactor"]);
            mat.emissiveStrength = node["emissiveStrength"].as<float>(1.0f);
        }
        else
            throw std::runtime_error("Unknown material type: " + type);

        mat.metallicFactor = node["metallicFactor"].as<float>(0.0f);
        mat.roughnessFactor = node["roughnessFactor"].as<float>(1.0f);

        // load textures
        if (const auto textures = node["textures"])
        {
            if (textures["baseColor"])
                mat.baseColorTexture = std::make_shared<Texture>(textures["baseColor"].as<std::string>());
            if (textures["metallic"])
                mat.metallicTexture = std::make_shared<Texture>(textures["metallic"].as<std::string>());
            if (textures["roughness"])
                mat.roughnessTexture = std::make_shared<Texture>(textures["roughness"].as<std::string>());
            if (textures["emissive"])
                mat.emissiveTexture = std::make_shared<Texture>(textures["emissive"].as<std::string>());
        }
        
        scene.materials.push_back(mat);
    }

    // load entities
    for (const auto& node : root["entities"])
    {
        const std::string type = node["type"].as<std::string>();

        glm::vec3 pos = readVec3(node["pos"]);
        glm::vec3 rot = readVec3(node["rot"]);
        glm::vec3 scale = readVec3(node["scale"], glm::vec3(1.0f));

        uint32_t materialID = node["materialID"].as<uint32_t>(0);

        if (materialID >= scene.materials.size())
            throw std::runtime_error("Entity material index is out of range");

        if (type == "sphere")
        {
            float radius = node["radius"].as<float>(1.0f);
            auto sphere = std::make_shared<Sphere>(pos, radius);
            sphere->materialID = materialID;
            
            scene.entities.push_back(sphere);
        }
        else if (type == "mesh")
        {
            const auto& mesh_file = node["file"].as<std::string>();
            Transform t {pos, rot, scale};
            auto mesh = std::make_shared<Mesh>(mesh_file, t);
            mesh->materialID = materialID;

            scene.entities.push_back(mesh);
        }
        else if (type == "quad")
        {
            glm::vec3 a = readVec3(node["a"]);
            glm::vec3 b = readVec3(node["b"]);
            glm::vec3 c = readVec3(node["c"]);
            glm::vec3 d = readVec3(node["d"]);

            std::vector<Triangle> triangles;
            triangles.emplace_back(a, b, c);
            triangles.emplace_back(a, c, d);

            auto mesh = std::make_shared<Mesh>(std::move(triangles));
            mesh->materialID = materialID;

            scene.entities.push_back(mesh);
        }
        else
            throw std::runtime_error("Unknown entity type: " + type);
    }

    // load skybox
    if (const auto skybox = root["skybox"])
    {
        if (skybox["env_light"])
            scene.skybox.setTexture(readVec3(skybox["env_light"]));
        if (skybox["texture"])
            scene.skybox.setTexture(skybox["texture"].as<std::string>());
    }

    return scene;
}
