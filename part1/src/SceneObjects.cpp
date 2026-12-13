#include "SceneObjects.h"
#include <cmath>

// ---------- Sphere ----------

Sphere::Sphere(const glm::vec3& center, float radius)
    : center(center), radius(radius) {}

// Ray-sphere intersection (lecture): |P0 + tV - c|^2 = r^2  ->  a t^2 + 2b t + c = 0, a = |V|^2.
// We keep a = |V|^2 (not 1) and use doubles: in scene21 the camera is far away (t ~ 100) and the
// small float error put hit points slightly inside the sphere, so spheres shadowed themselves.
float Sphere::intersect(const Ray& ray) const {
    glm::dvec3 L = glm::dvec3(ray.origin) - glm::dvec3(center);   // from center to ray origin
    glm::dvec3 D = glm::dvec3(ray.direction);
    double a = glm::dot(D, D);
    double b = glm::dot(D, L);                       // half of the usual b
    double c = glm::dot(L, L) - double(radius) * radius;
    double disc = b * b - a * c;                     // quarter of the usual discriminant
    if (disc < 0.0) return -1.0f;                    // ray misses the sphere

    double s = std::sqrt(disc);
    double t1 = (-b - s) / a;                        // near hit
    double t2 = (-b + s) / a;                        // far hit
    if (t1 > EPSILON) return float(t1);
    if (t2 > EPSILON) return float(t2);              // ray starts inside the sphere
    return -1.0f;                                    // sphere is behind the ray
}

glm::vec3 Sphere::normalAt(const glm::vec3& point) const {
    return (point - center) / radius;
}

// ---------- Plane ----------

// Normalize (a, b, c) and scale d by the same factor
Plane::Plane(const glm::vec3& abc, float d) {
    float len = glm::length(abc);
    normal = abc / len;
    this->d = d / len;
}

// Lecture formula: t = (V0 - P0).n / (v.n), with V0 a point on the plane.
// With a unit normal, V0 = -d * n lies on the plane (n.V0 + d = 0).
float Plane::intersect(const Ray& ray) const {
    float vn = glm::dot(ray.direction, normal);
    if (std::fabs(vn) < 1e-6f) return -1.0f;        // ray is parallel to the plane

    glm::vec3 V0 = -d * normal;                      // point on the plane
    float t = glm::dot(V0 - ray.origin, normal) / vn;
    return (t > EPSILON) ? t : -1.0f;
}

glm::vec3 Plane::normalAt(const glm::vec3& /*point*/) const {
    return normal;
}
