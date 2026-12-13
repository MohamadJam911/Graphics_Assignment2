#include <stb/stb_image_write.h>

#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>

#include "RayTracer.h"
#include "Scene.h"

// Scene to render. Change this path to test another scene,
// or pass a path on the command line: bin/main scenes/scene2.txt
std::string scenePath = "scenes/scene1.txt";

// Output image size in pixels
const int WIDTH = 1000;
const int HEIGHT = 1000;

// true = phase 1 camera (fixed screen on z = 0), false = phase 2 camera from the file
const bool FIXED_CAMERA = false;

int main(int argc, char* argv[])
{
    if (argc > 1) scenePath = argv[1];

    Scene scene;
    if (!scene.load(scenePath)) return 1;

    auto start = std::chrono::steady_clock::now();
    RayTracer tracer(scene, WIDTH, HEIGHT, FIXED_CAMERA);
    std::vector<unsigned char> image = tracer.render();
    auto end = std::chrono::steady_clock::now();
    double seconds = std::chrono::duration<double>(end - start).count();

    // Save as output/<scene name>.png
    std::filesystem::create_directories("output");
    std::string outPath = "output/" + std::filesystem::path(scenePath).stem().string() + ".png";
    if (!stbi_write_png(outPath.c_str(), WIDTH, HEIGHT, 3, image.data(), WIDTH * 3)) {
        std::cerr << "Failed to write " << outPath << std::endl;
        return 1;
    }

    std::cout << "Rendered " << scenePath << " -> " << outPath
              << " (" << WIDTH << "x" << HEIGHT << ", " << seconds << " s)" << std::endl;
    return 0;
}
