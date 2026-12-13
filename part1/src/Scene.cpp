#include "Scene.h"

#include <fstream>
#include <iostream>
#include <sstream>

// Read a scene file.
// Lines are collected first and matched by order at the end,
// so the file is read correctly whatever order the lines come in.
bool Scene::load(const std::string &path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        std::cerr << "Cannot open scene file: " << path << std::endl;
        return false;
    }

    // One entry per "o"/"r"/"t" line: its letter and 4 values
    std::vector<std::pair<char, glm::vec4>> objectLines;
    std::vector<glm::vec4> colors;      // "c" lines
    std::vector<glm::vec4> directions;  // "d" lines
    std::vector<glm::vec4> positions;   // "p" lines (spotlights only)
    std::vector<glm::vec4> intensities; // "i" lines

    std::string line;
    while (std::getline(file, line))
    {
        std::istringstream in(line);
        char tag;
        glm::vec4 v;
        if (!(in >> tag >> v.x >> v.y >> v.z >> v.w))
            continue; // skip empty and bad lines

        switch (tag)
        {
        case 'e':
            eye = glm::vec3(v);
            screenDistance = v.w;
            break;
        case 'u':
            up = glm::vec3(v);
            screenHeight = v.w;
            break;
        case 'f':
            forward = glm::vec3(v);
            screenWidth = v.w;
            break;
        case 'a':
            ambient = glm::vec3(v);
            break;
        case 'o':
        case 'r':
        case 't':
            objectLines.push_back({tag, v});
            break;
        case 'c':
            colors.push_back(v);
            break;
        case 'd':
            directions.push_back(v);
            break;
        case 'p':
            positions.push_back(v);
            break;
        case 'i':
            intensities.push_back(v);
            break;
        default:
            std::cerr << "Unknown line type '" << tag << "' ignored" << std::endl;
        }
    }

    // Objects: 4th value > 0 is a sphere radius, otherwise it is a plane's d
    for (size_t k = 0; k < objectLines.size(); k++)
    {
        char tag = objectLines[k].first;
        glm::vec4 v = objectLines[k].second;

        std::unique_ptr<Object> obj;
        if (v.w > 0.0f)
            obj = std::make_unique<Sphere>(glm::vec3(v), v.w);
        else
            obj = std::make_unique<Plane>(glm::vec3(v), v.w);

        if (tag == 'r')
            obj->material = Material::Reflective;
        else if (tag == 't')
            obj->material = Material::Transparent;

        // k-th "c" line belongs to the k-th object
        if (k < colors.size())
        {
            obj->color = glm::vec3(colors[k]);
            obj->shininess = colors[k].w;
        }
        objects.push_back(std::move(obj));
    }

    // Lights: 4th value of "d" is 0 for directional, 1 for spotlight
    size_t spotIndex = 0; // next "p" line to use
    for (size_t k = 0; k < directions.size(); k++)
    {
        glm::vec4 v = directions[k];

        std::unique_ptr<Light> light;
        if (v.w > 0.5f)
        {
            auto spot = std::make_unique<SpotLight>(glm::vec3(v));
            // "p" lines are matched to spotlights in order
            if (spotIndex < positions.size())
            {
                spot->position = glm::vec3(positions[spotIndex]);
                spot->cosCutoff = positions[spotIndex].w;
            }
            spotIndex++;
            light = std::move(spot);
        }
        else
        {
            light = std::make_unique<DirectionalLight>(glm::vec3(v));
        }

        // k-th "i" line belongs to the k-th light
        if (k < intensities.size())
            light->intensity = glm::vec3(intensities[k]);
        lights.push_back(std::move(light));
    }

    // Warn if the counts don't match (scene file problem)
    if (colors.size() != objectLines.size())
        std::cerr << "Warning: " << objectLines.size() << " objects but "
                  << colors.size() << " color lines" << std::endl;
    if (intensities.size() != directions.size())
        std::cerr << "Warning: " << directions.size() << " lights but "
                  << intensities.size() << " intensity lines" << std::endl;
    if (positions.size() != spotIndex)
        std::cerr << "Warning: " << spotIndex << " spotlights but "
                  << positions.size() << " position lines" << std::endl;

    return true;
}

// Helper for printing a vec3
static std::string str(const glm::vec3 &v)
{
    std::ostringstream out;
    out << "(" << v.x << ", " << v.y << ", " << v.z << ")";
    return out.str();
}

void Scene::print() const
{
    std::cout << "Camera  eye " << str(eye) << "  screen distance " << screenDistance << "\n"
              << "        up " << str(up) << "  forward " << str(forward)
              << "  screen " << screenWidth << " x " << screenHeight << "\n"
              << "Ambient " << str(ambient) << "\n";

    const char *names[] = {"normal", "reflective", "transparent"};
    for (const auto &obj : objects)
    {
        std::cout << "Object  " << names[(int)obj->material] << " ";
        if (auto *s = dynamic_cast<Sphere *>(obj.get()))
            std::cout << "sphere center " << str(s->center) << " r " << s->radius;
        else if (auto *p = dynamic_cast<Plane *>(obj.get()))
            std::cout << "plane normal " << str(p->normal) << " d " << p->d;
        std::cout << "  color " << str(obj->color) << " n " << obj->shininess << "\n";
    }

    for (const auto &light : lights)
    {
        if (auto *s = dynamic_cast<SpotLight *>(light.get()))
            std::cout << "Light   spot dir " << str(s->direction) << " pos " << str(s->position)
                      << " cos " << s->cosCutoff;
        else if (auto *d = dynamic_cast<DirectionalLight *>(light.get()))
            std::cout << "Light   directional dir " << str(d->direction);
        std::cout << "  intensity " << str(light->intensity) << "\n";
    }
}
