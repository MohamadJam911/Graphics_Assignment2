#pragma once
#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

#include "SceneObjects.h"
#include "Lights.h"

// Everything read from a scene text file
class Scene {
public:
    // Camera ("e", "u", "f")
    glm::vec3 eye = glm::vec3(0.0f);
    float     screenDistance = 1.0f;    // 4th value of "e"
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
    float     screenHeight = 2.0f;      // 4th value of "u"
    glm::vec3 forward = glm::vec3(0.0f, 0.0f, -1.0f);
    float     screenWidth = 2.0f;       // 4th value of "f"

    // Global ambient intensity ("a")
    glm::vec3 ambient = glm::vec3(0.0f);

    // Size of one checkerboard square on planes (0.5 in the assignment; changed only by the FFT bonus)
    float checkerScale = 0.5f;

    std::vector<std::unique_ptr<Object>> objects;
    std::vector<std::unique_ptr<Light>>  lights;

    // Read a scene file; returns false if the file can't be opened
    bool load(const std::string& path);

    // Print a short summary (for debugging)
    void print() const;
};
