#include "backend/opengl/opengl_backend.h"

#include <iostream>

OpenGLBackend::OpenGLBackend(Scene& scene, RenderConfig& config) : RenderBackend(scene, config)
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
}

void OpenGLBackend::initBuffers()
{
    size_t bufferSize = static_cast<size_t>(scene.cam.image_width) * scene.cam.image_height * sizeof(glm::vec4);
    outputBuffer.init(bufferSize);
    accumBuffer.init(bufferSize);
}

void OpenGLBackend::loadScene()
{   
    g_scene = parseScene(scene, textureRegister);

    // setup buffers
    sphereBuffer.init(g_scene.spheres.data(), g_scene.spheres.size() * sizeof(gpu_Sphere));
    meshBuffer.init(g_scene.meshes.data(), g_scene.meshes.size() * sizeof(gpu_Mesh));
    bvhBuffer.init(g_scene.bvhNodes.data(), g_scene.bvhNodes.size() * sizeof(gpu_BVHNode));
    triangleBuffer.init(g_scene.triangles.data(), g_scene.triangles.size() * sizeof(gpu_Triangle));
    materialBuffer.init(g_scene.materials.data(), g_scene.materials.size() * sizeof(gpu_Material));

    // upload textures
    textureRegister.uploadTextures();
}

void OpenGLBackend::render(bool accumulate)
{
    retrieveQuery();
    
    if(!accumulate)
        reset();

    // activate shader
    shader.use();

    // set uniforms
    shader.setBool("u_Antialiasing", scene.cam.antialiasing);
    shader.setVec3f("u_CameraPosition", scene.cam.position);
    shader.setVec3f("u_FocalCenter", scene.cam.focal_center);
    shader.setVec3f("u_PixelX", scene.cam.pixelX);
    shader.setVec3f("u_PixelY", scene.cam.pixelY);

    shader.setInt("u_Width", scene.cam.image_width);
    shader.setInt("u_Height", scene.cam.image_height);

    shader.setInt("u_SampleCount", sampleCount);
    shader.setInt("u_MaxBounces", config.max_bounces);
    shader.setInt("u_NumSamples", config.num_samples);

    shader.setInt("u_SkyboxTextureId", g_scene.skyBoxTextureId);
    shader.setVec3f("u_SkyboxColor", scene.skybox.envLight);
    shader.setFloat("u_SkyboxRotation", scene.skybox.getRotation());

    shader.setInt("u_DebugMode", static_cast<int>(config.debug_mode));

    // bind buffers
    outputBuffer.bind(0);
    accumBuffer.bind(1);

    sphereBuffer.bind(2);
    meshBuffer.bind(3);
    bvhBuffer.bind(4);
    triangleBuffer.bind(5);
    materialBuffer.bind(6);

    // bind all textures
    textureRegister.bindAll();

    // dispatch shader
    GLuint groupsX = (scene.cam.image_width + LOCAL_SIZE - 1) / LOCAL_SIZE;
    GLuint groupsY = (scene.cam.image_height + LOCAL_SIZE - 1) / LOCAL_SIZE;

    startQuery();

    shader.dispatch(groupsX, groupsY, 1);

    // sync writes 
    shader.barrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_BUFFER_UPDATE_BARRIER_BIT);

    endQuery();

    sampleCount++;
}

void OpenGLBackend::reset()
{
    outputBuffer.clear();
    accumBuffer.clear();
    sampleCount = 0;
}

std::vector<glm::vec4> OpenGLBackend::getPixels()
{   
    // TODO
    std::vector<glm::vec4> pixels(scene.cam.image_width * scene.cam.image_height);
    outputBuffer.getData(pixels.data());
    return pixels;
}

void OpenGLBackend::initQuery()
{
    glGenQueries(1, &renderQuery);
}

void OpenGLBackend::startQuery()
{
    if (query_pending)
        return;

    glBeginQuery(GL_TIME_ELAPSED, renderQuery);
}

void OpenGLBackend::endQuery()
{
    if (query_pending)
        return;

    glEndQuery(GL_TIME_ELAPSED);
    query_pending = true;
}

void OpenGLBackend::retrieveQuery()
{
    if (query_pending)
    {
        GLuint available = 0;
        glGetQueryObjectuiv(renderQuery, GL_QUERY_RESULT_AVAILABLE, &available);

        if (available)
        {
            GLuint64 elapsed = 0;
            glGetQueryObjectui64v(renderQuery, GL_QUERY_RESULT, &elapsed);

            config.currGpuFrameTime = elapsed / 1e6;
            query_pending = false;
        }
    }
}