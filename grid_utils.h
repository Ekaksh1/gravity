#pragma once

#include <cmath>
#include <vector>

inline float SnapGridOrigin(float value, float step) {
    return std::floor(value / step) * step;
}

inline std::vector<float> CreateBaseGridVertices(float size, int divisions, float centerX = 0.0f, float centerZ = 0.0f) {
    std::vector<float> vertices;
    float step = size / divisions;
    float halfSize = size / 2.0f;
    float originX = SnapGridOrigin(centerX, step);
    float originZ = SnapGridOrigin(centerZ, step);
    constexpr float kGridPlaneY = 0.0f;

    for (int yStep = 3; yStep <= 3; ++yStep) {
        float y = kGridPlaneY;
        for (int zStep = 0; zStep <= divisions; ++zStep) {
            float z = originZ - halfSize + zStep * step;
            for (int xStep = 0; xStep < divisions; ++xStep) {
                float xStart = originX - halfSize + xStep * step;
                float xEnd = xStart + step;
                vertices.push_back(xStart);
                vertices.push_back(y);
                vertices.push_back(z);
                vertices.push_back(xEnd);
                vertices.push_back(y);
                vertices.push_back(z);
            }
        }
    }

    for (int xStep = 0; xStep <= divisions; ++xStep) {
        float x = originX - halfSize + xStep * step;
        for (int yStep = 3; yStep <= 3; ++yStep) {
            float y = kGridPlaneY;
            for (int zStep = 0; zStep < divisions; ++zStep) {
                float zStart = originZ - halfSize + zStep * step;
                float zEnd = zStart + step;
                vertices.push_back(x);
                vertices.push_back(y);
                vertices.push_back(zStart);
                vertices.push_back(x);
                vertices.push_back(y);
                vertices.push_back(zEnd);
            }
        }
    }

    return vertices;
}
