#pragma once

#include "gl_utils.h"

#include <cmath>
#include <string>
#include <vector>

inline float ComputeRadius(float mass, float density, float radiusScale)
{
    return std::pow((3.0f * mass / density) / (4.0f * 3.14159265359f), 1.0f / 3.0f) / radiusScale;
}

inline glm::vec3 SphericalToCartesian(float radius, float theta, float phi)
{
    float x = radius * std::sin(theta) * std::cos(phi);
    float y = radius * std::cos(theta);
    float z = radius * std::sin(theta) * std::sin(phi);
    return glm::vec3(x, y, z);
}

class Object
{
public:
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint ringVAO = 0;
    GLuint ringVBO = 0;
    glm::vec3 position = glm::vec3(400.0f, 300.0f, 0.0f);
    glm::vec3 velocity = glm::vec3(0.0f, 0.0f, 0.0f);
    size_t vertexCount = 0;
    size_t ringVertexCount = 0;
    glm::vec4 color = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    glm::vec4 secondaryColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
    glm::vec4 accentColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
    glm::vec4 ringColor = glm::vec4(0.82f, 0.76f, 0.63f, 0.82f);

    bool Initalizing = false;
    bool Launched = false;
    bool target = false;
    bool glow = false;
    bool hasRing = false;
    int surfaceType = 0;
    std::string name = "Body";

    float mass = 0.0f;
    float density = 3344.0f;
    float radius = 0.0f;
    float radiusScale = 100000.0f;
    float ringInnerScale = 1.4f;
    float ringOuterScale = 2.4f;
    float patternScale = 1.0f;
    float atmosphereStrength = 0.0f;

    glm::vec3 LastPos = position;
    glm::vec3 gravityVector = glm::vec3(0.0f);
    std::vector<glm::vec3> trailPoints;

    // Rotational properties
    glm::vec3 angularVelocity = glm::vec3(0.0f, 1.0f, 0.0f); // axis of rotation
    float rotationRate = 0.0f;                               // radians per second
    float rotationAngle = 0.0f;                              // current rotation angle in radians

    Object(glm::vec3 initPosition,
           glm::vec3 initVelocity,
           float initMass,
           float initRadiusScale,
           float initDensity = 3344.0f,
           glm::vec4 initColor = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f),
           bool initGlow = false,
           bool initHasRing = false,
           glm::vec4 initRingColor = glm::vec4(0.82f, 0.76f, 0.63f, 0.82f),
           float initRingInnerScale = 1.4f,
           float initRingOuterScale = 2.4f,
           const std::string &initName = "Body",
           float initRotationRate = 0.0f)
        : position(initPosition),
          velocity(initVelocity),
          color(initColor),
          ringColor(initRingColor),
          glow(initGlow),
          hasRing(initHasRing),
          name(initName),
          mass(initMass),
          density(initDensity),
          radiusScale(initRadiusScale),
          ringInnerScale(initRingInnerScale),
          ringOuterScale(initRingOuterScale),
          rotationRate(initRotationRate)
    {
        UpdateRadius();
        std::vector<float> vertices = Draw();
        vertexCount = vertices.size();
        CreateVBOVAO(VAO, VBO, vertices.data(), vertexCount);

        if (hasRing)
        {
            std::vector<float> ringVertices = DrawRing();
            ringVertexCount = ringVertices.size();
            CreateVBOVAO(ringVAO, ringVBO, ringVertices.data(), ringVertexCount);
        }
    }

    std::vector<float> Draw() const
    {
        std::vector<float> vertices;
        const int stacks = 10;
        const int sectors = 10;

        for (float i = 0.0f; i <= stacks; ++i)
        {
            float theta1 = (i / stacks) * glm::pi<float>();
            float theta2 = ((i + 1.0f) / stacks) * glm::pi<float>();
            for (float j = 0.0f; j < sectors; ++j)
            {
                float phi1 = (j / sectors) * 2.0f * glm::pi<float>();
                float phi2 = ((j + 1.0f) / sectors) * 2.0f * glm::pi<float>();
                glm::vec3 v1 = SphericalToCartesian(radius, theta1, phi1);
                glm::vec3 v2 = SphericalToCartesian(radius, theta1, phi2);
                glm::vec3 v3 = SphericalToCartesian(radius, theta2, phi1);
                glm::vec3 v4 = SphericalToCartesian(radius, theta2, phi2);

                vertices.insert(vertices.end(), {v1.x, v1.y, v1.z});
                vertices.insert(vertices.end(), {v2.x, v2.y, v2.z});
                vertices.insert(vertices.end(), {v3.x, v3.y, v3.z});

                vertices.insert(vertices.end(), {v2.x, v2.y, v2.z});
                vertices.insert(vertices.end(), {v4.x, v4.y, v4.z});
                vertices.insert(vertices.end(), {v3.x, v3.y, v3.z});
            }
        }

        return vertices;
    }

    std::vector<float> DrawRing() const
    {
        std::vector<float> vertices;
        const int segments = 64;
        const float innerRadius = radius * ringInnerScale;
        const float outerRadius = radius * ringOuterScale;
        const float tilt = glm::radians(18.0f);
        const float cosTilt = std::cos(tilt);
        const float sinTilt = std::sin(tilt);

        for (int i = 0; i < segments; ++i)
        {
            float angle1 = (static_cast<float>(i) / segments) * 2.0f * glm::pi<float>();
            float angle2 = (static_cast<float>(i + 1) / segments) * 2.0f * glm::pi<float>();

            glm::vec3 inner1(innerRadius * std::cos(angle1), 0.0f, innerRadius * std::sin(angle1));
            glm::vec3 outer1(outerRadius * std::cos(angle1), 0.0f, outerRadius * std::sin(angle1));
            glm::vec3 inner2(innerRadius * std::cos(angle2), 0.0f, innerRadius * std::sin(angle2));
            glm::vec3 outer2(outerRadius * std::cos(angle2), 0.0f, outerRadius * std::sin(angle2));

            auto tiltVertex = [cosTilt, sinTilt](glm::vec3 point)
            {
                return glm::vec3(
                    point.x,
                    point.y * cosTilt - point.z * sinTilt,
                    point.y * sinTilt + point.z * cosTilt);
            };

            inner1 = tiltVertex(inner1);
            outer1 = tiltVertex(outer1);
            inner2 = tiltVertex(inner2);
            outer2 = tiltVertex(outer2);

            vertices.insert(vertices.end(), {inner1.x, inner1.y, inner1.z});
            vertices.insert(vertices.end(), {outer1.x, outer1.y, outer1.z});
            vertices.insert(vertices.end(), {inner2.x, inner2.y, inner2.z});

            vertices.insert(vertices.end(), {outer1.x, outer1.y, outer1.z});
            vertices.insert(vertices.end(), {outer2.x, outer2.y, outer2.z});
            vertices.insert(vertices.end(), {inner2.x, inner2.y, inner2.z});
        }

        return vertices;
    }

    void UpdateRadius()
    {
        radius = ComputeRadius(mass, density, radiusScale);
    }

    void UpdatePos(float timeScale = 94.0f)
    {
        position[0] += velocity[0] / timeScale;
        position[1] += velocity[1] / timeScale;
        position[2] += velocity[2] / timeScale;
        UpdateRadius();
    }

    void UpdateVertices()
    {
        std::vector<float> vertices = Draw();
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

        if (hasRing)
        {
            std::vector<float> ringVertices = DrawRing();
            glBindBuffer(GL_ARRAY_BUFFER, ringVBO);
            glBufferData(GL_ARRAY_BUFFER, ringVertices.size() * sizeof(float), ringVertices.data(), GL_STATIC_DRAW);
        }
    }

    glm::vec3 GetPos() const
    {
        return position;
    }

    void Accelerate(float x, float y, float z, float timeScale = 96.0f)
    {
        velocity[0] += x / timeScale;
        velocity[1] += y / timeScale;
        velocity[2] += z / timeScale;
    }

    void ApplyAcceleration(const glm::vec3 &acceleration, float deltaSeconds)
    {
        velocity += acceleration * deltaSeconds;
    }

    void UpdateRotation(float deltaSeconds)
    {
        rotationAngle += rotationRate * deltaSeconds;
        if (rotationAngle >= 2.0f * glm::pi<float>())
        {
            rotationAngle -= 2.0f * glm::pi<float>();
        }
    }

    glm::mat4 GetRotationMatrix() const
    {
        return glm::rotate(glm::mat4(1.0f), rotationAngle, angularVelocity);
    }

    void IntegratePosition(float deltaSeconds)
    {
        position += velocity * deltaSeconds;
        UpdateRadius();
    }
};
