#include "Lights.h"
#include <limits>

// ---------- DirectionalLight ----------

DirectionalLight::DirectionalLight(const glm::vec3& direction)
    : direction(glm::normalize(direction)) {}

// Same direction everywhere: opposite of where the light points
glm::vec3 DirectionalLight::directionFrom(const glm::vec3& /*point*/) const {
    return -direction;
}

float DirectionalLight::distanceFrom(const glm::vec3& /*point*/) const {
    return std::numeric_limits<float>::infinity();
}

bool DirectionalLight::reaches(const glm::vec3& /*point*/) const {
    return true;
}

// ---------- SpotLight ----------

SpotLight::SpotLight(const glm::vec3& direction)
    : direction(glm::normalize(direction)) {}

glm::vec3 SpotLight::directionFrom(const glm::vec3& point) const {
    return glm::normalize(position - point);
}

float SpotLight::distanceFrom(const glm::vec3& point) const {
    return glm::length(position - point);
}

// Inside the cone if the angle between the axis and the light->point vector
// is smaller than the cutoff, i.e. its cosine is larger than cosCutoff
bool SpotLight::reaches(const glm::vec3& point) const {
    glm::vec3 toPoint = glm::normalize(point - position);
    return glm::dot(toPoint, direction) >= cosCutoff;
}
