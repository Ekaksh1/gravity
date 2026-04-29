#include "simulation.h"
#include "gl_utils.h"
#include <GLFW/glfw3.h>
#include <iostream>

// Global simulation instance (necessary for callbacks)
Simulation* g_simulation = nullptr;
GLFWwindow* g_window = nullptr;

// Shader sources (same as before)
const char* vertexShaderSource = R"glsl(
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

const char* fragmentShaderSource = R"glsl(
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
            albedo = mix(albedo, accentColor.rgb, storm);
        } else if (surfaceType == 6) {
            float rings = 0.5 + 0.5 * sin(n.z * 35.0 * s);
            albedo = mix(objectColor.rgb * 0.9, secondaryColor.rgb, rings);
            albedo = mix(albedo, accentColor.rgb, smoothstep(0.7, 0.95, noise1));
        } else if (surfaceType == 7) {
            float iceCaps = smoothstep(0.75, 0.95, abs(n.y));
            float methaneSwirls = 0.5 + 0.5 * sin((n.x * 12.0 - n.z * 8.0) * s + uTime * 0.04);
            albedo = mix(objectColor.rgb, secondaryColor.rgb, methaneSwirls);
            albedo = mix(albedo, accentColor.rgb, iceCaps);
        } else if (surfaceType == 8) {
            float methaneStorms = 0.5 + 0.5 * sin((n.x * 14.0 - n.y * 4.0) * s - uTime * 0.06);
            float poleBands = smoothstep(0.8, 1.0, abs(n.y));
            albedo = mix(objectColor.rgb, secondaryColor.rgb, methaneStorms);
            albedo = mix(albedo, accentColor.rgb, poleBands);
        }

        vec3 finalColor = albedo * lightIntensity;
        FragColor = vec4(finalColor, objectColor.a);
    }
})glsl";

// GLFW callbacks
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (!g_simulation) return;

    auto& camera = g_simulation->GetCameraState();
    auto& simParams = g_simulation->GetSimParams();
    auto& objects = g_simulation->GetObjects();
    
    float cameraSpeed = 10000.0f * simParams.deltaTime;
    bool shiftPressed = (mods & GLFW_MOD_SHIFT) != 0;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        camera.position += cameraSpeed * camera.front;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        camera.position -= cameraSpeed * camera.front;
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        camera.position -= cameraSpeed * glm::normalize(glm::cross(camera.front, camera.up));
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        camera.position += cameraSpeed * glm::normalize(glm::cross(camera.front, camera.up));
    }
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        camera.position += cameraSpeed * camera.up;
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
        camera.position -= cameraSpeed * camera.up;
    }

    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS) {
        simParams.paused = true;
    }
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_RELEASE) {
        simParams.paused = false;
    }

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        simParams.running = false;
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (!g_simulation) return;

    auto& camera = g_simulation->GetCameraState();

    float xoffset = xpos - camera.lastX;
    float yoffset = camera.lastY - ypos;
    camera.lastX = xpos;
    camera.lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    camera.yaw += xoffset;
    camera.pitch += yoffset;

    if (camera.pitch > 89.0f) camera.pitch = 89.0f;
    if (camera.pitch < -89.0f) camera.pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(camera.yaw)) * cos(glm::radians(camera.pitch));
    front.y = sin(glm::radians(camera.pitch));
    front.z = sin(glm::radians(camera.yaw)) * cos(glm::radians(camera.pitch));
    camera.front = glm::normalize(front);
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    if (g_simulation) {
        g_simulation->SetWindowSize(width, height);
    }
}

void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    if (!g_simulation) return;

    auto& camera = g_simulation->GetCameraState();
    auto& simParams = g_simulation->GetSimParams();
    
    float cameraSpeed = 250000.0f * simParams.deltaTime;
    if (yoffset > 0) {
        camera.position += cameraSpeed * camera.front;
    } else if (yoffset < 0) {
        camera.position -= cameraSpeed * camera.front;
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    // Placeholder for future object placement functionality
}

int main() {
    GLFWwindow* window = StartGLU("Gravity Simulator", 800, 600, true);
    if (!window) {
        std::cerr << "Failed to initialize GLFW window" << std::endl;
        return -1;
    }

    g_window = window;

    // Create and initialize simulation
    g_simulation = new Simulation();
    g_simulation->Initialize(window, vertexShaderSource, fragmentShaderSource);

    // Set up callbacks
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Main loop
    while (!glfwWindowShouldClose(window) && g_simulation->GetSimParams().running) {
        float currentFrame = glfwGetTime();
        g_simulation->Update(currentFrame);

        // Render
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        g_simulation->PrepareRender(currentFrame);
        
        g_simulation->UpdateGrid(g_simulation->GetCameraState().position);
        g_simulation->DrawGrid();
        g_simulation->DrawObjects();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    g_simulation->Cleanup();
    delete g_simulation;
    glfwTerminate();

    return 0;
}
