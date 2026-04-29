#pragma once

#include "gl_utils.h"
#include "gravity_object.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>

class Simulation {
public:
    // Window and rendering state
    struct WindowState {
        int width = 800;
        int height = 600;
        float aspectRatio = width / static_cast<float>(height);
    };

    // Camera state
    struct CameraState {
        glm::vec3 position = glm::vec3(0.0f, 3000.0f, 24000.0f);
        glm::vec3 front = glm::vec3(0.0f, 0.0f, -1.0f);
        glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
        float yaw = -90.0f;
        float pitch = -15.0f;
        float lastX = 400.0f;
        float lastY = 300.0f;
    };

    // Simulation parameters
    struct SimulationParams {
        float deltaTime = 0.0f;
        float lastFrame = 0.0f;
        float simulationTime = 0.0f;
        float telemetryTimer = 0.0f;
        bool paused = false;
        bool running = true;
    };

    // Shader uniform locations
    struct ShaderLocations {
        GLint model = -1;
        GLint view = -1;
        GLint projection = -1;
        GLint objectColor = -1;
        GLint secondaryColor = -1;
        GLint accentColor = -1;
        GLint time = -1;
        GLint surfaceType = -1;
        GLint patternScale = -1;
        GLint atmosphereStrength = -1;
        GLint isGrid = -1;
        GLint glow = -1;
        GLint haloPass = -1;
    };

private:
    // State members
    WindowState windowState;
    CameraState cameraState;
    SimulationParams simParams;
    ShaderLocations shaderLocs;
    
    std::vector<Object> objects;
    GLuint shaderProgram = 0;
    GLuint gridVAO = 0;
    GLuint gridVBO = 0;
    GLuint debugVAO = 0;
    GLuint debugVBO = 0;

    // Constants
    static constexpr float kRadiusScale = 100000.0f;
    static constexpr float kMercuryRadiusScale = 18000.0f;
    static constexpr float kVenusRadiusScale = 22000.0f;
    static constexpr float kPlanetRadiusScale = 25000.0f;
    static constexpr float kJupiterRadiusScale = 150000.0f;
    static constexpr float kSaturnRadiusScale = 21000.0f;
    static constexpr float kIceGiantRadiusScale = 18000.0f;
    static constexpr float kOrbitPlaneY = 0.0f;
    static constexpr float kGridWarpStrength = 0.12f;
    static constexpr float kSunWarpRadius = 8000.0f;
    static constexpr float kPlanetWarpRadius = 3500.0f;
    static constexpr float kMetersPerWorldUnit = 1000.0f;
    static constexpr float kSimulationSpeed = 18.0f;
    static constexpr float kGravityVectorScale = 4200.0f;
    static constexpr size_t kMaxTrailPoints = 140;
    static constexpr float kPreviewRadiusScale = 2.0f;

public:
    Simulation();
    ~Simulation();

    // Initialization
    void Initialize(GLFWwindow* window, const char* vertexShaderSource, const char* fragmentShaderSource);
    void InitializeSolarSystem();
    void InitializeGrid();

    // Accessors
    WindowState& GetWindowState() { return windowState; }
    CameraState& GetCameraState() { return cameraState; }
    SimulationParams& GetSimParams() { return simParams; }
    const WindowState& GetWindowState() const { return windowState; }
    const CameraState& GetCameraState() const { return cameraState; }
    const SimulationParams& GetSimParams() const { return simParams; }
    
    std::vector<Object>& GetObjects() { return objects; }
    const std::vector<Object>& GetObjects() const { return objects; }
    GLuint GetShaderProgram() const { return shaderProgram; }
    const ShaderLocations& GetShaderLocations() const { return shaderLocs; }
    GLuint GetGridVAO() const { return gridVAO; }
    GLuint GetGridVBO() const { return gridVBO; }
    GLuint GetDebugVAO() const { return debugVAO; }
    GLuint GetDebugVBO() const { return debugVBO; }

    // Update functions
    void Update(float deltaTime);
    void UpdateCamera(GLFWwindow* window);
    void UpdateGrid(const glm::vec3& gridCenter);
    void SetWindowSize(int width, int height);

    // Physics functions
    void ComputeGravity();
    void ResolveCollisions();
    void UpdateTrails();
    void UpdateRotations(float deltaTime);

    // Rendering
    void PrepareRender(float currentTime);
    void DrawGrid();
    void DrawObjects();

    // Cleanup
    void Cleanup();
};
