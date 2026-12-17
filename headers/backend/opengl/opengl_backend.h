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
        // init render query (gpu profiling)
        initQuery();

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
        auto scene = parseScene(world);

        sphereBuffer.init(scene.spheres.data(), scene.spheres.size() * sizeof(gpu_Sphere));
        meshBuffer.init(scene.meshes.data(), scene.meshes.size() * sizeof(gpu_Mesh));
        bvhBuffer.init(scene.bvhNodes.data(), scene.bvhNodes.size() * sizeof(gpu_BVHNode));
        triangleBuffer.init(scene.triangles.data(), scene.triangles.size() * sizeof(gpu_Triangle));
        materialBuffer.init(scene.materials.data(), scene.materials.size() * sizeof(gpu_Material));
    }

    void render(bool accumulate) override
    {
        retrieveQuery();
        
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

        sphereBuffer.bind(2);
        meshBuffer.bind(3);
        bvhBuffer.bind(4);
        triangleBuffer.bind(5);
        materialBuffer.bind(6);

        // dispatch shader
        GLuint groupsX = (world.cam.image_width + LOCAL_SIZE - 1) / LOCAL_SIZE;
        GLuint groupsY = (world.cam.image_height + LOCAL_SIZE - 1) / LOCAL_SIZE;

        startQuery();

        shader.dispatch(groupsX, groupsY, 1);

        // sync writes 
        shader.barrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_BUFFER_UPDATE_BARRIER_BIT);

        endQuery();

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

    void initQuery()
    {
        glGenQueries(1, &renderQuery);
    }

    void startQuery()
    {
        if (query_pending)
            return;

        glBeginQuery(GL_TIME_ELAPSED, renderQuery);
    }

    void endQuery()
    {
        if (query_pending)
            return;

        glEndQuery(GL_TIME_ELAPSED);
        query_pending = true;
    }

    void retrieveQuery()
    {
        if (query_pending)
        {
            GLuint available = 0;
            glGetQueryObjectuiv(renderQuery, GL_QUERY_RESULT_AVAILABLE, &available);

            if (available)
            {
                GLuint64 elapsed = 0;
                glGetQueryObjectui64v(renderQuery, GL_QUERY_RESULT, &elapsed);

                std::cout << "GPU render time: "
                        << elapsed / 1e6 << " ms\n";
                query_pending = false;
            }
        }
    }


private:
    ComputeShader shader;
    
    ComputeBuffer outputBuffer;
    ComputeBuffer accumBuffer;

    ComputeBuffer sphereBuffer;
    ComputeBuffer meshBuffer;
    ComputeBuffer bvhBuffer;
    ComputeBuffer triangleBuffer;
    ComputeBuffer materialBuffer;

    World& world;
    int sampleCount = 0;
    const int LOCAL_SIZE = 16;

    GLuint renderQuery = 0;
    bool query_pending = false;
};