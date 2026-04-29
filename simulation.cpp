#include "simulation.h"
#include "grid_utils.h"
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>

// Constants used in calculations
constexpr double G = 6.67430e-11;
constexpr double c = 3e8;

// Forward declarations
void ApplyPlanetMaterial(Object& obj, int surfaceType, glm::vec4 secondaryColor, glm::vec4 accentColor, float patternScale, float atmosphereStrength);
glm::vec3 ComputeOrbitVelocity(const glm::vec3& position, const glm::vec3& center, float centralMass, float orbitDirection = 1.0f);
glm::vec3 ComputeAccelerationFrom(const Object& object, const Object& attractor);

// Grid utility functions
inline std::vector<float> CreateGridVertices(float size, int divisions, const glm::vec3& center) {
    return CreateBaseGridVertices(size, divisions, center.x, center.z);
}

std::vector<float> UpdateGridVertices(std::vector<float> vertices, const std::vector<Object>& objs);


Simulation::Simulation() {}

Simulation::~Simulation() {
    Cleanup();
}

void Simulation::Initialize(GLFWwindow* window, const char* vertexShaderSource, const char* fragmentShaderSource) {
    shaderProgram = CreateShaderProgram(vertexShaderSource, fragmentShaderSource);
    glUseProgram(shaderProgram);

    // Cache shader uniform locations
    shaderLocs.model = glGetUniformLocation(shaderProgram, "model");
    shaderLocs.view = glGetUniformLocation(shaderProgram, "view");
    shaderLocs.projection = glGetUniformLocation(shaderProgram, "projection");
    shaderLocs.objectColor = glGetUniformLocation(shaderProgram, "objectColor");
    shaderLocs.secondaryColor = glGetUniformLocation(shaderProgram, "secondaryColor");
    shaderLocs.accentColor = glGetUniformLocation(shaderProgram, "accentColor");
    shaderLocs.time = glGetUniformLocation(shaderProgram, "uTime");
    shaderLocs.surfaceType = glGetUniformLocation(shaderProgram, "surfaceType");
    shaderLocs.patternScale = glGetUniformLocation(shaderProgram, "patternScale");
    shaderLocs.atmosphereStrength = glGetUniformLocation(shaderProgram, "atmosphereStrength");
    shaderLocs.isGrid = glGetUniformLocation(shaderProgram, "isGrid");
    shaderLocs.glow = glGetUniformLocation(shaderProgram, "GLOW");
    shaderLocs.haloPass = glGetUniformLocation(shaderProgram, "haloPass");

    // Initialize debug VAO
    float debugVertex[3] = {0.0f, 0.0f, 0.0f};
    CreateVBOVAO(debugVAO, debugVBO, debugVertex, 3);

    // Set up projection matrix
    glm::mat4 projection = glm::perspective(glm::radians(70.0f), windowState.aspectRatio, 0.1f, 750000.0f);
    glUniformMatrix4fv(shaderLocs.projection, 1, GL_FALSE, glm::value_ptr(projection));

    InitializeSolarSystem();
    InitializeGrid();

    simParams.lastFrame = glfwGetTime();
}

void Simulation::InitializeSolarSystem() {
    objects = {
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

    // Apply materials
    ApplyPlanetMaterial(objects[0], 1, glm::vec4(0.46f, 0.41f, 0.37f, 1.0f), glm::vec4(0.82f, 0.78f, 0.72f, 1.0f), 1.15f, 0.03f);
    ApplyPlanetMaterial(objects[1], 2, glm::vec4(0.74f, 0.55f, 0.30f, 1.0f), glm::vec4(0.96f, 0.84f, 0.58f, 1.0f), 0.9f, 0.1f);
    ApplyPlanetMaterial(objects[2], 3, glm::vec4(0.19f, 0.52f, 0.23f, 1.0f), glm::vec4(0.96f, 0.98f, 1.0f, 1.0f), 1.0f, 0.22f);
    ApplyPlanetMaterial(objects[3], 4, glm::vec4(0.60f, 0.26f, 0.13f, 1.0f), glm::vec4(0.95f, 0.70f, 0.44f, 1.0f), 1.05f, 0.06f);
    ApplyPlanetMaterial(objects[4], 5, glm::vec4(0.69f, 0.54f, 0.37f, 1.0f), glm::vec4(0.88f, 0.74f, 0.62f, 1.0f), 0.85f, 0.08f);
    ApplyPlanetMaterial(objects[5], 6, glm::vec4(0.74f, 0.67f, 0.49f, 1.0f), glm::vec4(0.95f, 0.87f, 0.72f, 1.0f), 0.72f, 0.08f);
    ApplyPlanetMaterial(objects[6], 7, glm::vec4(0.70f, 0.91f, 0.95f, 1.0f), glm::vec4(0.87f, 0.98f, 1.0f, 1.0f), 0.68f, 0.1f);
    ApplyPlanetMaterial(objects[7], 8, glm::vec4(0.14f, 0.30f, 0.74f, 1.0f), glm::vec4(0.74f, 0.89f, 1.0f, 1.0f), 0.9f, 0.14f);

    // Compute initial orbital velocities
    const glm::vec3 sunPosition = objects.back().position;
    const float sunMass = objects.back().mass;
    for (size_t i = 0; i + 1 < objects.size(); ++i) {
        objects[i].velocity = ComputeOrbitVelocity(objects[i].position, sunPosition, sunMass, 1.0f);
    }
}

void Simulation::InitializeGrid() {
    std::vector<float> gridVertices = CreateGridVertices(20000.0f, 25, cameraState.position);
    CreateVBOVAO(gridVAO, gridVBO, gridVertices.data(), gridVertices.size());
}

void Simulation::SetWindowSize(int width, int height) {
    windowState.width = width;
    windowState.height = height;
    windowState.aspectRatio = width / static_cast<float>(height);
    glViewport(0, 0, width, height);

    // Update projection matrix
    glm::mat4 projection = glm::perspective(glm::radians(70.0f), windowState.aspectRatio, 0.1f, 750000.0f);
    glUseProgram(shaderProgram);
    glUniformMatrix4fv(shaderLocs.projection, 1, GL_FALSE, glm::value_ptr(projection));
}

void Simulation::Update(float currentTime) {
    simParams.deltaTime = std::min(currentTime - simParams.lastFrame, 0.05f);
    simParams.lastFrame = currentTime;
    float simulationDelta = simParams.deltaTime * kSimulationSpeed;
    simParams.telemetryTimer += simParams.deltaTime;

    if (!simParams.paused) {
        simParams.simulationTime += simulationDelta;
        ComputeGravity();
        ResolveCollisions();
    }

    UpdateRotations(simulationDelta);
    UpdateTrails();
}

void Simulation::ComputeGravity() {
    std::vector<glm::vec3> accelerations(objects.size(), glm::vec3(0.0f));

    for (size_t i = 0; i < objects.size(); ++i) {
        if (objects[i].Initalizing || objects[i].glow) continue;

        for (size_t j = 0; j < objects.size(); ++j) {
            if (i == j || objects[j].Initalizing) continue;
            accelerations[i] += ComputeAccelerationFrom(objects[i], objects[j]);
        }
    }

    for (size_t i = 0; i < objects.size(); ++i) {
        if (objects[i].Initalizing || objects[i].glow) continue;
        float simDelta = simParams.deltaTime * kSimulationSpeed;
        objects[i].ApplyAcceleration(accelerations[i], simDelta);
        objects[i].gravityVector = accelerations[i];
        objects[i].IntegratePosition(simDelta);
    }
}

void Simulation::ResolveCollisions() {
    for (size_t i = 0; i < objects.size(); ++i) {
        size_t j = i + 1;
        while (j < objects.size()) {
            Object& a = objects[i];
            Object& b = objects[j];

            if (a.Initalizing || b.Initalizing) {
                ++j;
                continue;
            }

            glm::vec3 delta = b.position - a.position;
            float distance = glm::length(delta);
            float minDistance = a.radius + b.radius;

            if (distance >= minDistance) {
                ++j;
                continue;
            }

            if (b.mass > a.mass) {
                std::swap(objects[i], objects[j]);
            }

            Object& survivor = objects[i];
            Object& absorbed = objects[j];
            float totalMass = survivor.mass + absorbed.mass;

            if (totalMass <= 0.0f) {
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

            if (survivor.trailPoints.size() > kMaxTrailPoints) {
                survivor.trailPoints.erase(survivor.trailPoints.begin(),
                    survivor.trailPoints.begin() + (survivor.trailPoints.size() - kMaxTrailPoints));
            }

            if (!survivor.hasRing && absorbed.hasRing && !survivor.glow) {
                survivor.hasRing = true;
                survivor.ringColor = absorbed.ringColor;
                survivor.ringInnerScale = absorbed.ringInnerScale;
                survivor.ringOuterScale = absorbed.ringOuterScale;
                std::vector<float> ringVertices = survivor.DrawRing();
                survivor.ringVertexCount = ringVertices.size();
                CreateVBOVAO(survivor.ringVAO, survivor.ringVBO, ringVertices.data(), survivor.ringVertexCount);
            }

            if (absorbed.hasRing) {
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

void Simulation::UpdateTrails() {
    for (auto& obj : objects) {
        if (obj.Initalizing || obj.glow) continue;

        float sampleDistance = std::max(obj.radius * 0.35f, 80.0f);
        if (obj.trailPoints.empty() || glm::distance(obj.trailPoints.back(), obj.position) >= sampleDistance) {
            obj.trailPoints.push_back(obj.position);
            if (obj.trailPoints.size() > kMaxTrailPoints) {
                obj.trailPoints.erase(obj.trailPoints.begin());
            }
        }
    }
}

void Simulation::UpdateRotations(float deltaTime) {
    for (auto& obj : objects) {
        obj.UpdateRotation(deltaTime);
    }
}

void Simulation::UpdateGrid(const glm::vec3& gridCenter) {
    std::vector<float> baseGridVertices = CreateGridVertices(20000.0f, 25, gridCenter);
    std::vector<float> gridVertices = UpdateGridVertices(baseGridVertices, objects);
    glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
    glBufferData(GL_ARRAY_BUFFER, gridVertices.size() * sizeof(float), gridVertices.data(), GL_DYNAMIC_DRAW);
}

void Simulation::PrepareRender(float currentTime) {
    glUseProgram(shaderProgram);
    glUniform1f(shaderLocs.time, currentTime);

    // Update view matrix
    glm::mat4 view = glm::lookAt(cameraState.position, cameraState.position + cameraState.front, cameraState.up);
    glUniformMatrix4fv(shaderLocs.view, 1, GL_FALSE, glm::value_ptr(view));
}

void Simulation::DrawGrid() {
    glUseProgram(shaderProgram);
    glUniform4f(shaderLocs.objectColor, 1.0f, 1.0f, 1.0f, 0.25f);
    glUniform4f(shaderLocs.secondaryColor, 1.0f, 1.0f, 1.0f, 1.0f);
    glUniform4f(shaderLocs.accentColor, 1.0f, 1.0f, 1.0f, 1.0f);
    glUniform1i(shaderLocs.isGrid, 1);
    glUniform1i(shaderLocs.glow, 0);
    glUniform1i(shaderLocs.haloPass, 0);
    glUniform1i(shaderLocs.surfaceType, 0);
    glUniform1f(shaderLocs.patternScale, 1.0f);
    glUniform1f(shaderLocs.atmosphereStrength, 0.0f);

    glm::mat4 model = glm::mat4(1.0f);
    glUniformMatrix4fv(shaderLocs.model, 1, GL_FALSE, glm::value_ptr(model));

    glBindVertexArray(gridVAO);
    glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(20000.0f * 25 * 2 / 3));
}

void Simulation::DrawObjects() {
    for (auto& obj : objects) {
        glUniform4f(shaderLocs.objectColor, obj.color.r, obj.color.g, obj.color.b, obj.color.a);
        glUniform4f(shaderLocs.secondaryColor, obj.secondaryColor.r, obj.secondaryColor.g, obj.secondaryColor.b, obj.secondaryColor.a);
        glUniform4f(shaderLocs.accentColor, obj.accentColor.r, obj.accentColor.g, obj.accentColor.b, obj.accentColor.a);
        glUniform1i(shaderLocs.surfaceType, obj.surfaceType);
        glUniform1f(shaderLocs.patternScale, obj.patternScale);
        glUniform1f(shaderLocs.atmosphereStrength, obj.atmosphereStrength);

        glm::mat4 model = glm::mat4(1.0f);
        glUniform1i(glGetUniformLocation(shaderProgram, "isGrid"), 0);

        if (obj.glow) {
            glm::mat4 haloModel = glm::translate(model, obj.position);
            haloModel = glm::scale(haloModel, glm::vec3(1.55f));
            glUniformMatrix4fv(shaderLocs.model, 1, GL_FALSE, glm::value_ptr(haloModel));
            glUniform1i(shaderLocs.glow, 1);
            glUniform1i(shaderLocs.haloPass, 1);
            glDepthMask(GL_FALSE);
            glBindVertexArray(obj.VAO);
            glDrawArrays(GL_TRIANGLES, 0, obj.vertexCount / 3);
            glDepthMask(GL_TRUE);
        }

        model = glm::translate(model, obj.position);
        model = model * obj.GetRotationMatrix();
        glUniformMatrix4fv(shaderLocs.model, 1, GL_FALSE, glm::value_ptr(model));

        if (obj.glow) {
            glUniform1i(shaderLocs.haloPass, 0);
        }

        if (obj.hasRing) {
            glUniform4f(shaderLocs.objectColor, obj.ringColor.r, obj.ringColor.g, obj.ringColor.b, obj.ringColor.a);
            glUniform4f(shaderLocs.secondaryColor, obj.ringColor.r * 0.92f, obj.ringColor.g * 0.92f, obj.ringColor.b * 0.92f, obj.ringColor.a);
            glUniform4f(shaderLocs.accentColor, 0.98f, 0.94f, 0.84f, 1.0f);
            glUniform1i(glGetUniformLocation(shaderProgram, "isGrid"), 1);
            glUniform1i(shaderLocs.glow, 0);
            glUniform1i(shaderLocs.haloPass, 0);
            glUniform1i(shaderLocs.surfaceType, 0);
            glUniform1f(shaderLocs.patternScale, 1.0f);
            glUniform1f(shaderLocs.atmosphereStrength, 0.0f);
            glBindVertexArray(obj.ringVAO);
            glDrawArrays(GL_TRIANGLES, 0, obj.ringVertexCount / 3);
            glUniform4f(shaderLocs.objectColor, obj.color.r, obj.color.g, obj.color.b, obj.color.a);
            glUniform4f(shaderLocs.secondaryColor, obj.secondaryColor.r, obj.secondaryColor.g, obj.secondaryColor.b, obj.secondaryColor.a);
            glUniform4f(shaderLocs.accentColor, obj.accentColor.r, obj.accentColor.g, obj.accentColor.b, obj.accentColor.a);
            glUniform1i(glGetUniformLocation(shaderProgram, "isGrid"), 0);
            glUniform1i(shaderLocs.surfaceType, obj.surfaceType);
            glUniform1f(shaderLocs.patternScale, obj.patternScale);
            glUniform1f(shaderLocs.atmosphereStrength, obj.atmosphereStrength);
        }

        glBindVertexArray(obj.VAO);
        glDrawArrays(GL_TRIANGLES, 0, obj.vertexCount / 3);
    }
}

void Simulation::Cleanup() {
    for (auto& obj : objects) {
        glDeleteVertexArrays(1, &obj.VAO);
        glDeleteBuffers(1, &obj.VBO);
        if (obj.hasRing) {
            glDeleteVertexArrays(1, &obj.ringVAO);
            glDeleteBuffers(1, &obj.ringVBO);
        }
    }

    glDeleteVertexArrays(1, &gridVAO);
    glDeleteBuffers(1, &gridVBO);
    glDeleteVertexArrays(1, &debugVAO);
    glDeleteBuffers(1, &debugVBO);
    glDeleteProgram(shaderProgram);
}

void ApplyPlanetMaterial(Object& obj, int surfaceType, glm::vec4 secondaryColor, glm::vec4 accentColor, float patternScale, float atmosphereStrength) {
    obj.surfaceType = surfaceType;
    obj.secondaryColor = secondaryColor;
    obj.accentColor = accentColor;
    obj.patternScale = patternScale;
    obj.atmosphereStrength = atmosphereStrength;
}

glm::vec3 ComputeOrbitVelocity(const glm::vec3& position, const glm::vec3& center, float centralMass, float orbitDirection) {
    glm::vec3 radial = position - center;
    glm::vec3 planarRadial = glm::vec3(radial.x, 0.0f, radial.z);
    float planarDistance = glm::length(planarRadial);
    if (planarDistance <= 0.0f) {
        return glm::vec3(0.0f);
    }

    float orbitalSpeedMetersPerSecond = std::sqrt(static_cast<float>(G) * centralMass / (planarDistance * 1000.0f));
    glm::vec3 tangent = glm::normalize(glm::cross(glm::vec3(0.0f, orbitDirection, 0.0f), planarRadial));
    return tangent * (orbitalSpeedMetersPerSecond / 1000.0f);
}

glm::vec3 ComputeAccelerationFrom(const Object& object, const Object& attractor) {
    glm::vec3 offset = attractor.GetPos() - object.GetPos();
    float distanceUnits = glm::length(offset);
    if (distanceUnits <= 0.0001f) {
        return glm::vec3(0.0f);
    }

    float distanceMeters = distanceUnits * 1000.0f;
    float accelerationMetersPerSecondSq = static_cast<float>(G * attractor.mass / (distanceMeters * distanceMeters));
    glm::vec3 direction = offset / distanceUnits;
    return direction * (accelerationMetersPerSecondSq / 1000.0f);
}

std::vector<float> UpdateGridVertices(std::vector<float> vertices, const std::vector<Object>& objs) {
    constexpr float kGridWarpStrength = 0.12f;
    constexpr float kSunWarpRadius = 8000.0f;
    constexpr float kPlanetWarpRadius = 3500.0f;

    for (size_t i = 0; i < vertices.size(); i += 3) {
        glm::vec3 vertexPos(vertices[i], vertices[i + 1], vertices[i + 2]);
        glm::vec3 totalDisplacement(0.0f);

        for (const auto& obj : objs) {
            glm::vec3 toObject = obj.GetPos() - vertexPos;
            float distance = glm::length(toObject);
            if (distance <= 0.001f) continue;

            float distance_m = distance * 1000.0f;
            float rs = (2 * G * obj.mass) / (c * c);
            float inside = std::max(rs * (distance_m - rs), 0.0f);
            float warpDepth = 2.0f * sqrt(inside);

            float falloffRadius = obj.glow ? kSunWarpRadius : kPlanetWarpRadius;
            float normalizedDistance = distance / falloffRadius;
            float falloff = exp(-(normalizedDistance * normalizedDistance));
            float bodyWeight = obj.glow ? 1.0f : 0.3f;
            glm::vec3 direction = glm::normalize(toObject);

            float radialDisplacement = warpDepth * bodyWeight * falloff * kGridWarpStrength;
            totalDisplacement += direction * radialDisplacement;
            totalDisplacement.y -= warpDepth * bodyWeight * falloff * kGridWarpStrength * 0.5f;
        }

        vertices[i] -= totalDisplacement.x;
        vertices[i + 1] -= totalDisplacement.y;
        vertices[i + 2] -= totalDisplacement.z;
    }

    return vertices;
}
