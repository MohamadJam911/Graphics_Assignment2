#include "RayTracer.h"

#include <algorithm>
#include <cmath>

// Specular coefficient Ks, the same for all objects
static const glm::vec3 KS(0.7f, 0.7f, 0.7f);

RayTracer::RayTracer(const Scene& scene, int width, int height, bool fixedCamera, int samplesPerAxis)
    : scene(scene), width(width), height(height), fixedCamera(fixedCamera), samplesPerAxis(samplesPerAxis)
{
    // Phase 2 camera basis: forward and up from the file, right is perpendicular to both
    forward = glm::normalize(scene.forward);
    right   = glm::normalize(glm::cross(forward, scene.up));
    up      = glm::cross(right, forward);   // re-orthogonalized, already unit length
}

Ray RayTracer::primaryRay(float px, float py) const {
    // Image point in [-1,1] x [-1,1], u to the right and v upward
    float u = -1.0f + px * 2.0f / width;
    float v =  1.0f - py * 2.0f / height;

    glm::vec3 pixel;
    if (fixedCamera) {
        // Phase 1: the screen is the square [-1,1] x [-1,1] on the plane z = 0
        pixel = glm::vec3(u, v, 0.0f);
    } else {
        // Phase 2: screen center is 'screenDistance' in front of the eye
        glm::vec3 center = scene.eye + scene.screenDistance * forward;
        pixel = center + u * (scene.screenWidth / 2.0f) * right
                       + v * (scene.screenHeight / 2.0f) * up;
    }

    Ray ray;
    ray.origin = scene.eye;
    ray.direction = glm::normalize(pixel - scene.eye);
    return ray;
}

// Check every object and keep the smallest positive t
HitInfo RayTracer::closestHit(const Ray& ray) const {
    HitInfo best;
    for (const auto& obj : scene.objects) {
        float t = obj->intersect(ray);
        if (t > 0.0f && (!best.hit || t < best.t)) {
            best.hit = true;
            best.t = t;
            best.object = obj.get();
        }
    }
    if (best.hit) {
        best.point = ray.at(best.t);
        best.normal = best.object->normalAt(best.point);
    }
    return best;
}

// Lecture: R = 2(N.L)N - L  (L points away from the surface, R is L mirrored around N)
static glm::vec3 reflectDir(const glm::vec3& L, const glm::vec3& N) {
    return 2.0f * glm::dot(N, L) * N - L;
}

// Lecture (Snell's law): T = (eta*cos_i - cos_r) N - eta*L,  eta = n_i / n_r.
// L points away from the surface on the incoming side, N points to that side too.
// Returns false on total internal reflection (no refracted ray).
static bool refractDir(const glm::vec3& L, const glm::vec3& N, float eta, glm::vec3& T) {
    float cosI = glm::dot(N, L);
    float sin2R = eta * eta * (1.0f - cosI * cosI);   // sin^2 of the refraction angle
    if (sin2R > 1.0f) return false;
    float cosR = std::sqrt(1.0f - sin2R);
    T = glm::normalize((eta * cosI - cosR) * N - eta * L);
    return true;
}

// Checkerboard pattern from the assignment: returns 0.5 in dark squares, 1 otherwise
static float checkerboardFactor(const glm::vec3& hitPoint, float scaleParameter) {
    // scaleParameter = size of one square (0.5 in the assignment)
    float checkerboard = 0.0f;
    if (hitPoint.x < 0) checkerboard += std::floor((0.5f - hitPoint.x) / scaleParameter);
    else                checkerboard += std::floor(hitPoint.x / scaleParameter);
    if (hitPoint.y < 0) checkerboard += std::floor((0.5f - hitPoint.y) / scaleParameter);
    else                checkerboard += std::floor(hitPoint.y / scaleParameter);
    checkerboard = (checkerboard * 0.5f) - int(checkerboard * 0.5f);
    checkerboard *= 2.0f;
    return (checkerboard > 0.5f) ? 0.5f : 1.0f;
}

// Shadow ray from the point toward the light; blocked if it hits something before the light.
// For a spotlight, objects behind it (t > distance to the light) are ignored.
bool RayTracer::inShadow(const glm::vec3& point, const Light& light) const {
    Ray shadowRay;
    shadowRay.origin = point;
    shadowRay.direction = light.directionFrom(point);
    float maxT = light.distanceFrom(point);

    for (const auto& obj : scene.objects) {
        float t = obj->intersect(shadowRay);
        if (t > 0.0f && t < maxT) return true;
    }
    return false;
}

// I = Ka*Ia + sum_i ( Kd*(N.Li) + Ks*(V.Ri)^n ) * Si * Ii
glm::vec3 RayTracer::phongColor(const Ray& ray, const HitInfo& hit) const {
    const Object& obj = *hit.object;
    glm::vec3 N = hit.normal;
    glm::vec3 V = -ray.direction;                       // from the point back to the eye
    if (glm::dot(N, V) < 0.0f) N = -N;                  // use the side of the surface we see

    // Ka = Kd = "c"; on planes it is halved in the dark checkerboard squares
    glm::vec3 K = obj.color;
    if (dynamic_cast<const Plane*>(&obj)) K *= checkerboardFactor(hit.point, scene.checkerScale);

    glm::vec3 color = K * scene.ambient;
    for (const auto& light : scene.lights) {
        if (!light->reaches(hit.point)) continue;       // outside a spotlight cone

        glm::vec3 L = light->directionFrom(hit.point);
        float NdotL = glm::dot(N, L);
        if (NdotL <= 0.0f) continue;                    // light is behind the surface

        if (inShadow(hit.point, *light)) continue;      // S_i = 0

        glm::vec3 R = reflectDir(L, N);                 // L mirrored around N
        float VdotR = std::max(0.0f, glm::dot(V, R));

        glm::vec3 diffuse  = K * NdotL;
        glm::vec3 specular = KS * std::pow(VdotR, obj.shininess);
        color += (diffuse + specular) * light->intensity;
    }
    return color;
}

// Snell's law: refract in, follow the ray inside the sphere, refract out
glm::vec3 RayTracer::refractThrough(const Ray& ray, const HitInfo& hit, int depth) const {
    glm::vec3 N = hit.normal;
    float eta = 1.0f / REFRACTIVE_INDEX;                // air -> glass
    if (glm::dot(N, ray.direction) > 0.0f) {            // ray starts inside the object
        N = -N;
        eta = REFRACTIVE_INDEX;
    }

    Ray inside;
    inside.origin = hit.point;
    if (!refractDir(-ray.direction, N, eta, inside.direction))
        inside.direction = reflectDir(-ray.direction, N);   // total internal reflection

    // Only spheres have an "other side"; for other shapes just continue the bent ray
    const Sphere* sphere = dynamic_cast<const Sphere*>(hit.object);
    if (!sphere || eta > 1.0f) return traceRay(inside, depth + 1);

    // Exit point: the far intersection with the same sphere
    // (from a point on the surface, the near hit is at t ~ 0 and is skipped)
    float t = sphere->intersect(inside);
    if (t <= 0.0f) return traceRay(inside, depth + 1);
    glm::vec3 exitPoint = inside.at(t);
    glm::vec3 exitN = -sphere->normalAt(exitPoint);     // points back into the sphere

    Ray out;
    out.origin = exitPoint;
    if (!refractDir(-inside.direction, exitN, REFRACTIVE_INDEX, out.direction))   // glass -> air
        out.direction = reflectDir(-inside.direction, exitN);                      // total internal reflection

    // Depth grows only once the ray has left the sphere
    return traceRay(out, depth + 1);
}

// Black background; Phong color for normal objects; recursion for mirrors and glass
glm::vec3 RayTracer::traceRay(const Ray& ray, int depth) const {
    if (depth > MAX_DEPTH) return glm::vec3(0.0f);       // too many bounces: black

    HitInfo hit = closestHit(ray);
    if (!hit.hit) return glm::vec3(0.0f);

    switch (hit.object->material) {
        case Material::Reflective: {
            // Mirror: ignore the material and use the reflected color
            glm::vec3 N = hit.normal;
            if (glm::dot(N, ray.direction) > 0.0f) N = -N;
            Ray reflected;
            reflected.origin = hit.point;
            reflected.direction = reflectDir(-ray.direction, N);
            return traceRay(reflected, depth + 1);
        }
        case Material::Transparent:
            // Glass: ignore the material and use the refracted color
            return refractThrough(ray, hit, depth);
        default:
            return phongColor(ray, hit);
    }
}

std::vector<unsigned char> RayTracer::render() const {
    std::vector<unsigned char> image(width * height * 3);
    const int k = samplesPerAxis;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            // Lecture (anti-aliasing): shoot k x k rays through the pixel and average their colors.
            // The rays go through the centers of a k x k grid of sub-pixels; k = 1 is the pixel center.
            glm::vec3 sum(0.0f);
            for (int j = 0; j < k; j++)
                for (int i = 0; i < k; i++) {
                    float px = x + (i + 0.5f) / k;
                    float py = y + (j + 0.5f) / k;
                    sum += glm::clamp(traceRay(primaryRay(px, py), 1), 0.0f, 1.0f);
                }
            glm::vec3 color = sum / float(k * k);

            // Convert [0,1] to [0,255] (truncation, same as the supplied result images)
            int i = (y * width + x) * 3;                 // index of this pixel's red byte
            image[i + 0] = (unsigned char)(color.r * 255.0f);
            image[i + 1] = (unsigned char)(color.g * 255.0f);
            image[i + 2] = (unsigned char)(color.b * 255.0f);
        }
    }
    return image;
}
