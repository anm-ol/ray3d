#pragma once 

#include <filesystem>
#include "backend/render_backend.h"
#include "backend/opengl/compute_buffer.h"
#include "backend/opengl/compute_shader.h"

class OpenGLBackend : public RenderBackend 
{
public:
    OpenGLBackend(World& world) : world(world) 
    {
        // init buffers
        size_t buffer_size = static_cast<size_t>(world.cam.image_width * world.cam.image_height * sizeof(glm::vec4));
        outputBuffer.init(buffer_size);
        accumBuffer.init(buffer_size);

        // load the shader
        std::string shader_path = std::filesystem::current_path().string() + "/shaders/compute/";
        shader.load(shader_path + "raytracer.comp");
    };

    void render(bool accumulate) override
    {
        if(!accumulate)
            reset();

        // activate shader
        shader.use();

        shader.setBool("u_Antialiasing", world.cam.antialiasing);
        shader.setVec3f("u_CameraPosition", world.cam.position);
        shader.setVec3f("u_FocalCenter", world.cam.focal_center);
        shader.setVec3f("u_PixelX", world.cam.pixelX);
        shader.setVec3f("u_PixelY", world.cam.pixelY);

        shader.setInt("u_Width", world.cam.image_width);
        shader.setInt("u_Height", world.cam.image_height);
        shader.setInt("u_SampleCount", sampleCount);

        // bind buffers
        outputBuffer.bind(0);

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

    World& world;
    int sampleCount = 0;
    const int LOCAL_SIZE = 16;
};