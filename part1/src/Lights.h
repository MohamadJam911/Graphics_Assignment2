#pragma once
#include <glm/glm.hpp>

// Base class for light sources
class Light {
public:
    glm::vec3 intensity = glm::vec3(0.0f);   // "i" line

    virtual ~Light() = default;

    // Unit vector from a point toward the light (L in the Phong formula)
    virtual glm::vec3 directionFrom(const glm::vec3& point) const = 0;

    // Distance from a point to the light (infinite for directional lights)
    virtual float distanceFrom(const glm::vec3& point) const = 0;

    // Does the light reach this point at all? (spotlight cone test)
    virtual bool reaches(const glm::vec3& point) const = 0;
};

// Light at infinity with a direction only (like the sun)
class DirectionalLight : public Light {
public:
    glm::vec3 direction;   // normalized, points from the light into the scene

    explicit DirectionalLight(const glm::vec3& direction);

    glm::vec3 directionFrom(const glm::vec3& point) const override;
    float     distanceFrom(const glm::vec3& point) const override;
    bool      reaches(const glm::vec3& point) const override;
};

// Point light that shines inside a cone
class SpotLight : public Light {
public:
    glm::vec3 direction;                   // normalized cone axis
    glm::vec3 position = glm::vec3(0.0f);  // "p" line
    float     cosCutoff = 0.0f;            // cosine of the cone half-angle

    explicit SpotLight(const glm::vec3& direction);

    glm::vec3 directionFrom(const glm::vec3& point) const override;
    float     distanceFrom(const glm::vec3& point) const override;
    bool      reaches(const glm::vec3& point) const override;
};
