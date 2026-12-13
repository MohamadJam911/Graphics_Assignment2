#pragma once
#include <glm/glm.hpp>
#include <vector>

#include "Ray.h"
#include "Scene.h"

// Max recursion level (the camera ray is level 1, every mirror/glass bounce adds 1)
constexpr int MAX_DEPTH = 5;

// Refractive index of transparent objects (air is 1.0)
constexpr float REFRACTIVE_INDEX = 1.5f;

// Renders a scene into an RGB image (one or more rays per pixel)
class RayTracer {
public:
    // fixedCamera = true uses the phase 1 camera (screen [-1,1]^2 on z = 0)
    // samplesPerAxis = k shoots k x k rays per pixel and averages them (1 = one ray through the center)
    RayTracer(const Scene& scene, int width, int height, bool fixedCamera = false, int samplesPerAxis = 1);

    // Render the whole image; returns width * height * 3 bytes (RGB, top row first)
    std::vector<unsigned char> render() const;

private:
    const Scene& scene;
    int  width, height;
    bool fixedCamera;
    int  samplesPerAxis;

    // Camera basis for phase 2 (unit vectors)
    glm::vec3 forward, right, up;

    // Ray from the eye through point (px, py) of the image, in pixel units
    // (px = x + 0.5, py = y + 0.5 is the center of pixel (x, y))
    Ray primaryRay(float px, float py) const;

    // Nearest object the ray hits (hit.hit is false if none)
    HitInfo closestHit(const Ray& ray) const;

    // Color seen along a ray; depth = current recursion level
    glm::vec3 traceRay(const Ray& ray, int depth) const;

    // Phong lighting at a hit point (ambient + diffuse + specular, with shadows)
    glm::vec3 phongColor(const Ray& ray, const HitInfo& hit) const;

    // Is anything between the point and the light? (S_i = 0 in the Phong formula)
    bool inShadow(const glm::vec3& point, const Light& light) const;

    // Color seen through a transparent sphere (refract in, travel inside, refract out)
    glm::vec3 refractThrough(const Ray& ray, const HitInfo& hit, int depth) const;
};
