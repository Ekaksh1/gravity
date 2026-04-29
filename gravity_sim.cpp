#include "gl_utils.h"
#include "gravity_object.h"
#include "grid_utils.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <vector>

const char *vertexShaderSource = R"glsl(
#version 330 core
layout(location=0) in vec3 aPos;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
out float lightIntensity;
out vec3 localPos;
void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    vec3 worldPos = (model * vec4(aPos, 1.0)).xyz;
    vec3 normal = normalize(aPos);
    vec3 dirToCenter = normalize(-worldPos);
    lightIntensity = max(dot(normal, dirToCenter), 0.15);
    localPos = aPos;
})glsl";

const char *fragmentShaderSource = R"glsl(
#version 330 core
in float lightIntensity;
in vec3 localPos;
out vec4 FragColor;
uniform vec4 objectColor;
uniform vec4 secondaryColor;
uniform vec4 accentColor;
uniform bool isGrid;
uniform bool GLOW;
uniform bool haloPass;
uniform float uTime;
uniform int surfaceType;
uniform float patternScale;
uniform float atmosphereStrength;
void main() {
    if (isGrid) {
        FragColor = objectColor;
    } else if (GLOW) {
        vec3 n = normalize(localPos);
        float plasma = 0.5 + 0.5 * sin(uTime * 3.2 + n.x * 17.0 + n.y * 11.0 + n.z * 7.0);
        float granulation = 0.5 + 0.5 * sin((n.x + n.z) * 26.0 - uTime * 4.6);
        float heat = clamp(0.55 * plasma + 0.45 * granulation, 0.0, 1.0);
        vec3 deepOrange = vec3(0.95, 0.27, 0.02);
        vec3 brightOrange = vec3(1.0, 0.62, 0.10);
        vec3 hotCore = vec3(1.0, 0.95, 0.76);
        vec3 sunColor = mix(deepOrange, brightOrange, heat);
        sunColor = mix(sunColor, hotCore, 0.35 + plasma * 0.30);

        if (haloPass) {
            float haloPulse = 0.65 + 0.35 * sin(uTime * 2.0 + n.y * 8.0);
            vec3 haloColor = mix(deepOrange, hotCore, 0.6 + 0.4 * plasma);
            FragColor = vec4(haloColor, 0.14 * haloPulse);
        } else {
            FragColor = vec4(sunColor, objectColor.a);
        }
    } else {
        vec3 n = normalize(localPos);
        float s = max(patternScale, 0.1);
        float noise1 = 0.5 + 0.5 * sin(n.x * 11.0 * s + n.z * 7.0 * s + uTime * 0.07);
        float noise2 = 0.5 + 0.5 * sin(n.z * 15.0 * s - n.y * 9.0 * s - uTime * 0.05);
        float noise3 = 0.5 + 0.5 * sin((n.x + n.y - n.z) * 13.0 * s);
        float craterMask = smoothstep(0.58, 0.82, noise1 * noise2);
        float bands = 0.5 + 0.5 * sin(n.y * 22.0 * s + noise2 * 4.0);
        float swirls = 0.5 + 0.5 * sin((n.x * 10.0 + n.z * 14.0) * s + uTime * 0.08);
        float cloudMask = smoothstep(0.62, 0.85, noise2 + noise3 * 0.4);

        vec3 albedo = objectColor.rgb;
        if (surfaceType == 1) {
            albedo = mix(objectColor.rgb * 0.55, secondaryColor.rgb, craterMask);
            albedo = mix(albedo, accentColor.rgb, smoothstep(0.78, 0.96, noise3));
        } else if (surfaceType == 2) {
            float haze = 0.5 + 0.5 * sin((n.x + n.z) * 8.0 * s + noise1 * 2.5);
            albedo = mix(objectColor.rgb, secondaryColor.rgb, haze);
            albedo = mix(albedo, accentColor.rgb, smoothstep(0.68, 0.9, noise2));
        } else if (surfaceType == 3) {
            float continents = smoothstep(0.5, 0.72, noise1 * 0.7 + noise3 * 0.6);
            albedo = mix(objectColor.rgb, secondaryColor.rgb, continents);
            albedo = mix(albedo, accentColor.rgb, cloudMask);
        } else if (surfaceType == 4) {
            float dunes = 0.5 + 0.5 * sin((n.x * 9.0 - n.z * 12.0) * s);
            albedo = mix(objectColor.rgb * 0.8, secondaryColor.rgb, dunes);
            albedo = mix(albedo, accentColor.rgb, smoothstep(0.7, 0.92, noise2));
        } else if (surfaceType == 5) {
            float broadBands = 0.5 + 0.5 * sin(n.y * 28.0 * s + swirls * 3.0);
            float storm = smoothstep(0.72, 0.9, sin((n.x * 18.0 - n.y * 6.0) * s + 1.2) * 0.5 + 0.5);
            albedo = mix(objectColor.rgb, secondaryColor.rgb, broadBands);
            albedo = mix(albedo, accentColor.rgb, storm * 0.6);
        } else if (surfaceType == 6) {
            float softBands = 0.5 + 0.5 * sin(n.y * 20.0 * s + noise1 * 2.0);
            albedo = mix(objectColor.rgb, secondaryColor.rgb, softBands);
            albedo = mix(albedo, accentColor.rgb, smoothstep(0.78, 0.94, noise3) * 0.35);
        } else if (surfaceType == 7) {
            float calmBands = 0.5 + 0.5 * sin(n.y * 10.0 * s + noise2);
            albedo = mix(objectColor.rgb, secondaryColor.rgb, calmBands * 0.45);
            albedo = mix(albedo, accentColor.rgb, smoothstep(0.82, 0.96, noise1) * 0.18);
        } else if (surfaceType == 8) {
            float deepBands = 0.5 + 0.5 * sin(n.y * 14.0 * s + noise2 * 1.8);
            float storm = smoothstep(0.74, 0.95, sin((n.x * 16.0 + n.z * 8.0) * s + 0.4) * 0.5 + 0.5);
            albedo = mix(objectColor.rgb, secondaryColor.rgb, deepBands * 0.55);
            albedo = mix(albedo, accentColor.rgb, storm * 0.35);
        } else {
            float terrain = clamp(0.55 * bands + 0.45 * noise2, 0.0, 1.0);
            vec3 darker = objectColor.rgb * 0.72;
            vec3 lighter = min(objectColor.rgb * 1.18, vec3(1.0));
            albedo = mix(darker, lighter, terrain);
        }
        float rim = pow(1.0 - max(dot(n, vec3(0.0, 0.0, 1.0)), 0.0), 2.4);
        float fade = smoothstep(0.0, 10.0, lightIntensity * 10.0);
        vec3 lit = albedo * fade;
        lit += accentColor.rgb * rim * atmosphereStrength * 0.35;
        FragColor = vec4(lit, objectColor.a);
    }
})glsl";

bool running = true;
bool pause = true;
glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 1.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
float lastX = 400.0, lastY = 300.0;
float yaw = -90;
float pitch = 0.0;
float deltaTime = 0.0;
float lastFrame = 0.0;

const double G = 6.6743e-11; // m^3 kg^-1 s^-2
const float c = 299792458.0;
float initMass = float(pow(10, 22));
constexpr float kRadiusScale = 30000.0f;
constexpr float kPreviewRadiusScale = 1000000.0f;
constexpr float kPlanetRadiusScale = 12000.0f;
constexpr float kMercuryRadiusScale = 14000.0f;
constexpr float kVenusRadiusScale = 12500.0f;
constexpr float kJupiterRadiusScale = 22000.0f;
constexpr float kSaturnRadiusScale = 21000.0f;
constexpr float kIceGiantRadiusScale = 18000.0f;
constexpr float kMetersPerWorldUnit = 1000.0f;
constexpr float kSimulationSpeed = 18.0f;
constexpr float kOrbitPlaneY = 0.0f;
constexpr float kGridWarpStrength = 0.12f;
constexpr float kSunWarpRadius = 8000.0f;
constexpr float kPlanetWarpRadius = 3500.0f;
constexpr float kGravityVectorScale = 4200.0f;
constexpr size_t kMaxTrailPoints = 140;

void keyCallback(GLFWwindow *window, int key, int scancode, int action, int mods);
void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods);
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);
void framebufferSizeCallback(GLFWwindow *window, int width, int height);

void mouse_callback(GLFWwindow *window, double xpos, double ypos);
std::vector<Object> objs = {};

std::vector<float> CreateGridVertices(float size, int divisions, const glm::vec3 &center);
std::vector<float> UpdateGridVertices(std::vector<float> vertices, const std::vector<Object> &objs);
glm::vec3 ComputeOrbitVelocity(const glm::vec3 &position, const glm::vec3 &center, float centralMass, float orbitDirection = 1.0f);
glm::vec3 ComputeAccelerationFrom(const Object &object, const Object &attractor);
void ResolveCollisions(std::vector<Object> &objects);
void UpdateTrails(std::vector<Object> &objects);
void DrawDynamicLines(GLuint shaderProgram, GLuint vao, GLuint vbo, const std::vector<float> &vertices, GLenum mode,
                      GLint modelLoc, GLint objectColorLoc, GLint secondaryColorLoc, GLint accentColorLoc,
                      GLint surfaceTypeLoc, GLint patternScaleLoc, GLint atmosphereStrengthLoc, const glm::vec4 &color);
void DrawGravityDebug(GLuint shaderProgram, GLuint vao, GLuint vbo, GLint modelLoc, GLint objectColorLoc,
                      GLint secondaryColorLoc, GLint accentColorLoc, GLint surfaceTypeLoc, GLint patternScaleLoc,
                      GLint atmosphereStrengthLoc, const std::vector<Object> &objects);
void PrintTelemetry(const std::vector<Object> &objects, float simulationTime, bool paused);
void InitializeTelemetryConsole();
void ResetTelemetryCursor();

GLuint gridVAO, gridVBO;
GLuint debugVAO, debugVBO;

int windowWidth = 800;
int windowHeight = 600;
GLuint shaderProgram = 0;

void ApplyPlanetMaterial(Object &obj, int surfaceType, glm::vec4 secondaryColor, glm::vec4 accentColor, float patternScale, float atmosphereStrength);

int main()
{
    GLFWwindow *window = StartGLU("3D_TEST", 800, 600, true);
    windowWidth = 800;
    windowHeight = 600;
    shaderProgram = CreateShaderProgram(vertexShaderSource, fragmentShaderSource);

    GLint modelLoc = glGetUniformLocation(shaderProgram, "model");
    GLint objectColorLoc = glGetUniformLocation(shaderProgram, "objectColor");
    GLint secondaryColorLoc = glGetUniformLocation(shaderProgram, "secondaryColor");
    GLint accentColorLoc = glGetUniformLocation(shaderProgram, "accentColor");
    GLint timeLoc = glGetUniformLocation(shaderProgram, "uTime");
    GLint surfaceTypeLoc = glGetUniformLocation(shaderProgram, "surfaceType");
    GLint patternScaleLoc = glGetUniformLocation(shaderProgram, "patternScale");
    GLint atmosphereStrengthLoc = glGetUniformLocation(shaderProgram, "atmosphereStrength");
    glUseProgram(shaderProgram);
    float debugVertex[3] = {0.0f, 0.0f, 0.0f};
    CreateVBOVAO(debugVAO, debugVBO, debugVertex, 3);

    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // projection matrix
    glm::mat4 projection = glm::perspective(glm::radians(70.0f), static_cast<float>(windowWidth) / static_cast<float>(windowHeight), 0.1f, 750000.0f);
    GLint projectionLoc = glGetUniformLocation(shaderProgram, "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
    cameraPos = glm::vec3(0.0f, 3000.0f, 24000.0f);
    pitch = -7.0f;
    glm::vec3 initialFront;
    initialFront.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    initialFront.y = sin(glm::radians(pitch));
    initialFront.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(initialFront);

    objs = {
        // Object(glm::vec3(3844, 0, 0), glm::vec3(0, 0, 228), 7.34767309*pow(10, 22), 3344),
        // Object(glm::vec3(0, 0, 0), glm::vec3(0, 0, 0), 1.989 * pow(10, 30), 5515, glm::vec4(1.0f, 0.929f, 0.176f, 1.0f)),
        // Object(glm::vec3(0, 0, 0), glm::vec3(0, 0, 0), 5.97219*pow(10, 24), 5515, glm::vec4(0.0f, 1.0f, 1.0f, 1.0f)),
        Object(glm::vec3(0, kOrbitPlaneY, 1800), glm::vec3(0, 0, 0), 3.3011 * pow(10, 21), kMercuryRadiusScale, 5427, glm::vec4(0.72f, 0.62f, 0.54f, 1.0f), false, false, glm::vec4(0.82f, 0.76f, 0.63f, 0.82f), 1.4f, 2.4f, "Mercury", 0.0124f),
        Object(glm::vec3(2100, kOrbitPlaneY, -120), glm::vec3(0, 0, 0), 4.8675 * pow(10, 22), kVenusRadiusScale, 5243, glm::vec4(0.89f, 0.72f, 0.43f, 1.0f), false, false, glm::vec4(0.82f, 0.76f, 0.63f, 0.82f), 1.4f, 2.4f, "Venus", -0.00027f),
        Object(glm::vec3(-2600, kOrbitPlaneY, -250), glm::vec3(0, 0, 0), 5.97219 * pow(10, 22), kPlanetRadiusScale, 5515, glm::vec4(0.16f, 0.48f, 0.95f, 1.0f), false, false, glm::vec4(0.82f, 0.76f, 0.63f, 0.82f), 1.4f, 2.4f, "Earth", 0.0000727f),
        Object(glm::vec3(3600, kOrbitPlaneY, -180), glm::vec3(0, 0, 0), 6.4171 * pow(10, 21), kPlanetRadiusScale, 3933, glm::vec4(0.83f, 0.39f, 0.20f, 1.0f), false, false, glm::vec4(0.82f, 0.76f, 0.63f, 0.82f), 1.4f, 2.4f, "Mars", 0.0000723f),
        Object(glm::vec3(-5600, kOrbitPlaneY, 260), glm::vec3(0, 0, 0), 1.89813 * pow(10, 24), kJupiterRadiusScale, 1326, glm::vec4(0.82f, 0.67f, 0.50f, 1.0f), false, false, glm::vec4(0.82f, 0.76f, 0.63f, 0.82f), 1.4f, 2.4f, "Jupiter", 0.000176f),
        Object(glm::vec3(7600, kOrbitPlaneY, -820), glm::vec3(0, 0, 0), 5.6834 * pow(10, 23), kSaturnRadiusScale, 687, glm::vec4(0.86f, 0.78f, 0.58f, 1.0f), false, true, glm::vec4(0.84f, 0.79f, 0.66f, 0.78f), 1.55f, 2.85f, "Saturn", 0.000164f),
        Object(glm::vec3(-9800, kOrbitPlaneY, 620), glm::vec3(0, 0, 0), 8.6810 * pow(10, 22), kIceGiantRadiusScale, 1271, glm::vec4(0.56f, 0.83f, 0.90f, 1.0f), false, false, glm::vec4(0.82f, 0.76f, 0.63f, 0.82f), 1.4f, 2.4f, "Uranus", -0.000101f),
        Object(glm::vec3(11800, kOrbitPlaneY, 1380), glm::vec3(0, 0, 0), 1.02413 * pow(10, 23), kIceGiantRadiusScale, 1638, glm::vec4(0.20f, 0.40f, 0.92f, 1.0f), false, false, glm::vec4(0.82f, 0.76f, 0.63f, 0.82f), 1.4f, 2.4f, "Neptune", 0.000108f),
        Object(glm::vec3(0, kOrbitPlaneY, -350), glm::vec3(0, 0, 0), 1.989 * pow(10, 25), kRadiusScale, 5515, glm::vec4(1.0f, 0.929f, 0.176f, 1.0f), true, false, glm::vec4(0.82f, 0.76f, 0.63f, 0.82f), 1.4f, 2.4f, "Sun", 0.0000277f),

    };
    ApplyPlanetMaterial(objs[0], 1, glm::vec4(0.46f, 0.41f, 0.37f, 1.0f), glm::vec4(0.82f, 0.78f, 0.72f, 1.0f), 1.15f, 0.03f);
    ApplyPlanetMaterial(objs[1], 2, glm::vec4(0.74f, 0.55f, 0.30f, 1.0f), glm::vec4(0.96f, 0.84f, 0.58f, 1.0f), 0.9f, 0.1f);
    ApplyPlanetMaterial(objs[2], 3, glm::vec4(0.19f, 0.52f, 0.23f, 1.0f), glm::vec4(0.96f, 0.98f, 1.0f, 1.0f), 1.0f, 0.22f);
    ApplyPlanetMaterial(objs[3], 4, glm::vec4(0.60f, 0.26f, 0.13f, 1.0f), glm::vec4(0.95f, 0.70f, 0.44f, 1.0f), 1.05f, 0.06f);
    ApplyPlanetMaterial(objs[4], 5, glm::vec4(0.69f, 0.54f, 0.37f, 1.0f), glm::vec4(0.88f, 0.74f, 0.62f, 1.0f), 0.85f, 0.08f);
    ApplyPlanetMaterial(objs[5], 6, glm::vec4(0.74f, 0.67f, 0.49f, 1.0f), glm::vec4(0.95f, 0.87f, 0.72f, 1.0f), 0.72f, 0.08f);
    ApplyPlanetMaterial(objs[6], 7, glm::vec4(0.70f, 0.91f, 0.95f, 1.0f), glm::vec4(0.87f, 0.98f, 1.0f, 1.0f), 0.68f, 0.1f);
    ApplyPlanetMaterial(objs[7], 8, glm::vec4(0.14f, 0.30f, 0.74f, 1.0f), glm::vec4(0.74f, 0.89f, 1.0f, 1.0f), 0.9f, 0.14f);
    const glm::vec3 sunPosition = objs.back().position;
    const float sunMass = objs.back().mass;
    for (size_t i = 0; i + 1 < objs.size(); ++i)
    {
        objs[i].velocity = ComputeOrbitVelocity(objs[i].position, sunPosition, sunMass, 1.0f);
    }
    std::vector<float> gridVertices = CreateGridVertices(20000.0f, 25, cameraPos);
    CreateVBOVAO(gridVAO, gridVBO, gridVertices.data(), gridVertices.size());
    InitializeTelemetryConsole();
    float telemetryTimer = 0.0f;
    float simulationTime = 0.0f;

    while (!glfwWindowShouldClose(window) && running == true)
    {
        float currentFrame = glfwGetTime();
        deltaTime = std::min(currentFrame - lastFrame, 0.05f);
        lastFrame = currentFrame;
        float simulationDelta = deltaTime * kSimulationSpeed;
        telemetryTimer += deltaTime;
        if (!pause)
        {
            simulationTime += simulationDelta;
        }

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glfwSetKeyCallback(window, keyCallback);
        glfwSetMouseButtonCallback(window, mouseButtonCallback);

        // Update projection matrix with current window dimensions
        glm::mat4 projection = glm::perspective(glm::radians(70.0f), static_cast<float>(windowWidth) / static_cast<float>(windowHeight), 0.1f, 750000.0f);
        GLint projectionLoc = glGetUniformLocation(shaderProgram, "projection");
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

        UpdateViewMatrix(shaderProgram, cameraPos, cameraFront, cameraUp);
        if (!objs.empty() && objs.back().Initalizing)
        {
            if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
            {
                // increase mass by 1% per second
                objs.back().mass *= 1.0 + 1.0 * deltaTime;

                // update radius based on new mass
                objs.back().UpdateRadius();

                // update vertex data
                objs.back().UpdateVertices();
            }
        }

        if (!pause)
        {
            std::vector<glm::vec3> accelerations(objs.size(), glm::vec3(0.0f));
            for (size_t i = 0; i < objs.size(); ++i)
            {
                if (objs[i].Initalizing || objs[i].glow)
                {
                    continue;
                }

                for (size_t j = 0; j < objs.size(); ++j)
                {
                    if (i == j || objs[j].Initalizing)
                    {
                        continue;
                    }
                    accelerations[i] += ComputeAccelerationFrom(objs[i], objs[j]);
                }
            }

            for (size_t i = 0; i < objs.size(); ++i)
            {
                if (objs[i].Initalizing || objs[i].glow)
                {
                    continue;
                }
                objs[i].ApplyAcceleration(accelerations[i], simulationDelta);
                objs[i].gravityVector = accelerations[i];
                objs[i].IntegratePosition(simulationDelta);
            }

            ResolveCollisions(objs);
        }

        // Update rotations
        for (auto &obj : objs)
        {
            obj.UpdateRotation(simulationDelta);
        }

        for (auto &obj : objs)
        {
            if (obj.glow)
            {
                obj.velocity = glm::vec3(0.0f);
            }
            if (obj.Initalizing)
            {
                obj.radius = ComputeRadius(obj.mass, obj.density, kPreviewRadiusScale);
                obj.UpdateVertices();
                obj.trailPoints.clear();
            }
        }
        UpdateTrails(objs);
        if (telemetryTimer >= 0.5f)
        {
            PrintTelemetry(objs, simulationTime, pause);
            telemetryTimer = 0.0f;
        }

        // Draw the grid
        glUseProgram(shaderProgram);
        glUniform1f(timeLoc, currentFrame);
        glUniform4f(objectColorLoc, 1.0f, 1.0f, 1.0f, 0.25f);
        glUniform4f(secondaryColorLoc, 1.0f, 1.0f, 1.0f, 1.0f);
        glUniform4f(accentColorLoc, 1.0f, 1.0f, 1.0f, 1.0f);
        glUniform1i(glGetUniformLocation(shaderProgram, "isGrid"), 1);
        glUniform1i(glGetUniformLocation(shaderProgram, "GLOW"), 0);
        glUniform1i(glGetUniformLocation(shaderProgram, "haloPass"), 0);
        glUniform1i(surfaceTypeLoc, 0);
        glUniform1f(patternScaleLoc, 1.0f);
        glUniform1f(atmosphereStrengthLoc, 0.0f);
        std::vector<float> baseGridVertices = CreateGridVertices(20000.0f, 25, cameraPos);
        gridVertices = UpdateGridVertices(baseGridVertices, objs);
        glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
        glBufferData(GL_ARRAY_BUFFER, gridVertices.size() * sizeof(float), gridVertices.data(), GL_DYNAMIC_DRAW);
        DrawGrid(shaderProgram, gridVAO, gridVertices.size());
        DrawGravityDebug(shaderProgram, debugVAO, debugVBO, modelLoc, objectColorLoc, secondaryColorLoc, accentColorLoc,
                         surfaceTypeLoc, patternScaleLoc, atmosphereStrengthLoc, objs);

        // Draw the triangles / sphere
        for (auto &obj : objs)
        {
            glUniform4f(objectColorLoc, obj.color.r, obj.color.g, obj.color.b, obj.color.a);
            glUniform4f(secondaryColorLoc, obj.secondaryColor.r, obj.secondaryColor.g, obj.secondaryColor.b, obj.secondaryColor.a);
            glUniform4f(accentColorLoc, obj.accentColor.r, obj.accentColor.g, obj.accentColor.b, obj.accentColor.a);
            glUniform1i(surfaceTypeLoc, obj.surfaceType);
            glUniform1f(patternScaleLoc, obj.patternScale);
            glUniform1f(atmosphereStrengthLoc, obj.atmosphereStrength);

            glm::mat4 model = glm::mat4(1.0f);
            glUniform1i(glGetUniformLocation(shaderProgram, "isGrid"), 0);
            if (obj.glow)
            {
                glm::mat4 haloModel = glm::translate(model, obj.position);
                haloModel = glm::scale(haloModel, glm::vec3(1.55f));
                glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(haloModel));
                glUniform1i(glGetUniformLocation(shaderProgram, "GLOW"), 1);
                glUniform1i(glGetUniformLocation(shaderProgram, "haloPass"), 1);
                glDepthMask(GL_FALSE);
                glBindVertexArray(obj.VAO);
                glDrawArrays(GL_TRIANGLES, 0, obj.vertexCount / 3);
                glDepthMask(GL_TRUE);
            }
            else
            {
                glUniform1i(glGetUniformLocation(shaderProgram, "GLOW"), 0);
                glUniform1i(glGetUniformLocation(shaderProgram, "haloPass"), 0);
            }

            model = glm::translate(model, obj.position);
            model = model * obj.GetRotationMatrix();
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            if (obj.glow)
            {
                glUniform1i(glGetUniformLocation(shaderProgram, "haloPass"), 0);
            }

            if (obj.hasRing)
            {
                glUniform4f(objectColorLoc, obj.ringColor.r, obj.ringColor.g, obj.ringColor.b, obj.ringColor.a);
                glUniform4f(secondaryColorLoc, obj.ringColor.r * 0.92f, obj.ringColor.g * 0.92f, obj.ringColor.b * 0.92f, obj.ringColor.a);
                glUniform4f(accentColorLoc, 0.98f, 0.94f, 0.84f, 1.0f);
                glUniform1i(glGetUniformLocation(shaderProgram, "isGrid"), 1);
                glUniform1i(glGetUniformLocation(shaderProgram, "GLOW"), 0);
                glUniform1i(glGetUniformLocation(shaderProgram, "haloPass"), 0);
                glUniform1i(surfaceTypeLoc, 0);
                glUniform1f(patternScaleLoc, 1.0f);
                glUniform1f(atmosphereStrengthLoc, 0.0f);
                glBindVertexArray(obj.ringVAO);
                glDrawArrays(GL_TRIANGLES, 0, obj.ringVertexCount / 3);
                glUniform4f(objectColorLoc, obj.color.r, obj.color.g, obj.color.b, obj.color.a);
                glUniform4f(secondaryColorLoc, obj.secondaryColor.r, obj.secondaryColor.g, obj.secondaryColor.b, obj.secondaryColor.a);
                glUniform4f(accentColorLoc, obj.accentColor.r, obj.accentColor.g, obj.accentColor.b, obj.accentColor.a);
                glUniform1i(glGetUniformLocation(shaderProgram, "isGrid"), 0);
                glUniform1i(surfaceTypeLoc, obj.surfaceType);
                glUniform1f(patternScaleLoc, obj.patternScale);
                glUniform1f(atmosphereStrengthLoc, obj.atmosphereStrength);
            }

            glBindVertexArray(obj.VAO);
            glDrawArrays(GL_TRIANGLES, 0, obj.vertexCount / 3);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    for (auto &obj : objs)
    {
        glDeleteVertexArrays(1, &obj.VAO);
        glDeleteBuffers(1, &obj.VBO);
        if (obj.hasRing)
        {
            glDeleteVertexArrays(1, &obj.ringVAO);
            glDeleteBuffers(1, &obj.ringVBO);
        }
    }

    glDeleteVertexArrays(1, &gridVAO);
    glDeleteBuffers(1, &gridVBO);
    glDeleteVertexArrays(1, &debugVAO);
    glDeleteBuffers(1, &debugVBO);

    glDeleteProgram(shaderProgram);
    glfwTerminate();

    glfwTerminate();
    return 0;
}

void keyCallback(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    float cameraSpeed = 10000.0f * deltaTime;
    bool shiftPressed = (mods & GLFW_MOD_SHIFT) != 0;
    Object &lastObj = objs[objs.size() - 1];

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    {
        cameraPos += cameraSpeed * cameraFront;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    {
        cameraPos -= cameraSpeed * cameraFront;
    }

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    {
        cameraPos -= cameraSpeed * glm::normalize(glm::cross(cameraFront, cameraUp));
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    {
        cameraPos += cameraSpeed * glm::normalize(glm::cross(cameraFront, cameraUp));
    }

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    {
        cameraPos += cameraSpeed * cameraUp;
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
    {
        cameraPos -= cameraSpeed * cameraUp;
    }

    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS)
    {
        pause = true;
    }
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_RELEASE)
    {
        pause = false;
    }

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        running = false;
    }
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        running = false;
    }

    // init arrows pos up down left right
    if (!objs.empty() && objs[objs.size() - 1].Initalizing)
    {
        if (key == GLFW_KEY_UP && (action == GLFW_PRESS || action == GLFW_REPEAT))
        {
            if (!shiftPressed)
            {
                objs[objs.size() - 1].position[1] += objs[objs.size() - 1].radius * 0.2;
            }
        };
        if (key == GLFW_KEY_DOWN && (action == GLFW_PRESS || action == GLFW_REPEAT))
        {
            if (!shiftPressed)
            {
                objs[objs.size() - 1].position[1] -= objs[objs.size() - 1].radius * 0.2;
            }
        }
        if (key == GLFW_KEY_RIGHT && (action == GLFW_PRESS || action == GLFW_REPEAT))
        {
            objs[objs.size() - 1].position[0] += objs[objs.size() - 1].radius * 0.2;
        };
        if (key == GLFW_KEY_LEFT && (action == GLFW_PRESS || action == GLFW_REPEAT))
        {
            objs[objs.size() - 1].position[0] -= objs[objs.size() - 1].radius * 0.2;
        };
        if (key == GLFW_KEY_UP && (action == GLFW_PRESS || action == GLFW_REPEAT))
        {
            objs[objs.size() - 1].position[2] += objs[objs.size() - 1].radius * 0.2;
        };

        if (key == GLFW_KEY_DOWN && (action == GLFW_PRESS || action == GLFW_REPEAT))
        {
            objs[objs.size() - 1].position[2] -= objs[objs.size() - 1].radius * 0.2;
        }
    };
};
void mouse_callback(GLFWwindow *window, double xpos, double ypos)
{

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f)
        pitch = 89.0f;
    if (pitch < -89.0f)
        pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}
void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        if (action == GLFW_PRESS)
        {
            objs.emplace_back(glm::vec3(0.0, 0.0, 0.0), glm::vec3(0.0f, 0.0f, 0.0f), initMass, kRadiusScale);
            objs[objs.size() - 1].Initalizing = true;
        };
        if (action == GLFW_RELEASE)
        {
            objs[objs.size() - 1].Initalizing = false;
            objs[objs.size() - 1].Launched = true;
        };
    };
    if (!objs.empty() && button == GLFW_MOUSE_BUTTON_RIGHT && objs[objs.size() - 1].Initalizing)
    {
        if (action == GLFW_PRESS || action == GLFW_REPEAT)
        {
            objs[objs.size() - 1].mass *= 1.2;
        }
    }
};
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset)
{
    float cameraSpeed = 250000.0f * deltaTime;
    if (yoffset > 0)
    {
        cameraPos += cameraSpeed * cameraFront;
    }
    else if (yoffset < 0)
    {
        cameraPos -= cameraSpeed * cameraFront;
    }
}

void framebufferSizeCallback(GLFWwindow *window, int width, int height)
{
    windowWidth = width;
    windowHeight = height;
    glViewport(0, 0, width, height);
}

std::vector<float> CreateGridVertices(float size, int divisions, const glm::vec3 &center)
{
    return CreateBaseGridVertices(size, divisions, center.x, center.z);
}

void ApplyPlanetMaterial(Object &obj, int surfaceType, glm::vec4 secondaryColor, glm::vec4 accentColor, float patternScale, float atmosphereStrength)
{
    obj.surfaceType = surfaceType;
    obj.secondaryColor = secondaryColor;
    obj.accentColor = accentColor;
    obj.patternScale = patternScale;
    obj.atmosphereStrength = atmosphereStrength;
}

glm::vec3 ComputeOrbitVelocity(const glm::vec3 &position, const glm::vec3 &center, float centralMass, float orbitDirection)
{
    glm::vec3 radial = position - center;
    glm::vec3 planarRadial = glm::vec3(radial.x, 0.0f, radial.z);
    float planarDistance = glm::length(planarRadial);
    if (planarDistance <= 0.0f)
    {
        return glm::vec3(0.0f);
    }

    float orbitalSpeedMetersPerSecond = std::sqrt(static_cast<float>(G) * centralMass / (planarDistance * kMetersPerWorldUnit));
    glm::vec3 tangent = glm::normalize(glm::cross(glm::vec3(0.0f, orbitDirection, 0.0f), planarRadial));
    return tangent * (orbitalSpeedMetersPerSecond / kMetersPerWorldUnit);
}

glm::vec3 ComputeAccelerationFrom(const Object &object, const Object &attractor)
{
    glm::vec3 offset = attractor.GetPos() - object.GetPos();
    float distanceUnits = glm::length(offset);
    if (distanceUnits <= 0.0001f)
    {
        return glm::vec3(0.0f);
    }

    float distanceMeters = distanceUnits * kMetersPerWorldUnit;
    float accelerationMetersPerSecondSq = static_cast<float>(G * attractor.mass / (distanceMeters * distanceMeters));
    glm::vec3 direction = offset / distanceUnits;
    return direction * (accelerationMetersPerSecondSq / kMetersPerWorldUnit);
}

void ResolveCollisions(std::vector<Object> &objects)
{
    for (size_t i = 0; i < objects.size(); ++i)
    {
        size_t j = i + 1;
        while (j < objects.size())
        {
            Object &a = objects[i];
            Object &b = objects[j];

            if (a.Initalizing || b.Initalizing)
            {
                ++j;
                continue;
            }

            glm::vec3 delta = b.position - a.position;
            float distance = glm::length(delta);
            float minDistance = a.radius + b.radius;
            if (distance >= minDistance)
            {
                ++j;
                continue;
            }

            if (b.mass > a.mass)
            {
                std::swap(objects[i], objects[j]);
            }

            Object &survivor = objects[i];
            Object &absorbed = objects[j];
            float totalMass = survivor.mass + absorbed.mass;
            if (totalMass <= 0.0f)
            {
                ++j;
                continue;
            }

            survivor.position = (survivor.position * survivor.mass + absorbed.position * absorbed.mass) / totalMass;
            survivor.velocity = (survivor.velocity * survivor.mass + absorbed.velocity * absorbed.mass) / totalMass;
            survivor.density = (survivor.density * survivor.mass + absorbed.density * absorbed.mass) / totalMass;
            survivor.color = (survivor.color * survivor.mass + absorbed.color * absorbed.mass) / totalMass;
            survivor.secondaryColor = (survivor.secondaryColor * survivor.mass + absorbed.secondaryColor * absorbed.mass) / totalMass;
            survivor.accentColor = (survivor.accentColor * survivor.mass + absorbed.accentColor * absorbed.mass) / totalMass;
            survivor.patternScale = (survivor.patternScale * survivor.mass + absorbed.patternScale * absorbed.mass) / totalMass;
            survivor.atmosphereStrength = std::max(survivor.atmosphereStrength, absorbed.atmosphereStrength);
            survivor.gravityVector = (survivor.gravityVector * survivor.mass + absorbed.gravityVector * absorbed.mass) / totalMass;
            survivor.mass = totalMass;
            survivor.glow = survivor.glow || absorbed.glow;
            survivor.trailPoints.insert(survivor.trailPoints.end(), absorbed.trailPoints.begin(), absorbed.trailPoints.end());
            if (survivor.trailPoints.size() > kMaxTrailPoints)
            {
                survivor.trailPoints.erase(survivor.trailPoints.begin(),
                                           survivor.trailPoints.begin() + (survivor.trailPoints.size() - kMaxTrailPoints));
            }

            if (!survivor.hasRing && absorbed.hasRing && !survivor.glow)
            {
                survivor.hasRing = true;
                survivor.ringColor = absorbed.ringColor;
                survivor.ringInnerScale = absorbed.ringInnerScale;
                survivor.ringOuterScale = absorbed.ringOuterScale;
                std::vector<float> ringVertices = survivor.DrawRing();
                survivor.ringVertexCount = ringVertices.size();
                CreateVBOVAO(survivor.ringVAO, survivor.ringVBO, ringVertices.data(), survivor.ringVertexCount);
            }

            if (absorbed.hasRing)
            {
                glDeleteVertexArrays(1, &absorbed.ringVAO);
                glDeleteBuffers(1, &absorbed.ringVBO);
            }
            glDeleteVertexArrays(1, &absorbed.VAO);
            glDeleteBuffers(1, &absorbed.VBO);

            survivor.UpdateRadius();
            survivor.UpdateVertices();
            objects.erase(objects.begin() + j);
        }
    }
}

void UpdateTrails(std::vector<Object> &objects)
{
    for (auto &obj : objects)
    {
        if (obj.Initalizing || obj.glow)
        {
            continue;
        }

        float sampleDistance = std::max(obj.radius * 0.35f, 80.0f);
        if (obj.trailPoints.empty() || glm::distance(obj.trailPoints.back(), obj.position) >= sampleDistance)
        {
            obj.trailPoints.push_back(obj.position);
            if (obj.trailPoints.size() > kMaxTrailPoints)
            {
                obj.trailPoints.erase(obj.trailPoints.begin());
            }
        }
    }
}

void DrawDynamicLines(GLuint shaderProgram, GLuint vao, GLuint vbo, const std::vector<float> &vertices, GLenum mode,
                      GLint modelLoc, GLint objectColorLoc, GLint secondaryColorLoc, GLint accentColorLoc,
                      GLint surfaceTypeLoc, GLint patternScaleLoc, GLint atmosphereStrengthLoc, const glm::vec4 &color)
{
    if (vertices.size() < 6)
    {
        return;
    }

    glUseProgram(shaderProgram);
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(glm::mat4(1.0f)));
    glUniform4f(objectColorLoc, color.r, color.g, color.b, color.a);
    glUniform4f(secondaryColorLoc, color.r, color.g, color.b, color.a);
    glUniform4f(accentColorLoc, color.r, color.g, color.b, color.a);
    glUniform1i(glGetUniformLocation(shaderProgram, "isGrid"), 1);
    glUniform1i(glGetUniformLocation(shaderProgram, "GLOW"), 0);
    glUniform1i(glGetUniformLocation(shaderProgram, "haloPass"), 0);
    glUniform1i(surfaceTypeLoc, 0);
    glUniform1f(patternScaleLoc, 1.0f);
    glUniform1f(atmosphereStrengthLoc, 0.0f);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(mode, 0, static_cast<GLsizei>(vertices.size() / 3));
}

void DrawGravityDebug(GLuint shaderProgram, GLuint vao, GLuint vbo, GLint modelLoc, GLint objectColorLoc,
                      GLint secondaryColorLoc, GLint accentColorLoc, GLint surfaceTypeLoc, GLint patternScaleLoc,
                      GLint atmosphereStrengthLoc, const std::vector<Object> &objects)
{
    for (const auto &obj : objects)
    {
        if (obj.Initalizing || obj.glow)
        {
            continue;
        }

        std::vector<float> trailVertices;
        trailVertices.reserve(obj.trailPoints.size() * 3);
        for (const auto &point : obj.trailPoints)
        {
            trailVertices.push_back(point.x);
            trailVertices.push_back(point.y);
            trailVertices.push_back(point.z);
        }
        DrawDynamicLines(shaderProgram, vao, vbo, trailVertices, GL_LINE_STRIP, modelLoc, objectColorLoc,
                         secondaryColorLoc, accentColorLoc, surfaceTypeLoc, patternScaleLoc, atmosphereStrengthLoc,
                         glm::vec4(obj.color.r, obj.color.g, obj.color.b, 0.55f));

        std::vector<float> forceLine = {
            obj.position.x, obj.position.y, obj.position.z,
            obj.position.x + obj.gravityVector.x * kGravityVectorScale,
            obj.position.y + obj.gravityVector.y * kGravityVectorScale,
            obj.position.z + obj.gravityVector.z * kGravityVectorScale};
        DrawDynamicLines(shaderProgram, vao, vbo, forceLine, GL_LINES, modelLoc, objectColorLoc, secondaryColorLoc,
                         accentColorLoc, surfaceTypeLoc, patternScaleLoc, atmosphereStrengthLoc,
                         glm::vec4(0.88f, 0.94f, 1.0f, 0.85f));
    }
}

void PrintTelemetry(const std::vector<Object> &objects, float simulationTime, bool paused)
{
    const Object *sun = nullptr;
    for (const auto &obj : objects)
    {
        if (obj.glow)
        {
            sun = &obj;
            break;
        }
    }

    ResetTelemetryCursor();

    std::ostringstream out;
    out << std::fixed << std::setprecision(2);
    out << "Gravity Simulator Telemetry\n";
    out << "Sim Time: " << simulationTime << " s"
        << " | Bodies: " << objects.size()
        << " | State: " << (paused ? "PAUSED" : "RUNNING") << "\n\n";
    out << std::left
        << std::setw(10) << "Body"
        << std::setw(14) << "Mass"
        << std::setw(12) << "Dist->Sun"
        << std::setw(12) << "Speed"
        << std::setw(12) << "|Gravity|"
        << std::setw(14) << "Position"
        << "\n";
    out << std::string(74, '-') << "\n";

    for (const auto &obj : objects)
    {
        float distanceToSun = 0.0f;
        if (sun != nullptr && &obj != sun)
        {
            distanceToSun = glm::distance(obj.position, sun->position);
        }

        std::ostringstream massText;
        massText << std::scientific << std::setprecision(2) << obj.mass;

        std::ostringstream positionText;
        positionText << std::fixed << std::setprecision(0)
                     << "(" << obj.position.x << ", " << obj.position.y << ", " << obj.position.z << ")";

        out << std::left
            << std::setw(10) << obj.name
            << std::setw(14) << massText.str()
            << std::setw(12) << distanceToSun
            << std::setw(12) << glm::length(obj.velocity)
            << std::setw(12) << glm::length(obj.gravityVector)
            << std::setw(14) << positionText.str()
            << "\n";
    }

    std::cout << out.str() << std::flush;
}

void InitializeTelemetryConsole()
{
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    if (console == INVALID_HANDLE_VALUE || console == nullptr)
    {
        return;
    }

    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(console, &info))
    {
        return;
    }

    DWORD cellCount = static_cast<DWORD>(info.dwSize.X) * static_cast<DWORD>(info.dwSize.Y);
    DWORD written = 0;
    COORD home = {0, 0};
    FillConsoleOutputCharacterA(console, ' ', cellCount, home, &written);
    FillConsoleOutputAttribute(console, info.wAttributes, cellCount, home, &written);
    SetConsoleCursorPosition(console, home);

    CONSOLE_CURSOR_INFO cursorInfo;
    if (GetConsoleCursorInfo(console, &cursorInfo))
    {
        cursorInfo.bVisible = FALSE;
        SetConsoleCursorInfo(console, &cursorInfo);
    }
}

void ResetTelemetryCursor()
{
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    if (console == INVALID_HANDLE_VALUE || console == nullptr)
    {
        return;
    }

    COORD home = {0, 0};
    SetConsoleCursorPosition(console, home);
}

std::vector<float> UpdateGridVertices(std::vector<float> vertices, const std::vector<Object> &objs)
{
    for (int i = 0; i < vertices.size(); i += 3)
    {
        glm::vec3 vertexPos(vertices[i], vertices[i + 1], vertices[i + 2]);
        glm::vec3 totalDisplacement(0.0f);

        for (const auto &obj : objs)
        {
            glm::vec3 toObject = obj.GetPos() - vertexPos;
            float distance = glm::length(toObject);
            if (distance <= 0.001f)
            {
                continue;
            }

            // Calculate Schwarzschild warp
            float distance_m = distance * 1000.0f;
            float rs = (2 * G * obj.mass) / (c * c);
            float inside = std::max(rs * (distance_m - rs), 0.0f);
            float warpDepth = 2.0f * sqrt(inside);

            // Set warp radius based on object type
            float falloffRadius = obj.glow ? kSunWarpRadius : kPlanetWarpRadius;
            float normalizedDistance = distance / falloffRadius;
            float falloff = exp(-(normalizedDistance * normalizedDistance));

            // Different weights for sun vs planets
            float bodyWeight = obj.glow ? 1.0f : 0.3f;

            // Direction toward the massive object (normalized)
            glm::vec3 direction = glm::normalize(toObject);

            // Apply displacement toward the object (radial compression) and vertical depression
            float radialDisplacement = warpDepth * bodyWeight * falloff * kGridWarpStrength;
            totalDisplacement += direction * radialDisplacement;

            // Add vertical depression for visual effect
            totalDisplacement.y -= warpDepth * bodyWeight * falloff * kGridWarpStrength * 0.5f;
        }

        // Apply accumulated displacement
        vertices[i] -= totalDisplacement.x;
        vertices[i + 1] -= totalDisplacement.y;
        vertices[i + 2] -= totalDisplacement.z;
    }

    return vertices;
}
