#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>


#include <glad/glad.h>


#include <SDL3/SDL.h>


#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>


const int WINDOW_WIDTH = 1024;
const int WINDOW_HEIGHT = 768;


const char* vertexShaderSource = R"glsl(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec3 aNormal;

    out vec3 FragPos;
    out vec3 Normal;

    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;

    void main() {
        FragPos = vec3(model * vec4(aPos, 1.0));
        
        Normal = mat3(transpose(inverse(model))) * aNormal;
        
        gl_Position = projection * view * vec4(FragPos, 1.0);
    }
)glsl";


const char* fragmentShaderSource = R"glsl(
    #version 330 core
    out vec4 FragColor;

    in vec3 FragPos;
    in vec3 Normal;

    uniform vec3 viewPos;
    uniform bool isGlowLine;
    uniform bool glitchActive;
    uniform float glitchFlicker;

    void main() {

        if (isGlowLine) {
            FragColor = vec4(1.0, 1.0, 1.0, 1.0);
            return;
        }


        vec3 norm = normalize(Normal);
        vec3 viewDir = normalize(viewPos - FragPos);


        vec3 ambient = vec3(0.02, 0.02, 0.02);


        vec3 lightDir1 = normalize(vec3(1.0, 1.0, 1.0));
        vec3 lightDir2 = normalize(vec3(-1.0, -1.0, -0.5));


        float diff1 = max(dot(norm, lightDir1), 0.0);
        float diff2 = max(dot(norm, lightDir2), 0.0);
        
        vec3 electricBlue = vec3(0.0, 0.4, 1.0) * diff1;
        vec3 darkPurple  = vec3(0.3, 0.0, 0.5) * diff2;


        vec3 reflectDir1 = reflect(-lightDir1, norm);
        float spec1 = pow(max(dot(viewDir, reflectDir1), 0.0), 32.0); // High shininess exponent
        vec3 specular1 = vec3(0.8, 0.9, 1.0) * spec1; // Brilliant blue-white reflection highlight


        vec3 finalColor = ambient + electricBlue + darkPurple + specular1;


        if (glitchActive) {
            // Flickers colors violently by altering color channels randomly based on timer uniform
            finalColor.r += glitchFlicker * 0.5;
            finalColor.g -= glitchFlicker * 0.2;
            finalColor.b += (1.0 - glitchFlicker) * 0.4;
            // Invert slightly for an unstable technological look
            finalColor = vec3(1.0) - finalColor * 0.7;
        }

        FragColor = vec4(finalColor, 1.0);
    }
)glsl";


GLuint compileShaders() {

    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);


    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);


    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);


    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return shaderProgram;
}

int main(int argc, char* argv[]) {

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cout << "SDL Init Error: " << SDL_GetError() << std::endl;
        return -1;
    }


    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);


    SDL_Window* window = SDL_CreateWindow("Futuristic Core Engine", WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_OPENGL);
    if (!window) {
        std::cout << "Window Creation Failed: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return -1;
    }


    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (!glContext) {
        std::cout << "Context Creation Failed: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }


    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
        std::cout << "Failed to initialize GLAD pointers." << std::endl;
        SDL_GL_DestroyContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }


    glEnable(GL_DEPTH_TEST);


    GLuint shaderProgram = compileShaders();
    glUseProgram(shaderProgram);


    const float t = (1.0f + std::sqrt(5.0f)) / 2.0f;


    std::vector<glm::vec3> uniqueVertices = {
        normalize(glm::vec3(-1.0f,  t,  0.0f)), normalize(glm::vec3(1.0f,  t,  0.0f)),
        normalize(glm::vec3(-1.0f, -t,  0.0f)), normalize(glm::vec3(1.0f, -t,  0.0f)),
        normalize(glm::vec3(0.0f, -1.0f,  t)), normalize(glm::vec3(0.0f,  1.0f,  t)),
        normalize(glm::vec3(0.0f, -1.0f, -t)), normalize(glm::vec3(0.0f,  1.0f, -t)),
        normalize(glm::vec3(t,  0.0f, -1.0f)), normalize(glm::vec3(t,  0.0f,  1.0f)),
        normalize(glm::vec3(-t,  0.0f, -1.0f)), normalize(glm::vec3(-t,  0.0f,  1.0f))
    };

    std::vector<int> triIndices = {
        0, 11, 5,   0, 5, 1,    0, 1, 7,    0, 7, 10,   0, 10, 11,
        1, 5, 9,    5, 11, 4,   11, 10, 2,  10, 7, 6,   7, 1, 8,
        3, 9, 4,    3, 4, 2,    3, 2, 6,    3, 6, 8,    3, 8, 9,
        4, 9, 5,    2, 4, 11,   6, 2, 10,   8, 6, 7,    9, 8, 1
    };

    std::vector<float> meshData;
    for (int idx : triIndices) {
        glm::vec3 pos = uniqueVertices[idx];
        glm::vec3 norm = pos;

        meshData.push_back(pos.x);  meshData.push_back(pos.y);  meshData.push_back(pos.z);
        meshData.push_back(norm.x); meshData.push_back(norm.y); meshData.push_back(norm.z);
    }

    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, meshData.size() * sizeof(float), meshData.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    GLint modelLoc = glGetUniformLocation(shaderProgram, "model");
    GLint viewLoc = glGetUniformLocation(shaderProgram, "view");
    GLint projLoc = glGetUniformLocation(shaderProgram, "projection");
    GLint viewPosLoc = glGetUniformLocation(shaderProgram, "viewPos");
    GLint isGlowLineLoc = glGetUniformLocation(shaderProgram, "isGlowLine");
    GLint glitchActiveLoc = glGetUniformLocation(shaderProgram, "glitchActive");
    GLint glitchFlickerLoc = glGetUniformLocation(shaderProgram, "glitchFlicker");

    glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 3.5f);
    glm::mat4 view = glm::lookAt(cameraPos, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT, 0.1f, 100.0f);

    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(proj));
    glUniform3fv(viewPosLoc, 1, glm::value_ptr(cameraPos));

    float rotX = 0.0f;
    float rotY = 0.0f;
    bool isRunning = true;
    SDL_Event event;

    while (isRunning) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                isRunning = false;
            }
        }

        uint64_t currentMs = SDL_GetTicks();
        float timeInSeconds = currentMs / 1000.0f;

        rotY = timeInSeconds * 35.0f;
        rotX = timeInSeconds * 12.0f; 

        bool isGlitching = (currentMs % 2500) < 300;

        glm::mat4 model = glm::mat4(1.0f);

        if (isGlitching) {
            float shakeX = ((rand() % 100) - 50) / 1500.0f;
            float shakeY = ((rand() % 100) - 50) / 1500.0f;
            model = glm::translate(model, glm::vec3(shakeX, shakeY, 0.0f));
            model = glm::scale(model, glm::vec3(1.18f)); 
        }

        model = glm::rotate(model, glm::radians(rotY), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::rotate(model, glm::radians(rotX), glm::vec3(1.0f, 0.0f, 0.0f));

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniform1i(glitchActiveLoc, isGlitching ? 1 : 0);
        glUniform1f(glitchFlickerLoc, (rand() % 100) / 100.0f);


        glClearColor(0.05f, 0.04f, 0.07f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glBindVertexArray(VAO);

        glUniform1i(isGlowLineLoc, 0); 
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)meshData.size() / 6);

        glUniform1i(isGlowLineLoc, 1); 
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glLineWidth(4.0f); 

        glEnable(GL_POLYGON_OFFSET_LINE);
        glPolygonOffset(-1.0f, -1.0f);

        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)meshData.size() / 6);
        glDisable(GL_POLYGON_OFFSET_LINE);

        SDL_GL_SwapWindow(window);
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);

    SDL_GL_DestroyContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}