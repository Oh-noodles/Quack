#include "glm/detail/type_vec.hpp"
#include <cmath>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <learn/shader_s.hpp>
#include <learn/camera.hpp>
#include <learn/model.hpp>

#include <iostream>
#include <string>

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void mouse_callback(GLFWwindow *window, double xPos, double yPos);
void scroll_callback(GLFWwindow *window, double xOffset, double yOffset);
void processInput(GLFWwindow *window);
void renderObjects(Shader &shader, Model &loadedModel, float deltaTime);
void renderLightSources(Shader &shader, unsigned int VAO);
void setupBoxVertices(unsigned int VAO, unsigned int VBO, unsigned int EBO);

// settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// camera     pos                          up
Camera camera(glm::vec3(0.0f, 0.0f, 3.0f), glm::vec3(0.0f, 1.0f, 0.0f));

// mouse state
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// timming
float deltaTime = 0.0f;
float lastFrameTime = 0.0f;

// positions of the point lights
glm::vec3 pointLightPositions[] = {
    glm::vec3( 0.7f,  0.2f,  2.0f),
    glm::vec3( 2.3f, -3.3f, -4.0f),
    glm::vec3(-4.0f,  2.0f, -12.0f),
    glm::vec3( 0.0f,  0.0f, -3.0f)
};

int main() {
  // glfw: init and configure
  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

  // glfw: create window
  GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Quack", NULL, NULL);
  if (window == NULL) {
    std::cout << "Failed to create GLFW window" << std::endl;
    glfwTerminate();
    return -1;
  }

  glfwMakeContextCurrent(window);
  // set callbacks
  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
  glfwSetCursorPosCallback(window, mouse_callback);
  glfwSetScrollCallback(window, scroll_callback);
  // tell glfw to capture mouse
  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

  // glad: load all OpenGL function pointers
  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    std::cout << "Failed to init GLAD" << std::endl;
    return -1;
  }

  stbi_set_flip_vertically_on_load(false);

  glEnable(GL_DEPTH_TEST);

  // set light source box VAO/VBO/EBO
  unsigned int lightBoxVBO, lightBoxEBO, lightBoxVAO;
  glGenBuffers(1, &lightBoxVBO);
  glGenBuffers(1, &lightBoxEBO);
  glGenVertexArrays(1, &lightBoxVAO);
  setupBoxVertices(lightBoxVAO, lightBoxVBO, lightBoxEBO);

  Shader objectShader("src/skeletal_animation/shader.vs", "src/skeletal_animation/shader.fs");
  Shader lightSourceShader("src/skeletal_animation/shader.vs", "src/skeletal_animation/light_source.fs");

  Model loadedModel("resources/objects/anim_zombie/scene.gltf");
  // Model loadedModel("resources/objects/anim_fish/scene.gltf");
  // Model loadedModel("resources/objects/vampire/dancing_vampire.dae");

  while (!glfwWindowShouldClose(window)) {
    // update deltaTime
    float currentFrameTime = static_cast<float>(glfwGetTime());

    deltaTime = currentFrameTime - lastFrameTime;
    lastFrameTime = currentFrameTime;

    processInput(window);

    glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    renderObjects(objectShader, loadedModel, deltaTime);
    renderLightSources(lightSourceShader, lightBoxVAO);
    
    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  glfwTerminate();
  return 0;
}

void renderObjects(Shader &shader, Model &loadedModel, float deltaTime) {
  shader.use();

  // set view/projection uniform
  glm::mat4 projection = glm::perspective(glm::radians(camera.fov), (float)SCR_WIDTH/(float)SCR_HEIGHT, 0.1f, 100.0f);
  glm::mat4 view = camera.GetViewMatrix();
  shader.setMat4("projection", projection);
  shader.setMat4("view", view);

  
  loadedModel.updateAnimation(deltaTime);
  for (int i = 0; i < loadedModel.finalBoneTransforms.size(); i++) {
    glm::mat4 transform = loadedModel.finalBoneTransforms[i];
    shader.setMat4("finalBoneTransforms[" + std::to_string(i) + "]", loadedModel.finalBoneTransforms[i]);
  }

  // set lights
  shader.setVec3("viewPos", camera.position);
  shader.setVec3("dirLight.direction", glm::normalize(glm::vec3(-0.2f, -1.0f, -0.3f)));
  shader.setVec3("dirLight.ambient", glm::vec3(0.2f));
  shader.setVec3("dirLight.diffuse", glm::vec3(0.5f));
  shader.setVec3("dirLight.specular", glm::vec3(1.0f));
  // set point lights
  shader.setVec3("pointLights[0].position", pointLightPositions[0]);
  shader.setVec3("pointLights[0].ambient", 0.05f, 0.05f, 0.05f);
  shader.setVec3("pointLights[0].diffuse", 0.8f, 0.8f, 0.8f);
  shader.setVec3("pointLights[0].specular", 1.0f, 1.0f, 1.0f);
  shader.setFloat("pointLights[0].constant", 1.0f);
  shader.setFloat("pointLights[0].linear", 0.09f);
  shader.setFloat("pointLights[0].quadratic", 0.032f);

  shader.setVec3("pointLights[1].position", pointLightPositions[1]);
  shader.setVec3("pointLights[1].ambient", 0.05f, 0.05f, 0.05f);
  shader.setVec3("pointLights[1].diffuse", 0.8f, 0.8f, 0.8f);
  shader.setVec3("pointLights[1].specular", 1.0f, 1.0f, 1.0f);
  shader.setFloat("pointLights[1].constant", 1.0f);
  shader.setFloat("pointLights[1].linear", 0.09f);
  shader.setFloat("pointLights[1].quadratic", 0.032f);
  
  shader.setVec3("pointLights[2].position", pointLightPositions[2]);
  shader.setVec3("pointLights[2].ambient", 0.05f, 0.05f, 0.05f);
  shader.setVec3("pointLights[2].diffuse", 0.8f, 0.8f, 0.8f);
  shader.setVec3("pointLights[2].specular", 1.0f, 1.0f, 1.0f);
  shader.setFloat("pointLights[2].constant", 1.0f);
  shader.setFloat("pointLights[2].linear", 0.09f);
  shader.setFloat("pointLights[2].quadratic", 0.032f);

  shader.setVec3("pointLights[3].position", pointLightPositions[3]);
  shader.setVec3("pointLights[3].ambient", 0.05f, 0.05f, 0.05f);
  shader.setVec3("pointLights[3].diffuse", 0.8f, 0.8f, 0.8f);
  shader.setVec3("pointLights[3].specular", 1.0f, 1.0f, 1.0f);
  shader.setFloat("pointLights[3].constant", 1.0f);
  shader.setFloat("pointLights[3].linear", 0.09f);
  shader.setFloat("pointLights[3].quadratic", 0.032f);
  // spot light
  shader.setVec3("spotLight.position", camera.position);
  shader.setVec3("spotLight.direction", camera.front);
  shader.setVec3("spotLight.ambient", 0.0f, 0.0f, 0.0f);
  shader.setVec3("spotLight.diffuse", 1.0f, 1.0f, 1.0f);
  shader.setVec3("spotLight.specular", 1.0f, 1.0f, 1.0f);
  shader.setFloat("spotLight.constant", 1.0f);
  shader.setFloat("spotLight.linear", 0.09f);
  shader.setFloat("spotLight.quadratic", 0.032f);
  shader.setFloat("spotLight.cutOff", glm::cos(glm::radians(12.5f)));
  shader.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(15.0f))); // directional light

  // translate and render the model
  glm::mat4 model = glm::mat4(1.0f);
  model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.0f));
  model = glm::scale(model, glm::vec3(0.1f, 0.1f, 0.1f));
  shader.setMat4("model", model);
  loadedModel.draw(shader);
}

void renderLightSources(Shader &shader, unsigned int VAO) {
  shader.use();
  // bind VAO
  glBindVertexArray(VAO);

  // set view/projection uniform
  glm::mat4 view = camera.GetViewMatrix();
  glm::mat4 projection = glm::perspective(camera.fov, (float)SCR_WIDTH/(float)SCR_HEIGHT, 0.1f, 100.0f);
  shader.setMat4("view", view);
  shader.setMat4("projection", projection);

  // translate and render lightsource box
  for (int i = 0; i < 4; i++) {
    glm::mat4 model(1.0f);
    model = glm::translate(model, pointLightPositions[i]);
    model = glm::scale(model, glm::vec3(0.2f));
    shader.setMat4("model", model);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }

  // unbind VAO
  glBindVertexArray(0);
}

void setupBoxVertices(unsigned int VAO, unsigned int VBO, unsigned int EBO) {
  float vertices[] = {
        // positions          // normals           // texture coords
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f,  1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f,  1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f,  1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f,  0.0f,

        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f,  1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f,  1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f,  0.0f,

        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  1.0f,  1.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f,  1.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f,  1.0f,
        -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.0f,  0.0f,
        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f,  0.0f,

         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f,  1.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f,  1.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f,  1.0f,
         0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f,  0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f,  1.0f,
         0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  1.0f,  1.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f,  1.0f,

        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f,  1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.0f,  0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f,  1.0f
  };
  unsigned int indices[] = {0, 1, 3, 1, 2, 3};
  // bind VAO
  glBindVertexArray(VAO);
  // VBO
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
  // EBO
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
  // position attributes
  // index: 0
  // size: 3
  // normalized: false
  // stride: 8 * sizeof(float)
  // pointer: void
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
  glEnableVertexAttribArray(0);
  // unbind VAO
  glBindVertexArray(0);
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
  glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow *window, double xPosIn, double yPosIn) {
  float xPos = static_cast<float>(xPosIn);
  float yPos = static_cast<float>(yPosIn);

  if (firstMouse) {
    lastX = xPos;
    lastY = yPos;
    firstMouse = false;
  }

  float xOffset = xPos - lastX;
  float yOffset = lastY - yPos;

  lastX = xPos;
  lastY = yPos;

  camera.ProcessMouseMovement(xOffset, yOffset);
}

void scroll_callback(GLFWwindow *window, double xOffset, double yOffset) {
  camera.ProcessMouseScroll(yOffset);
}

void processInput(GLFWwindow *window) {
  if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
    glfwSetWindowShouldClose(window, true);
  }

  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    camera.ProcessKeyboard(FORWARD, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    camera.ProcessKeyboard(BACKWARD, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    camera.ProcessKeyboard(LEFT, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    camera.ProcessKeyboard(RIGHT, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    camera.ProcessKeyboard(UP, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
    camera.ProcessKeyboard(DOWN, deltaTime);
}
