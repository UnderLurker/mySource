#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include <iostream>
#include <stb_image.h>

#include "camera.h"
#include "program.h"
#include "shader.h"
#include "texture.h"
#include "vertex_array_obj.h"
#include "const_vertices.h"
#include "glyph.h"

using namespace std;

// settings
const unsigned int SCR_WIDTH  = 1600;
const unsigned int SCR_HEIGHT = 1200;

myUtil::Camera camera;

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
void cursorPos_callback(GLFWwindow* window, double xpos, double ypos);
void scrollCallBack(GLFWwindow* window, double xoffset, double yoffset);

float deltaTime = 0;
float lastTime  = 0;

std::string GetExecutablePath(int argc, char* argv[]) {
    if (argc < 1) return "";
    char buf[PATH_MAX];
    if (realpath(argv[0], buf)) {
        std::string tmp(buf);
        auto pos = tmp.find_last_of('/');
        return tmp.substr(0, pos);
    }
    return "";
}

int main(int argc, char* argv[]) {
    // glfw: initialize and configure
    // ------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", nullptr, nullptr);
    if (!window) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetWindowPos(window, 1400, 600);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, cursorPos_callback);
    glfwSetScrollCallback(window, scrollCallBack);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }
    myUtil::Program cubeProgram("shader/cube.vert", myUtil::Shader::VERTEX_SHADER,
                            "shader/cube.frag", myUtil::Shader::FRAGMENT_SHADER);
    cubeProgram.linkProgram();
    cubeProgram.setName("cubeProgram");
    myUtil::Program lightProgram("shader/light.frag", myUtil::Shader::FRAGMENT_SHADER,
                                 "shader/light.vert", myUtil::Shader::VERTEX_SHADER);
    lightProgram.linkProgram();
    lightProgram.setName("lightProgram");
    myUtil::Program textProgram("shader/glyph.frag", myUtil::Shader::FRAGMENT_SHADER,
                                 "shader/glyph.vert", myUtil::Shader::VERTEX_SHADER);
    textProgram.linkProgram();
    textProgram.setName("textProgram");
    textProgram.bind();
    glm::mat4 projection = glm::ortho(0.0f, static_cast<GLfloat>(SCR_WIDTH), 0.0f, static_cast<GLfloat>(SCR_HEIGHT));
    textProgram.setMatrix4fv("projection", glm::value_ptr(projection));

    myUtil::VertexArrayObj cubeVAO;
    auto cubeVBO = std::make_shared<myUtil::BufferF>(myUtil::BufferType::VBO);
    cubeVBO->setData(lightCubeVertices, myUtil::BufferUsage::STATIC_DRAW);
    cubeVAO.setVertexAttribPointer(cubeVBO, {.attrIndex = 0, .size = 3, .stride = 6, .offset = 0});
    cubeVAO.setVertexAttribPointer(cubeVBO, {.attrIndex = 1, .size = 3, .stride = 6, .offset = 3});

    myUtil::VertexArrayObj lightVAO;
    auto lightVBO = std::make_shared<myUtil::BufferF>(myUtil::BufferType::VBO);
    lightVBO->setData(lightVertices, myUtil::BufferUsage::STATIC_DRAW);
    lightVAO.setVertexAttribPointer(lightVBO, {.attrIndex = 0, .size = 3, .stride = 3, .offset = 0});
    auto lightEBO = std::make_shared<myUtil::BufferU32>(myUtil::BufferType::VEO);
    lightVAO.bind();
    lightEBO->setData(lightIndices, myUtil::BufferUsage::STATIC_DRAW);
    lightVAO.pushBuffer(lightEBO);

    // myUtil::VertexArrayObj glyphVAO;
    // glyphVAO.setGlyphArrayBuffer();

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    vector<glm::vec3> cubePositions {glm::vec3(-1.0f, 0.0f, 0.0f)};
    // vector<glm::vec3> cubePositions {glm::vec3(1.0f, 0.0f, 0.0f),    glm::vec3(2.0f, 5.0f, -15.0f),
    //                                  glm::vec3(-1.5f, -2.2f, -2.5f), glm::vec3(-3.8f, -2.0f, -12.3f),
    //                                  glm::vec3(2.4f, -0.4f, -3.5f),  glm::vec3(-1.7f, 3.0f, -7.5f),
    //                                  glm::vec3(1.3f, -2.0f, -2.5f),  glm::vec3(1.5f, 2.0f, -2.5f),
    //                                  glm::vec3(1.5f, 0.2f, -1.5f),   glm::vec3(-1.3f, 1.0f, -1.5f)};

    myUtil::FontManager::GetInstance()->SetCurDir(GetExecutablePath(argc, argv));
    myUtil::FontManager::GetInstance()->AddFontFamily("STXINGKA");
    glm::vec3 lightColor(1.0f);
    glm::vec3 cubeColor(.1f, 1.0f, .3f);
    glm::mat4 lightModel(1.0f);
    glm::vec3 lightPos(-1.0, 0.5, -20);
    lightModel = glm::translate(lightModel, lightPos);
    lightModel = glm::scale(lightModel, glm::vec3(0.2, 0.2, 0.2));
    glm::mat4 project(1.0f);
    project = glm::perspective(glm::radians(camera.getFov()), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
    // myUtil::GlyphConfiguration configuration1{
    //     myUtil::OffsetF {25.0f, 25.0f},
    //     1.0f,
    //     myUtil::RED
    // };
    // myUtil::GlyphConfiguration configuration2{
    //     myUtil::OffsetF {1040.0f, 1070.0f},
    //     1.0f,
    //     myUtil::BLUE
    // };
    while (!glfwWindowShouldClose(window)) {
        processInput(window);

        glClearColor(.1f, .1f, .1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        auto currentTime = (float)glfwGetTime();
        deltaTime        = currentTime - lastTime;
        lastTime         = currentTime;

        cubeProgram.bind();
        glm::mat4 view(1.0f);
        view    = camera.getViewMat4();
        cubeProgram.setMatrix4fv("view", glm::value_ptr(view));
        cubeProgram.setMatrix4fv("project", glm::value_ptr(project));
        cubeProgram.setVec3fv("cubeColor", glm::value_ptr(cubeColor));
        cubeProgram.setVec3fv("lightColor", glm::value_ptr(lightColor));
        cubeProgram.setVec3fv("lightPos", glm::value_ptr(lightPos));
        cubeProgram.setVec3fv("viewPos", glm::value_ptr(camera.getCameraPos()));

        cubeVAO.bind();
        for (int i = 0; i < cubePositions.size(); i++) {
            glm::mat4 model(1.0f);
            float angle = 20.0f * i;
            model       = glm::translate(model, cubePositions[i]);
            model       = glm::rotate(model, glm::radians(angle), glm::vec3(1.0f, 0.3f, 0.5f));
            cubeProgram.setMatrix4fv("model", glm::value_ptr(model));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }
        //        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        lightProgram.bind();
        glm::mat4 lightView(1.0f);
        lightView = camera.getViewMat4();
        lightProgram.setMatrix4fv("view", glm::value_ptr(lightView));
        lightProgram.setMatrix4fv("project", glm::value_ptr(project));
        lightProgram.setMatrix4fv("model", glm::value_ptr(lightModel));
        lightProgram.setVec3fv("lightColor", glm::value_ptr(lightColor));
        lightVAO.bind();
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, nullptr);

        // textProgram.renderGlyph(u"This is sample text你好", configuration1, glyphVAO);
        // textProgram.renderGlyph(u"(C) LearnOpenGL.com", configuration2, glyphVAO);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow* window) {
    float speed        = deltaTime * 2.5f;
    uint32_t direction = 0;
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) direction |= myUtil::FRONT;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) direction |= myUtil::BACK;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) direction |= myUtil::LEFT;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) direction |= myUtil::RIGHT;
    camera.setCameraSpeed(speed);
    camera.moveProcess(direction);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) { glViewport(0, 0, width, height); }

void cursorPos_callback(GLFWwindow* window, double xpos, double ypos) {
    camera.cursorProcess((float)xpos, (float)ypos);
}

void scrollCallBack(GLFWwindow* window, double xoffset, double yoffset) {
    camera.scrollProcess((float)xoffset, (float)yoffset);
}
