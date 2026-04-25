#define NOMINMAX
#include <windows.h>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <iostream>
#include <string>

const char* vertexShaderSource = R"glsl(
#version 330 core
layout(location=0) in vec3 aPos;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
out float lightIntensity;
void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    vec3 worldPos = (model * vec4(aPos, 1.0)).xyz;
    vec3 normal = normalize(aPos);
    vec3 dirToCenter = normalize(-worldPos);
    lightIntensity = max(dot(normal, dirToCenter), 0.15);})glsl";

const char* fragmentShaderSource = R"glsl(
#version 330 core
in float lightIntensity;
out vec4 FragColor;
uniform vec4 objectColor;
uniform bool isGrid; // Add this uniform
uniform bool GLOW;
void main() {
    if (isGrid) {
        // If it's the grid, use the original color without lighting
        FragColor = objectColor;
    } else if(GLOW){
        FragColor = vec4(objectColor.rgb * 100000, objectColor.a);
    }else {
        // If it's an object, apply the lighting effect
        float fade = smoothstep(0.0, 10.0, lightIntensity*10);
        FragColor = vec4(objectColor.rgb * fade, objectColor.a);
    }})glsl";

bool running = true;
bool pause = false;
glm::vec3 cameraPos   = glm::vec3(0.0f, 0.0f,  1.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp    = glm::vec3(0.0f, 1.0f,  0.0f);
float lastX = 400.0, lastY = 300.0;
float yaw = -90;
float pitch =0.0;
float deltaTime = 0.0;
float lastFrame = 0.0;
bool firstMouseSample = true;

const double G = 6.6743e-11; // m^3 kg^-1 s^-2
const float c = 299792458.0;
float initMass = float(pow(10, 22));
float sizeRatio = 30000.0f;
const bool verboseDebugLogs = false;
int windowWidth = 800;
int windowHeight = 600;
int focusedObjectIndex = 0;

GLFWwindow* StartGLU();
GLuint CreateShaderProgram(const char* vertexSource, const char* fragmentSource);
void CreateVBOVAO(GLuint& VAO, GLuint& VBO, const float* vertices, size_t vertexCount);
void UpdateCam(GLuint shaderProgram, glm::vec3 cameraPos);
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);

void mouse_callback(GLFWwindow* window, double xpos, double ypos);
glm::vec3 sphericalToCartesian(float r, float theta, float phi);
void DrawGrid(GLuint shaderProgram, GLuint gridVAO, size_t vertexCount);
std::vector<class Object> CreateSolarSystem();
float CircularOrbitVelocity(float orbitRadiusKm, float centralMassKg);
float CameraTranslationSpeed();
int FindObjectIndexByName(const std::string& name);
void FocusOnObject(int index);
void DrawOverlayLabels(GLFWwindow* window, const glm::mat4& view, const glm::mat4& projection);
void SetCameraLookAt(const glm::vec3& target);


class Object {
    public:
        GLuint VAO, VBO;
        glm::vec3 position = glm::vec3(400, 300, 0);
        glm::vec3 velocity = glm::vec3(0, 0, 0);
        size_t vertexCount;
        glm::vec4 color = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
        std::string name = "Body";

        bool Initalizing = false;
        bool Launched = false;
        bool target = false;

        float mass;
        float density;  // kg / m^3  HYDROGEN
        float radius;

        glm::vec3 LastPos = position;
        bool glow;

        Object(glm::vec3 initPosition, glm::vec3 initVelocity, float mass, float density = 3344, glm::vec4 color = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), bool Glow = false, std::string bodyName = "Body") {   
            this->position = initPosition;
            this->velocity = initVelocity;
            this->mass = mass;
            this->density = density;
            this->radius = pow(((3 * this->mass/this->density)/(4 * 3.14159265359)), (1.0f/3.0f)) / sizeRatio;
            this->color = color;
            this->glow = Glow;
            this->name = bodyName;
            

            // generate vertices (centered at origin)
            std::vector<float> vertices = Draw();
            vertexCount = vertices.size();

            CreateVBOVAO(VAO, VBO, vertices.data(), vertexCount);
        }

        std::vector<float> Draw() {
            std::vector<float> vertices;
            int stacks = 10;
            int sectors = 10;

            // generate circumference points using integer steps
            for(float i = 0.0f; i <= stacks; ++i){
                float theta1 = (i / stacks) * glm::pi<float>();
                float theta2 = (i+1) / stacks * glm::pi<float>();
                for (float j = 0.0f; j < sectors; ++j){
                    float phi1 = j / sectors * 2 * glm::pi<float>();
                    float phi2 = (j+1) / sectors * 2 * glm::pi<float>();
                    glm::vec3 v1 = sphericalToCartesian(this->radius, theta1, phi1);
                    glm::vec3 v2 = sphericalToCartesian(this->radius, theta1, phi2);
                    glm::vec3 v3 = sphericalToCartesian(this->radius, theta2, phi1);
                    glm::vec3 v4 = sphericalToCartesian(this->radius, theta2, phi2);

                    // Triangle 1: v1-v2-v3
                    vertices.insert(vertices.end(), {v1.x, v1.y, v1.z}); //      /|
                    vertices.insert(vertices.end(), {v2.x, v2.y, v2.z}); //     / |
                    vertices.insert(vertices.end(), {v3.x, v3.y, v3.z}); //    /__|
                    
                    // Triangle 2: v2-v4-v3
                    vertices.insert(vertices.end(), {v2.x, v2.y, v2.z});
                    vertices.insert(vertices.end(), {v4.x, v4.y, v4.z});
                    vertices.insert(vertices.end(), {v3.x, v3.y, v3.z});
                }   
            }
            return vertices;
        }
        
        void UpdatePos(){
            this->position[0] += this->velocity[0] / 94;
            this->position[1] += this->velocity[1] / 94;
            this->position[2] += this->velocity[2] / 94;
            this->radius = pow(((3 * this->mass/this->density)/(4 * 3.14159265359)), (1.0f/3.0f)) / sizeRatio;
        }
        void UpdateVertices() {
            // generate new vertices with current radius
            std::vector<float> vertices = Draw();
            
            // update VBO with new vertex data
            glBindBuffer(GL_ARRAY_BUFFER, VBO);
            glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
        }
        glm::vec3 GetPos() const {
            return this->position;
        }
        void accelerate(float x, float y, float z){
            this->velocity[0] += x / 96;
            this->velocity[1] += y / 96;
            this->velocity[2] += z / 96;
        }
        float CheckCollision(const Object& other) {
            float dx = other.position[0] - this->position[0];
            float dy = other.position[1] - this->position[1];
            float dz = other.position[2] - this->position[2];
            float distance = std::pow(dx*dx + dy*dy + dz*dz, (1.0f/2.0f));
            if (other.radius + this->radius > distance){
                return -0.2f;
            }
            return 1.0f;
        }
};
std::vector<Object> objs = {};

std::vector<float> CreateGridVertices(float size, int divisions, const std::vector<Object>& objs);
std::vector<float> UpdateGridVertices(std::vector<float> vertices, const std::vector<Object>& objs);

GLuint gridVAO, gridVBO;

float CircularOrbitVelocity(float orbitRadiusKm, float centralMassKg) {
    float orbitRadiusMeters = orbitRadiusKm * 1000.0f;
    return std::sqrt((G * centralMassKg) / orbitRadiusMeters);
}

float CameraTranslationSpeed() {
    return std::max(10000.0f, glm::length(cameraPos) * 0.15f) * deltaTime;
}

std::vector<Object> CreateSolarSystem() {
    const float sunMass = 1.989e30f;

    std::vector<Object> solarSystem;
    solarSystem.emplace_back(glm::vec3(0.0f), glm::vec3(0.0f), sunMass, 1408.0f, glm::vec4(1.0f, 0.84f, 0.2f, 1.0f), true, "Sun");

    auto addPlanet = [&](const std::string& name, float orbitRadiusKm, float mass, float density, glm::vec4 color, bool glow = false) -> int {
        glm::vec3 position(orbitRadiusKm, 0.0f, 0.0f);
        glm::vec3 velocity(0.0f, 0.0f, -CircularOrbitVelocity(orbitRadiusKm, sunMass));
        solarSystem.emplace_back(position, velocity, mass, density, color, glow, name);
        return static_cast<int>(solarSystem.size()) - 1;
    };

    auto addMoon = [&](const std::string& name, int parentIndex, float orbitRadiusKm, float mass, float density, glm::vec4 color) {
        const Object& parent = solarSystem[parentIndex];
        glm::vec3 position = parent.position + glm::vec3(orbitRadiusKm, 0.0f, 0.0f);
        glm::vec3 velocity = parent.velocity + glm::vec3(0.0f, 0.0f, -CircularOrbitVelocity(orbitRadiusKm, parent.mass));
        solarSystem.emplace_back(position, velocity, mass, density, color, false, name);
    };

    int mercuryIndex = addPlanet("Mercury", 57900000.0f, 3.3011e23f, 5429.0f, glm::vec4(0.70f, 0.67f, 0.62f, 1.0f));
    int venusIndex = addPlanet("Venus", 108200000.0f, 4.8675e24f, 5243.0f, glm::vec4(0.90f, 0.72f, 0.45f, 1.0f));
    int earthIndex = addPlanet("Earth", 149600000.0f, 5.9722e24f, 5515.0f, glm::vec4(0.25f, 0.55f, 1.0f, 1.0f));
    int marsIndex = addPlanet("Mars", 227900000.0f, 6.4171e23f, 3933.0f, glm::vec4(0.82f, 0.41f, 0.24f, 1.0f));
    int jupiterIndex = addPlanet("Jupiter", 778600000.0f, 1.8982e27f, 1326.0f, glm::vec4(0.84f, 0.72f, 0.53f, 1.0f));
    int saturnIndex = addPlanet("Saturn", 1433500000.0f, 5.6834e26f, 687.0f, glm::vec4(0.90f, 0.82f, 0.62f, 1.0f));
    int uranusIndex = addPlanet("Uranus", 2872500000.0f, 8.6810e25f, 1271.0f, glm::vec4(0.63f, 0.87f, 0.92f, 1.0f));
    int neptuneIndex = addPlanet("Neptune", 4495100000.0f, 1.0241e26f, 1638.0f, glm::vec4(0.32f, 0.53f, 0.93f, 1.0f));
    int plutoIndex = addPlanet("Pluto", 5906400000.0f, 1.303e22f, 1854.0f, glm::vec4(0.76f, 0.70f, 0.62f, 1.0f));
    int haumeaIndex = addPlanet("Haumea", 6452000000.0f, 4.006e21f, 1885.0f, glm::vec4(0.83f, 0.83f, 0.86f, 1.0f));
    int makemakeIndex = addPlanet("Makemake", 6850000000.0f, 3.1e21f, 1700.0f, glm::vec4(0.88f, 0.78f, 0.68f, 1.0f));
    int erisIndex = addPlanet("Eris", 10125000000.0f, 1.6466e22f, 2520.0f, glm::vec4(0.86f, 0.89f, 0.95f, 1.0f));
    int ceresIndex = addPlanet("Ceres", 413700000.0f, 9.3835e20f, 2160.0f, glm::vec4(0.68f, 0.68f, 0.70f, 1.0f));

    (void)mercuryIndex;
    (void)venusIndex;
    (void)marsIndex;
    (void)uranusIndex;
    (void)haumeaIndex;
    (void)makemakeIndex;
    (void)erisIndex;
    (void)ceresIndex;

    addMoon("Moon", earthIndex, 384400.0f, 7.3477e22f, 3344.0f, glm::vec4(0.82f, 0.82f, 0.84f, 1.0f));
    addMoon("Io", jupiterIndex, 421700.0f, 8.9319e22f, 3528.0f, glm::vec4(0.94f, 0.82f, 0.45f, 1.0f));
    addMoon("Europa", jupiterIndex, 671100.0f, 4.7998e22f, 3013.0f, glm::vec4(0.85f, 0.86f, 0.92f, 1.0f));
    addMoon("Ganymede", jupiterIndex, 1070400.0f, 1.4819e23f, 1942.0f, glm::vec4(0.62f, 0.63f, 0.67f, 1.0f));
    addMoon("Callisto", jupiterIndex, 1882700.0f, 1.0759e23f, 1834.0f, glm::vec4(0.47f, 0.45f, 0.42f, 1.0f));
    addMoon("Titan", saturnIndex, 1221870.0f, 1.3452e23f, 1880.0f, glm::vec4(0.92f, 0.72f, 0.39f, 1.0f));
    addMoon("Triton", neptuneIndex, 354759.0f, 2.14e22f, 2061.0f, glm::vec4(0.72f, 0.82f, 0.96f, 1.0f));
    addMoon("Charon", plutoIndex, 19591.0f, 1.586e21f, 1700.0f, glm::vec4(0.70f, 0.72f, 0.74f, 1.0f));

    return solarSystem;
}

int FindObjectIndexByName(const std::string& name) {
    for (size_t i = 0; i < objs.size(); ++i) {
        if (objs[i].name == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void FocusOnObject(int index) {
    if (index < 0 || index >= static_cast<int>(objs.size())) {
        return;
    }

    focusedObjectIndex = index;
    const Object& target = objs[index];
    float focusDistance = std::max(target.radius * 14.0f, 25000.0f);
    glm::vec3 offset(focusDistance * 0.45f, focusDistance * 0.22f, focusDistance * 1.75f);
    cameraPos = target.position + offset;
    SetCameraLookAt(target.position);
}

void SetCameraLookAt(const glm::vec3& target) {
    cameraFront = glm::normalize(target - cameraPos);
    pitch = glm::degrees(std::asin(cameraFront.y));
    yaw = glm::degrees(std::atan2(cameraFront.z, cameraFront.x));
}

void DrawOverlayLabels(GLFWwindow* window, const glm::mat4& view, const glm::mat4& projection) {
    HWND hwnd = glfwGetWin32Window(window);
    if (!hwnd) {
        return;
    }

    HDC hdc = GetDC(hwnd);
    if (!hdc) {
        return;
    }

    RECT clientRect;
    GetClientRect(hwnd, &clientRect);
    int width = clientRect.right - clientRect.left;
    int height = clientRect.bottom - clientRect.top;

    SetBkMode(hdc, TRANSPARENT);

    static HFONT labelFont = CreateFontA(
        -18, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, VARIABLE_PITCH, "Segoe UI"
    );
    HFONT previousFont = static_cast<HFONT>(SelectObject(hdc, labelFont));

    auto drawText = [&](int x, int y, COLORREF color, const std::string& text) {
        SetTextColor(hdc, RGB(0, 0, 0));
        TextOutA(hdc, x + 1, y + 1, text.c_str(), static_cast<int>(text.size()));
        SetTextColor(hdc, color);
        TextOutA(hdc, x, y, text.c_str(), static_cast<int>(text.size()));
    };

    glm::vec4 viewport(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
    for (size_t i = 0; i < objs.size(); ++i) {
        const Object& obj = objs[i];
        glm::vec3 screenPos = glm::project(obj.position, view, projection, viewport);
        if (screenPos.z < 0.0f || screenPos.z > 1.0f) {
            continue;
        }

        int x = static_cast<int>(screenPos.x) + 8;
        int y = static_cast<int>(viewport.w - screenPos.y);
        if (x < 0 || x > width - 140 || y < 0 || y > height - 20) {
            continue;
        }

        COLORREF color = (static_cast<int>(i) == focusedObjectIndex) ? RGB(255, 240, 120) : RGB(230, 230, 230);
        drawText(x, y, color, obj.name);
    }

    std::vector<std::string> helpLines = {
        "Focus: " + objs[focusedObjectIndex].name,
        "[ / ] cycle all bodies",
        "1-0 Sun to Pluto",
        "M Moon  I Io  E Europa  G Ganymede  C Callisto",
        "T Titan  R Triton  H Charon  Y Ceres  X Eris",
        "WASD move  Mouse look  Wheel zoom  Space/Shift up/down",
        "K hold to pause  Esc/Q quit"
    };

    int textY = 24;
    for (const std::string& line : helpLines) {
        drawText(24, textY, RGB(255, 255, 255), line);
        textY += 22;
    }

    SelectObject(hdc, previousFont);
    ReleaseDC(hwnd, hdc);
}


int main() {
    GLFWwindow* window = StartGLU();
    GLuint shaderProgram = CreateShaderProgram(vertexShaderSource, fragmentShaderSource);

    GLint modelLoc = glGetUniformLocation(shaderProgram, "model");
    GLint objectColorLoc = glGetUniformLocation(shaderProgram, "objectColor");
    glUseProgram(shaderProgram);

    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    //projection matrix
    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        static_cast<float>(windowWidth) / static_cast<float>(windowHeight),
        1000.0f,
        15000000000.0f
    );
    GLint projectionLoc = glGetUniformLocation(shaderProgram, "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
    cameraPos = glm::vec3(0.0f, 350000000.0f, 6500000000.0f);

    
    objs = CreateSolarSystem();
    focusedObjectIndex = 0;
    SetCameraLookAt(objs[focusedObjectIndex].position);
    std::vector<float> gridVertices = CreateGridVertices(10000000000.0f, 24, objs);
    CreateVBOVAO(gridVAO, gridVBO, gridVertices.data(), gridVertices.size());

    while (!glfwWindowShouldClose(window) && running == true) {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glfwSetKeyCallback(window, keyCallback);
        glfwSetMouseButtonCallback(window, mouseButtonCallback);
        UpdateCam(shaderProgram, cameraPos);
        if (!objs.empty() && objs.back().Initalizing) {
            if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
                // increase mass by 1% per second
                objs.back().mass *= 1.0 + 1.0 * deltaTime;
                
                // update radius based on new mass
                objs.back().radius = pow(
                    (3 * objs.back().mass / objs.back().density) / 
                    (4 * 3.14159265359f), 
                    1.0f/3.0f
                ) / sizeRatio;
                
                // update vertex data
                objs.back().UpdateVertices();
            }
        }

        // Draw the grid
        glUseProgram(shaderProgram);
        glUniform4f(objectColorLoc, 1.0f, 1.0f, 1.0f, 0.25f);
        glUniform1i(glGetUniformLocation(shaderProgram, "isGrid"), 1);
        glUniform1i(glGetUniformLocation(shaderProgram, "GLOW"), 0);
        gridVertices = UpdateGridVertices(gridVertices, objs);
        glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
        glBufferData(GL_ARRAY_BUFFER, gridVertices.size() * sizeof(float), gridVertices.data(), GL_DYNAMIC_DRAW);
        DrawGrid(shaderProgram, gridVAO, gridVertices.size());

        // Draw the triangles / sphere
        for(auto& obj : objs) {
            glUniform4f(objectColorLoc, obj.color.r, obj.color.g, obj.color.b, obj.color.a);

            for(auto& obj2 : objs){
                if(&obj2 != &obj && !obj.Initalizing && !obj2.Initalizing){
                    float dx = obj2.GetPos()[0] - obj.GetPos()[0];
                    float dy = obj2.GetPos()[1] - obj.GetPos()[1];
                    float dz = obj2.GetPos()[2] - obj.GetPos()[2];
                    float distance = sqrt(dx * dx + dy * dy + dz * dz);

                    if (distance > 0) {
                        std::vector<float> direction = {dx / distance, dy / distance, dz / distance};
                        distance *= 1000;
                        double Gforce = (G * obj.mass * obj2.mass) / (distance * distance);
                        

                        float acc1 = Gforce / obj.mass;
                        std::vector<float> acc = {direction[0] * acc1, direction[1]*acc1, direction[2]*acc1};
                        if(!pause){
                            obj.accelerate(acc[0], acc[1], acc[2]);
                        }

                        //collision
                        obj.velocity *= obj.CheckCollision(obj2);
                        if (verboseDebugLogs) {
                            std::cout << "radius: " << obj.radius << std::endl;
                        }
                    }
                }
            }
            if(obj.Initalizing){
                obj.radius = pow(((3 * obj.mass/obj.density)/(4 * 3.14159265359)), (1.0f/3.0f)) / 1000000;
                obj.UpdateVertices();
            }

            //update positions
            if(!pause){
                obj.UpdatePos();
            }
            
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, obj.position); // apply position
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            glUniform1i(glGetUniformLocation(shaderProgram, "isGrid"), 0);
            if(obj.glow){
                glUniform1i(glGetUniformLocation(shaderProgram, "GLOW"), 1);
            } else {
                glUniform1i(glGetUniformLocation(shaderProgram, "GLOW"), 0);
            }
            
            glBindVertexArray(obj.VAO);
            glDrawArrays(GL_TRIANGLES, 0, obj.vertexCount / 3);
        }
        
        glm::mat4 labelView = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        glfwSwapBuffers(window);
        DrawOverlayLabels(window, labelView, projection);
        glfwPollEvents();
    }

    for (auto& obj : objs) {
        glDeleteVertexArrays(1, &obj.VAO);
        glDeleteBuffers(1, &obj.VBO);
    }

    glDeleteVertexArrays(1, &gridVAO);
    glDeleteBuffers(1, &gridVBO);

    glDeleteProgram(shaderProgram);
    glfwTerminate();

    glfwTerminate();
    return 0;
}

GLFWwindow* StartGLU() {
    if (!glfwInit()) {
        std::cout << "Failed to initialize GLFW, panic" << std::endl;
        return nullptr;
    }
    GLFWmonitor* primaryMonitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* videoMode = glfwGetVideoMode(primaryMonitor);
    if (!primaryMonitor || !videoMode) {
        std::cerr << "Failed to get primary monitor video mode." << std::endl;
        glfwTerminate();
        return nullptr;
    }

    windowWidth = videoMode->width;
    windowHeight = videoMode->height;
    lastX = static_cast<float>(windowWidth) * 0.5f;
    lastY = static_cast<float>(windowHeight) * 0.5f;
    firstMouseSample = true;

    glfwWindowHint(GLFW_RED_BITS, videoMode->redBits);
    glfwWindowHint(GLFW_GREEN_BITS, videoMode->greenBits);
    glfwWindowHint(GLFW_BLUE_BITS, videoMode->blueBits);
    glfwWindowHint(GLFW_REFRESH_RATE, videoMode->refreshRate);

    GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "3D_TEST", primaryMonitor, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window." << std::endl;
        glfwTerminate();
        return nullptr;
    }
    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW." << std::endl;
        glfwTerminate();
        return nullptr;
    }

    glEnable(GL_DEPTH_TEST);
    glViewport(0, 0, windowWidth, windowHeight);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    return window;
}

GLuint CreateShaderProgram(const char* vertexSource, const char* fragmentSource) {
    // Vertex shader
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexSource, nullptr);
    glCompileShader(vertexShader);

    GLint success;
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(vertexShader, 512, nullptr, infoLog);
        std::cerr << "Vertex shader compilation failed: " << infoLog << std::endl;
    }

    // Fragment shader
    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentSource, nullptr);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(fragmentShader, 512, nullptr, infoLog);
        std::cerr << "Fragment shader compilation failed: " << infoLog << std::endl;
    }

    // Shader program
    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(shaderProgram, 512, nullptr, infoLog);
        std::cerr << "Shader program linking failed: " << infoLog << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return shaderProgram;
}
void CreateVBOVAO(GLuint& VAO, GLuint& VBO, const float* vertices, size_t vertexCount) {
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertexCount * sizeof(float), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void UpdateCam(GLuint shaderProgram, glm::vec3 cameraPos) {
    glUseProgram(shaderProgram);
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
    GLint viewLoc = glGetUniformLocation(shaderProgram, "view");
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    float cameraSpeed = CameraTranslationSpeed();
    bool shiftPressed = (mods & GLFW_MOD_SHIFT) != 0;
    
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_LEFT_BRACKET && !objs.empty()) {
            FocusOnObject((focusedObjectIndex - 1 + static_cast<int>(objs.size())) % static_cast<int>(objs.size()));
        }
        if (key == GLFW_KEY_RIGHT_BRACKET && !objs.empty()) {
            FocusOnObject((focusedObjectIndex + 1) % static_cast<int>(objs.size()));
        }
        if (key == GLFW_KEY_1) FocusOnObject(FindObjectIndexByName("Sun"));
        if (key == GLFW_KEY_2) FocusOnObject(FindObjectIndexByName("Mercury"));
        if (key == GLFW_KEY_3) FocusOnObject(FindObjectIndexByName("Venus"));
        if (key == GLFW_KEY_4) FocusOnObject(FindObjectIndexByName("Earth"));
        if (key == GLFW_KEY_5) FocusOnObject(FindObjectIndexByName("Mars"));
        if (key == GLFW_KEY_6) FocusOnObject(FindObjectIndexByName("Jupiter"));
        if (key == GLFW_KEY_7) FocusOnObject(FindObjectIndexByName("Saturn"));
        if (key == GLFW_KEY_8) FocusOnObject(FindObjectIndexByName("Uranus"));
        if (key == GLFW_KEY_9) FocusOnObject(FindObjectIndexByName("Neptune"));
        if (key == GLFW_KEY_0) FocusOnObject(FindObjectIndexByName("Pluto"));
        if (key == GLFW_KEY_M) FocusOnObject(FindObjectIndexByName("Moon"));
        if (key == GLFW_KEY_I) FocusOnObject(FindObjectIndexByName("Io"));
        if (key == GLFW_KEY_E) FocusOnObject(FindObjectIndexByName("Europa"));
        if (key == GLFW_KEY_G) FocusOnObject(FindObjectIndexByName("Ganymede"));
        if (key == GLFW_KEY_C) FocusOnObject(FindObjectIndexByName("Callisto"));
        if (key == GLFW_KEY_T) FocusOnObject(FindObjectIndexByName("Titan"));
        if (key == GLFW_KEY_R) FocusOnObject(FindObjectIndexByName("Triton"));
        if (key == GLFW_KEY_H) FocusOnObject(FindObjectIndexByName("Charon"));
        if (key == GLFW_KEY_Y) FocusOnObject(FindObjectIndexByName("Ceres"));
        if (key == GLFW_KEY_X) FocusOnObject(FindObjectIndexByName("Eris"));
    }


    if (glfwGetKey(window, GLFW_KEY_W)==GLFW_PRESS){
        cameraPos += cameraSpeed * cameraFront;
    }
    if (glfwGetKey(window, GLFW_KEY_S)==GLFW_PRESS){
        cameraPos -= cameraSpeed * cameraFront;
    }

    if (glfwGetKey(window, GLFW_KEY_A)==GLFW_PRESS){
        cameraPos -= cameraSpeed * glm::normalize(glm::cross(cameraFront, cameraUp));
    }
    if (glfwGetKey(window, GLFW_KEY_D)==GLFW_PRESS){
        cameraPos += cameraSpeed * glm::normalize(glm::cross(cameraFront, cameraUp));
    }

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS){
        cameraPos += cameraSpeed * cameraUp;
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS){
        cameraPos -= cameraSpeed * cameraUp;
    }

    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS){
        pause = true;
    }
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_RELEASE){
        pause = false;
    }
    
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS){
        glfwTerminate();
        glfwWindowShouldClose(window);
        running = false;
    }
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        running = false;
    }

    // init arrows pos up down left right
    if(!objs.empty() && objs[objs.size() - 1].Initalizing){
        if (key == GLFW_KEY_UP && (action == GLFW_PRESS || action == GLFW_REPEAT)){
            if (!shiftPressed) {
                objs[objs.size()-1].position[1] += objs[objs.size() - 1].radius * 0.2;
            }
        };
        if (key == GLFW_KEY_DOWN && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
            if (!shiftPressed) {
                objs[objs.size()-1].position[1] -= objs[objs.size() - 1].radius * 0.2;
            }
        }
        if(key == GLFW_KEY_RIGHT && (action == GLFW_PRESS || action == GLFW_REPEAT)){
            objs[objs.size()-1].position[0] += objs[objs.size() - 1].radius * 0.2;
        };
        if(key == GLFW_KEY_LEFT && (action == GLFW_PRESS || action == GLFW_REPEAT)){
            objs[objs.size()-1].position[0] -= objs[objs.size() - 1].radius * 0.2;
        };
        if (key == GLFW_KEY_UP && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
            objs[objs.size()-1].position[2] += objs[objs.size() - 1].radius * 0.2;
        };

        if (key == GLFW_KEY_DOWN && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
            objs[objs.size()-1].position[2] -= objs[objs.size() - 1].radius * 0.2;
        }
    };
    
};
void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouseSample) {
        lastX = static_cast<float>(xpos);
        lastY = static_cast<float>(ypos);
        firstMouseSample = false;
        return;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; 
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if(pitch > 89.0f) pitch = 89.0f;
    if(pitch < -89.0f) pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods){
    if (button == GLFW_MOUSE_BUTTON_LEFT){
        if (action == GLFW_PRESS){
            objs.emplace_back(glm::vec3(0.0, 0.0, 0.0), glm::vec3(0.0f, 0.0f, 0.0f), initMass);
            objs[objs.size()-1].Initalizing = true;
        };
        if (action == GLFW_RELEASE){
            objs[objs.size()-1].Initalizing = false;
            objs[objs.size()-1].Launched = true;
        };
    };
    if (!objs.empty() && button == GLFW_MOUSE_BUTTON_RIGHT && objs[objs.size()-1].Initalizing) {
        if (action == GLFW_PRESS || action == GLFW_REPEAT) {
            objs[objs.size()-1].mass *= 1.2;}
            if (verboseDebugLogs) {
                std::cout << "MASS: " << objs[objs.size()-1].mass << std::endl;
            }
    }
};
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset){
    float cameraSpeed = CameraTranslationSpeed() * 12.0f;
    if(yoffset>0){
        cameraPos += cameraSpeed * cameraFront;
    } else if(yoffset<0){
        cameraPos -= cameraSpeed * cameraFront;
    }
}

glm::vec3 sphericalToCartesian(float r, float theta, float phi){
    float x = r * sin(theta) * cos(phi);
    float y = r * cos(theta);
    float z = r * sin(theta) * sin(phi);
    return glm::vec3(x, y, z);
};
void DrawGrid(GLuint shaderProgram, GLuint gridVAO, size_t vertexCount) {
    glUseProgram(shaderProgram);
    glm::mat4 model = glm::mat4(1.0f); // Identity matrix for the grid
    GLint modelLoc = glGetUniformLocation(shaderProgram, "model");
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

    glBindVertexArray(gridVAO);
    glPointSize(5.0f);
    glDrawArrays(GL_LINES, 0, vertexCount / 3);
    glBindVertexArray(0);
}
std::vector<float> CreateGridVertices(float size, int divisions, const std::vector<Object>& objs) {
    std::vector<float> vertices;
    float step = size / divisions;
    float halfSize = size / 2.0f;

    // x axis
    for (int yStep = 3; yStep <= 3; ++yStep) {
        float y = -halfSize*0.3f + yStep * step;
        for (int zStep = 0; zStep <= divisions; ++zStep) {
            float z = -halfSize + zStep * step;
            for (int xStep = 0; xStep < divisions; ++xStep) {
                float xStart = -halfSize + xStep * step;
                float xEnd = xStart + step;
                vertices.push_back(xStart); vertices.push_back(y); vertices.push_back(z);
                vertices.push_back(xEnd);   vertices.push_back(y); vertices.push_back(z);
            }
        }
    }
    // zaxis
    for (int xStep = 0; xStep <= divisions; ++xStep) {
        float x = -halfSize + xStep * step;
        for (int yStep = 3; yStep <= 3; ++yStep) {
            float y = -halfSize*0.3f + yStep * step;
            for (int zStep = 0; zStep < divisions; ++zStep) {
                float zStart = -halfSize + zStep * step;
                float zEnd = zStart + step;
                vertices.push_back(x); vertices.push_back(y); vertices.push_back(zStart);
                vertices.push_back(x); vertices.push_back(y); vertices.push_back(zEnd);
            }
        }
    }

    

    return vertices;
}
std::vector<float> UpdateGridVertices(std::vector<float> vertices, const std::vector<Object>& objs){
    
    // centre of mass calc
    float totalMass = 0.0f;
    float comY = 0.0f;
    for (const auto& obj : objs) {
        if (obj.Initalizing) continue;
        comY += obj.mass * obj.position.y;
        totalMass += obj.mass;
    }
    if (totalMass > 0) comY /= totalMass;
    
    float originalMaxY = -std::numeric_limits<float>::infinity();
    for (int i = 0; i < vertices.size(); i += 3) {
        originalMaxY = std::max(originalMaxY, vertices[i+1]);
    }

    float verticalShift = comY - originalMaxY;
    if (verboseDebugLogs) {
        std::cout << "vertical shift: " << verticalShift
                  << " | comY: " << comY
                  << " | originalmaxy: " << originalMaxY << std::endl;
    }


    for (int i = 0; i < vertices.size(); i += 3) {

        // mass bending space
        glm::vec3 vertexPos(vertices[i], vertices[i+1], vertices[i+2]);
        glm::vec3 totalDisplacement(0.0f);
        for (const auto& obj : objs) {
            //f (obj.Initalizing) continue;

            glm::vec3 toObject = obj.GetPos() - vertexPos;
            float distance = glm::length(toObject);
            float distance_m = distance * 1000.0f;
            float rs = (2*G*obj.mass)/(c*c);

            float dz = 2 * sqrt(rs * (distance_m - rs));
            totalDisplacement.y += dz * 2.0f;
        }
        vertices[i+1] = totalDisplacement.y + -std::fabs(verticalShift);
    }

    return vertices;
}













