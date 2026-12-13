#pragma once
#include <glm/glm.hpp>

class Object;   // forward declaration (defined in SceneObjects.h)

// A ray: origin + t * direction
struct Ray {
    glm::vec3 origin;
    glm::vec3 direction;   // normalized

    // Point on the ray at distance t
    glm::vec3 at(float t) const { return origin + t * direction; }
};

// Result of intersecting a ray with the scene
struct HitInfo {
    bool      hit = false;
    float     t = 0.0f;              // distance along the ray
    glm::vec3 point = glm::vec3(0.0f);
    glm::vec3 normal = glm::vec3(0.0f);
    Object*   object = nullptr;      // the object that was hit
};
