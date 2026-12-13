#pragma once
#include <glm/glm.hpp>
#include "Ray.h"

// Smallest t accepted as a hit (avoids hitting the surface we start from)
constexpr float EPSILON = 1e-4f;

// How an object treats light: "o", "r" or "t" in the scene file
enum class Material { Normal, Reflective, Transparent };

// Base class for every shape in the scene
class Object {
public:
    Material  material = Material::Normal;
    glm::vec3 color = glm::vec3(0.0f);   // used as both Ka and Kd
    float     shininess = 1.0f;          // Phong exponent n

    virtual ~Object() = default;

    // Distance t to the nearest hit in front of the ray, or -1 if none
    virtual float intersect(const Ray& ray) const = 0;

    // Surface normal (unit length) at a point on the object
    virtual glm::vec3 normalAt(const glm::vec3& point) const = 0;
};

// Sphere: center + radius
class Sphere : public Object {
public:
    glm::vec3 center;
    float     radius;

    Sphere(const glm::vec3& center, float radius);

    float     intersect(const Ray& ray) const override;
    glm::vec3 normalAt(const glm::vec3& point) const override;
};

// Infinite plane: normal . P + d = 0
class Plane : public Object {
public:
    glm::vec3 normal;   // normalized (a, b, c)
    float     d;        // d divided by |(a, b, c)|, so the equation still holds

    Plane(const glm::vec3& abc, float d);

    float     intersect(const Ray& ray) const override;
    glm::vec3 normalAt(const glm::vec3& point) const override;
};
