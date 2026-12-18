#include "rendering/renderer.h"
#include "rendering/gui.h"


renderer::renderer(Scene& scene, RenderConfig config) 
: scene(scene), config(config)
{
    // init window size
    height = config.init_width;
    width = config.int_height;


    init_window();
    std::string shaderPath = std::filesystem::current_path().string() + "/shaders/";
	shader = Shader(shaderPath + "vert.glsl", shaderPath + "frag.glsl");

    // init gui layer
    m_gui = std::make_unique<GUI>(scene, *this);

    texHeight = scene.cam.image_height;
    texWidth = scene.cam.image_width;
    aspect_ratio = scene.cam.aspect_ratio;
    nrChannels = 4;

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

}

void renderer::onResize()
{   
    int fbW, fbH;
    glfwGetFramebufferSize(window, &fbW, &fbH);
    auto image_ar = aspect_ratio;
    float win_ar = (float)fbH/fbW;
    int vh, vw;
    if(win_ar < image_ar) {vw = fbW; vh = fbW*image_ar;}
    else
    {
        vh = fbH; vw = fbH/image_ar;
    }
    glViewport((fbW - vw) / 2, (fbH - vh) / 2, vw, vh);
}

// Change from reinhard tonemap to something else
void renderer::setupFrame()
{
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, texWidth, texHeight, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glGenVertexArrays(1, &VAO); 
}

void renderer::updateFrame(const std::vector<glm::vec4>& pixels)
{   
    onResize();
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, texWidth, texHeight, GL_RGBA, GL_FLOAT, pixels.data());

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

        updateFrame(renderBackend->getPixels());
        auto t1 = std::chrono::high_resolution_clock::now();
        config.currFrameTime = std::chrono::duration<float,std::milli>(t1-t0).count();

        // update gui
        m_gui->initFrame();
        m_gui->renderUI();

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



renderer::~renderer() 
{       
    renderBackend.reset();
    m_gui->cleanup();
    
    glDeleteTextures(1, &texture);
    glDeleteVertexArrays(1, &VAO);

    glfwDestroyWindow(window);
    glfwTerminate();
}
