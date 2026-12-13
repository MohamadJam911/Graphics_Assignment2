#version 300 es
precision highp float;
precision highp int;

struct Camera {
    vec3 pos;
    vec3 forward;
    vec3 right;
    vec3 up;
};

struct Plane {
    vec3 point;
    vec3 normal;
    vec3 color;
};

struct Sphere {
    vec3 center;
    float radius;
    vec3 color;
    int type; // 0: opaque, 1: reflective, 2: refractive
};

struct Light {
    vec3 position;
    vec3 direction;
    vec3 color;
    float shininess;
    float cutoff; // if > 0.0 then spotlight else directional light
};

struct HitInfo {
    vec3 rayOrigin;
    vec3 rayDir;
    float t;
    vec3 baseColor;
    int inside; // 1 if inside the sphere, 0 otherwise
    vec3 hitPoint;
    vec3 normal;
    int type; // 0: diffuse, 1: reflective
};

const int TYPE_DIFFUSE = 0;
const int TYPE_REFLECTIVE = 1;
const int TYPE_REFRACTIVE = 2;

const int MAX_SPHERES = 16;
const int MAX_LIGHTS = 4;
const int MAX_DEPTH = 5;

// Global ambient intensity (not passed from JavaScript, so it is fixed here)
const vec3 AMBIENT = vec3(0.1, 0.1, 0.1);

// Specular coefficient Ks, the same for all objects (as in Part 1)
const vec3 KS = vec3(0.7, 0.7, 0.7);

// Smallest t accepted as a hit (avoids hitting the surface we start from)
const float EPSILON = 1e-3;

// Larger than any real hit distance
const float INF = 1e30;

// Bonus: shadows, mirror reflection and transparency (false = basic Phong only)
const bool ENABLE_BONUS = true;

// Refractive index of transparent spheres (air is 1.0), as in Part 1
const float REFRACTIVE_INDEX = 1.5;

in vec2 vUV;
out vec4 FragColor;

uniform float uTime;
uniform ivec2 uResolution; // width and height of canvas


uniform Camera cam;
uniform Sphere uSpheres[MAX_SPHERES];
uniform int uNumSpheres;

uniform Light uLights[MAX_LIGHTS];
uniform int uNumLights;

uniform Plane uPlane;

vec3 checkerboardColor(vec3 rgbColor, vec3 hitPoint) {
    // Checkerboard pattern
    float scaleParameter = 2.0;
    float checkerboard = 0.0;
    if (hitPoint.x < 0.0) {
    checkerboard += floor((0.5 - hitPoint.x) / scaleParameter);
    }
    else {
    checkerboard += floor(hitPoint.x / scaleParameter);
    }
    if (hitPoint.z < 0.0) {
    checkerboard += floor((0.5 - hitPoint.z) / scaleParameter);
    }
    else {
    checkerboard += floor(hitPoint.z / scaleParameter);
    }
    checkerboard = (checkerboard * 0.5) - float(int(checkerboard * 0.5));
    checkerboard *= 2.0;
    if (checkerboard > 0.5) {
    return 0.5 * rgbColor;
    }
    return rgbColor;
}

// Lecture formula: solve |P0 + tV - c|^2 = r^2, i.e. a t^2 + 2b t + c = 0 with a = |V|^2.
// Returns the nearest t > EPSILON, or -1.0 if the ray misses the sphere.
float intersectSphere(vec3 rayOrigin, vec3 rayDir, Sphere s) {
    vec3 L = rayOrigin - s.center;               // from center to ray origin
    float a = dot(rayDir, rayDir);
    float b = dot(rayDir, L);                    // half of the usual b
    float c = dot(L, L) - s.radius * s.radius;
    float disc = b * b - a * c;                  // quarter of the usual discriminant
    if (disc < 0.0) return -1.0;                 // ray misses the sphere

    float sq = sqrt(disc);
    float t1 = (-b - sq) / a;                    // near hit
    float t2 = (-b + sq) / a;                    // far hit
    if (t1 > EPSILON) return t1;
    if (t2 > EPSILON) return t2;                 // ray starts inside the sphere
    return -1.0;
}

// Lecture formula: t = (V0 - P0).n / (v.n), with V0 = uPlane.point.
// Returns t > EPSILON, or -1.0 if the ray misses the plane.
float intersectPlane(vec3 rayOrigin, vec3 rayDir, Plane p) {
    float vn = dot(rayDir, p.normal);
    if (abs(vn) < 1e-6) return -1.0;             // ray is parallel to the plane
    float t = dot(p.point - rayOrigin, p.normal) / vn;
    return (t > EPSILON) ? t : -1.0;
}

/* intersects scene. gets ray origin and direction, returns hit data
 * (hit.t < 0.0 means nothing was hit) */
HitInfo intersectScene(vec3 rayOrigin, vec3 rayDir) {
    HitInfo hit;
    hit.rayOrigin = rayOrigin;
    hit.rayDir = rayDir;
    hit.t = INF;
    hit.inside = 0;
    hit.type = TYPE_DIFFUSE;

    // Spheres (GLSL loops need a constant bound, so stop at uNumSpheres)
    int hitSphere = -1;                          // index of the nearest sphere, -1 if none
    for (int i = 0; i < MAX_SPHERES; i++) {
        if (i >= uNumSpheres) break;
        float t = intersectSphere(rayOrigin, rayDir, uSpheres[i]);
        if (t > 0.0 && t < hit.t) {
            hit.t = t;
            hitSphere = i;
        }
    }

    // The plane
    bool hitPlane = false;
    float tp = intersectPlane(rayOrigin, rayDir, uPlane);
    if (tp > 0.0 && tp < hit.t) {
        hit.t = tp;
        hitPlane = true;
    }

    if (!hitPlane && hitSphere < 0) {
        hit.t = -1.0;                            // background
        return hit;
    }

    hit.hitPoint = rayOrigin + hit.t * rayDir;
    if (hitPlane) {
        hit.normal = normalize(uPlane.normal);
        hit.baseColor = checkerboardColor(uPlane.color, hit.hitPoint);
        hit.type = TYPE_DIFFUSE;
    } else {
        Sphere s = uSpheres[hitSphere];
        hit.normal = (hit.hitPoint - s.center) / s.radius;
        hit.baseColor = s.color;
        hit.type = s.type;
    }

    // Use the side of the surface the ray sees; remember if we are inside a sphere
    if (dot(hit.normal, rayDir) > 0.0) {
        hit.normal = -hit.normal;
        hit.inside = hitPlane ? 0 : 1;
    }
    return hit;
}

// Lecture: R = 2(N.L)N - L  (L points away from the surface, R is L mirrored around N)
vec3 reflectDir(vec3 L, vec3 N) {
    return 2.0 * dot(N, L) * N - L;
}

// Lecture (Snell's law): T = (eta*cos_i - cos_r) N - eta*L,  eta = n_i / n_r.
// L points away from the surface on the incoming side, N points to that side too.
// Returns false on total internal reflection (no refracted ray).
bool refractDir(vec3 L, vec3 N, float eta, out vec3 T) {
    float cosI = dot(N, L);
    float sin2R = eta * eta * (1.0 - cosI * cosI);   // sin^2 of the refraction angle
    if (sin2R > 1.0) return false;
    float cosR = sqrt(1.0 - sin2R);
    T = normalize((eta * cosI - cosR) * N - eta * L);
    return true;
}

// Shadow ray (lecture): is any object between the point and the light?
// maxT is the distance to the light (INF for a directional light), so objects
// behind a spotlight are ignored.
bool inShadow(vec3 point, vec3 L, float maxT) {
    for (int i = 0; i < MAX_SPHERES; i++) {
        if (i >= uNumSpheres) break;
        float t = intersectSphere(point, L, uSpheres[i]);
        if (t > 0.0 && t < maxT) return true;
    }
    float tp = intersectPlane(point, L, uPlane);
    return (tp > 0.0 && tp < maxT);
}

/* calculates color based on hit data
 * Phong (lecture): I = Ka*Ia + sum_i ( Kd*(N.Li) + Ks*(V.Ri)^n ) * Si * Ii,  Ka = Kd = object color
 * (Si = 0 if the light is blocked - only with ENABLE_BONUS, otherwise always 1) */
vec3 calcColor(HitInfo hit) {
    if (hit.t < 0.0) return vec3(0.0);           // black background

    vec3 N = hit.normal;
    vec3 V = -hit.rayDir;                        // from the point back to the eye
    vec3 K = hit.baseColor;

    vec3 color = K * AMBIENT;
    for (int i = 0; i < MAX_LIGHTS; i++) {
        if (i >= uNumLights) break;
        Light light = uLights[i];

        // L: unit vector from the point toward the light; maxT: distance to the light
        vec3 L;
        float maxT = INF;
        if (light.cutoff > 0.0) {
            // Spotlight: lights the point only inside its cone
            L = normalize(light.position - hit.hitPoint);
            maxT = length(light.position - hit.hitPoint);
            if (dot(-L, normalize(light.direction)) < light.cutoff) continue;
        } else {
            // Directional light: same direction everywhere
            L = -normalize(light.direction);
        }

        float NdotL = dot(N, L);
        if (NdotL <= 0.0) continue;              // light is behind the surface

        if (ENABLE_BONUS && inShadow(hit.hitPoint, L, maxT)) continue;   // S_i = 0

        vec3 R = reflectDir(L, N);               // L mirrored around N
        float VdotR = max(0.0, dot(V, R));

        vec3 diffuse  = K * NdotL;
        vec3 specular = KS * pow(VdotR, light.shininess);   // n comes from the light here
        color += (diffuse + specular) * light.color;
    }
    return clamp(color, 0.0, 1.0);
}

/* Bonus: iterative version of the recursive ray tracer (GLSL has no recursion).
 * Each loop iteration follows the ray one bounce further:
 *  - mirror: ignore the material, continue with the reflected ray
 *  - glass:  ignore the material, continue with the refracted ray (Snell, n = 1.5)
 *  - other:  return its Phong color
 * Like Part 1, the camera ray is level 1 and after MAX_DEPTH levels the color is black.
 * The level grows only when the ray leaves a transparent sphere, not when it enters. */
vec3 traceRay(vec3 origin, vec3 dir) {
    int depth = 1;
    for (int step = 0; step < 4 * MAX_DEPTH; step++) {   // constant bound required by GLSL
        if (depth > MAX_DEPTH) break;

        HitInfo hit = intersectScene(origin, dir);
        if (hit.t < 0.0) return vec3(0.0);               // background

        if (hit.type == TYPE_REFLECTIVE) {
            origin = hit.hitPoint;
            dir = reflectDir(-dir, hit.normal);
            depth++;
            continue;
        }

        if (hit.type == TYPE_REFRACTIVE) {
            // air -> glass when entering, glass -> air when leaving
            float eta = (hit.inside == 1) ? REFRACTIVE_INDEX : 1.0 / REFRACTIVE_INDEX;
            vec3 T;
            if (!refractDir(-dir, hit.normal, eta, T))
                T = reflectDir(-dir, hit.normal);        // total internal reflection
            origin = hit.hitPoint;
            dir = T;
            if (hit.inside == 1) depth++;                // just left the sphere
            continue;
        }

        return calcColor(hit);
    }
    return vec3(0.0);                                    // too many bounces: black
}

/* scales UV coordinates based on resolution
 * uv given uv are [0, 1] range
 * returns new coordinates where y range [-1, 1] and x scales according to window resolution
 */
vec2 scaleUV(vec2 uv) {
    float aspect = float(uResolution.x) / float(uResolution.y);   // width / height
    return vec2((uv.x * 2.0 - 1.0) * aspect, uv.y * 2.0 - 1.0);
}

void main() {
    vec2 uv = scaleUV(vUV);
    vec3 rayDir = normalize(cam.forward + uv.x * cam.right + uv.y * cam.up);

    vec3 color;
    if (ENABLE_BONUS) {
        color = traceRay(cam.pos, rayDir);
    } else {
        HitInfo hitInfo = intersectScene(cam.pos, rayDir);
        color = calcColor(hitInfo);
    }
    FragColor = vec4(color, 1.0);
}

