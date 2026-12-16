#pragma once 

#include <filesystem>
#include "backend/render_backend.h"
#include "backend/opengl/compute_buffer.h"
#include "backend/opengl/compute_shader.h"
#include "backend/gpu_entities.h"

class OpenGLBackend : public RenderBackend 
{
public:
    OpenGLBackend(World& world) : world(world) 
    {
        // init buffers
        initBuffers();

        // load scene
        loadScene();
        
        // load the shader
        std::string shader_path = std::filesystem::current_path().string() + "/shaders/compute/";
        shader.load(shader_path + "raytracer.comp");
    };

    void initBuffers()
    {
        size_t bufferSize = static_cast<size_t>(world.cam.image_width) * world.cam.image_height * sizeof(glm::vec4);
        
        outputBuffer.init(bufferSize);
        accumBuffer.init(bufferSize);
    }

    void loadScene()
    {
        auto [spheres, materials] = packScene(world);

        size_t sphereSize = spheres.size() * sizeof(gpu_Sphere);
        size_t materialSize = materials.size() * sizeof(gpu_Material);

        objectBuffer.init(sphereSize);
        materialbuffer.init(materialSize);

        objectBuffer.setData(spheres.data(), sphereSize);
        materialbuffer.setData(materials.data(), materialSize);
    }

    void render(bool accumulate) override
    {
        if(!accumulate)
            reset();

        // activate shader
        shader.use();

        // set uniforms
        shader.setBool("u_Antialiasing", world.cam.antialiasing);
        shader.setVec3f("u_CameraPosition", world.cam.position);
        shader.setVec3f("u_FocalCenter", world.cam.focal_center);
        shader.setVec3f("u_PixelX", world.cam.pixelX);
        shader.setVec3f("u_PixelY", world.cam.pixelY);

        shader.setInt("u_Width", world.cam.image_width);
        shader.setInt("u_Height", world.cam.image_height);
        shader.setInt("u_SampleCount", sampleCount);

        shader.setInt("u_MaxBounces", world.max_bounces);
        shader.setInt("u_NumSamples", world.num_samples);

        // bind buffers
        outputBuffer.bind(0);
        accumBuffer.bind(1);
        objectBuffer.bind(2);
        materialbuffer.bind(3);

        GLuint groupsX = (world.cam.image_width + LOCAL_SIZE - 1) / LOCAL_SIZE;
        GLuint groupsY = (world.cam.image_height + LOCAL_SIZE - 1) / LOCAL_SIZE;

        // dispatch shader
        shader.dispatch(groupsX, groupsY, 1);

        // sync writes 
        shader.barrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_BUFFER_UPDATE_BARRIER_BIT);

        sampleCount++;
    }

    void reset() override
    {
        outputBuffer.clear();
        accumBuffer.clear();
        sampleCount = 0;
    }

    std::vector<glm::vec4> getPixels() override 
    {   
        // TODO
        std::vector<glm::vec4> pixels(world.cam.image_width * world.cam.image_height);
        outputBuffer.getData(pixels.data());
        return pixels;
    }


private:
    ComputeShader shader;
    
    ComputeBuffer outputBuffer;
    ComputeBuffer accumBuffer;

    ComputeBuffer objectBuffer;
    ComputeBuffer materialbuffer;

    World& world;
    int sampleCount = 0;
    const int LOCAL_SIZE = 16;
};