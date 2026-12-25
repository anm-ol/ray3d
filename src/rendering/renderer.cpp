#include "rendering/renderer.h"
#include "rendering/gui.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"


renderer::renderer(Scene& scene, RenderConfig config) 
: scene(scene), config(config)
{
    // init window size
    height = config.init_height;
    width = config.init_width;

    init_window();
    std::string shaderPath = std::filesystem::current_path().string() + "/shaders/";
	shader = Shader(shaderPath + "vert.glsl", shaderPath + "frag.glsl");

    // init gui layer
    m_Gui = std::make_unique<GUI>(scene, *this);

    // handle the backend
    setBackend(config.backendType);
}

void renderer::init_window()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(width, height, "ray3d", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
    }
    
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
    } 

    glViewport(0, 0, width, height);
    glfwSetWindowUserPointer(window, this);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); 

    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetFramebufferSizeCallback(window, resizeCallback);
}

void renderer::onResize()
{   
    glViewport(0, 0, width, height);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);

    scene.cam.resize(width, height);
    renderBackend->resize(width, height);
    accumulate = false;
}

// Change from reinhard tonemap to something else
void renderer::setupFrame()
{
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glGenVertexArrays(1, &VAO); 
}

void renderer::updateFrame()
{   
    if (config.backendType == Backend::cpu)
    {
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGBA, GL_FLOAT, renderBackend->getPixels()); 
    }
    if (config.backendType == Backend::opengl)
    {
        // bind for use in compute shader
        glBindImageTexture(0, texture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    }

    shader.use();
    glBindVertexArray(VAO);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    shader.setInt("uImage", 0);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

// Eventually want to move all opengl and window stuff out of renderer and maybe rename this
void renderer::render()
{
    setupFrame();
    // render loop
    while(!glfwWindowShouldClose(window))
    {   
        auto t0 = std::chrono::high_resolution_clock::now();
        renderBackend->render(accumulate);
        updateFrame();
        auto t1 = std::chrono::high_resolution_clock::now();

        config.currFrameTime = std::chrono::duration<float,std::milli>(t1-t0).count();
        
        // update gui
        m_Gui->initFrame();
        m_Gui->renderUI();

        auto camPos = scene.cam.position;
        processInput();
        accumulate = (camPos == scene.cam.position);
        
        glfwSwapBuffers(window);
        glfwPollEvents();    
    }
}

void renderer::processInput()
{   
    auto cameraPos = scene.cam.position;
    const float cameraSpeed = 0.2f; // adjust accordingly
    auto cameraFront = scene.cam.frontDir;
    auto cameraUp = scene.cam.upDir;
    auto sceneUp = glm::vec3(0, 1, 0);

    static bool tabLastFrame = false;

    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS)
    {   
        if (!tabLastFrame)
        {
            int mode = glfwGetInputMode(window, GLFW_CURSOR);
            if (mode == GLFW_CURSOR_DISABLED)
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            else
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        }
        tabLastFrame = true;
    }
    else tabLastFrame = false;

    glm::vec3 newCamPosition = scene.cam.position;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        newCamPosition = cameraPos + cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        newCamPosition = cameraPos - cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        newCamPosition = cameraPos - glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        newCamPosition = cameraPos + glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        newCamPosition = cameraPos + cameraSpeed * sceneUp;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        newCamPosition = cameraPos - cameraSpeed * sceneUp;

    if (glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_NORMAL)
        scene.cam.setPosition(newCamPosition);
}

void renderer::setBackend(Backend type)
{   
    if (type == Backend::cpu)
        renderBackend = std::make_unique<CPUBackend>(scene, config);
    else if (type == Backend::opengl)
        renderBackend = std::make_unique<OpenGLBackend>(scene, config);

    config.backendType = type;
}

void renderer::reset()
{
    accumulate = false;
    renderBackend->reset();
}

void renderer::saveFrame(const std::string &filename)
{
    std::vector<float> pixels(width * height * 4);
 
    // directly read pixels with pre-applied tone-mapping and gamma correction
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    
    stbi_flip_vertically_on_write(true);
    stbi_write_png(filename.c_str(), width, height, 4, pixels.data(), width * 4);
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos)
{   
    static bool firstMouse = true;
    if (glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_NORMAL)
    {
        firstMouse = true;
        return;
    }

    renderer* windowUser = static_cast<renderer*>(glfwGetWindowUserPointer(window));

    windowUser->accumulate = false;

    if (firstMouse)
    {
        windowUser->lastX = xpos;
        windowUser->lastY = ypos;
        firstMouse = false;
    }
  
    float xoffset = xpos - windowUser->lastX;
    float yoffset = windowUser->lastY - ypos; 
    windowUser->lastX = xpos;
    windowUser->lastY = ypos;

    auto& camera = windowUser->scene.cam;
    camera.processCameraMovement(xoffset, yoffset);
}

void resizeCallback(GLFWwindow* window, int width, int height)
{
    renderer* windowUser = static_cast<renderer*>(glfwGetWindowUserPointer(window));
    windowUser->width = width;
    windowUser->height = height;
    windowUser->onResize();
}

renderer::~renderer() 
{       
    renderBackend.reset();
    m_Gui->cleanup();
    
    glDeleteTextures(1, &texture);
    glDeleteVertexArrays(1, &VAO);

    glfwDestroyWindow(window);
    glfwTerminate();
}
