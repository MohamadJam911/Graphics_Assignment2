# Computer Graphics - Assignment 2: Ray Tracing

- `part1/` - C++ ray tracer (BasicOpenGL engine). Renders a scene file to a PNG.
  Also contains the checkerboard FFT bonus (`part1/bonus/fft_bonus.cpp`).
- `part2/` - real-time ray tracer in a WebGL fragment shader (`part2/shaders/raytracer.frag`),
  including the shadows / reflection / refraction bonus.

See `Explanation.txt` for the list of changes and more details.

## Part 1 - C++ ray tracer

Windows (MSYS2 / MinGW):

```
cd part1
.\build_and_run.bat scenes\scene1.txt
```

`build_and_run.bat` builds with `mingw32-make` and renders the given scene
(it also works when the folder path has non-English characters).

Linux / macOS:

```
cd part1
make
bin/main scenes/scene1.txt
```

- Result: `part1/output/scene1.png` (1000x1000).
- Scenes: `scene1` - `scene6`, `scene21`, `scene41`, `scene51` (the supplied result images are next to them in `part1/scenes/`).
- Another scene file: pass its path the same way, or change `scenePath` at the top of `src/main.cpp`.

## Bonus - Checkerboard FFT (sampling and reconstruction)

Needs FFTW. On Windows (MSYS2):

```
C:\msys64\usr\bin\pacman.exe -S --needed mingw-w64-ucrt-x86_64-fftw
```

Run (Windows):

```
cd part1
.\build_fft.bat
.\build_fft.bat scenes\checker.txt 256 0.02
```

Run (Linux / macOS):

```
cd part1
g++ -std=c++17 -O2 -Iinclude -Isrc bonus/fft_bonus.cpp src/Scene.cpp src/SceneObjects.cpp src/Lights.cpp src/RayTracer.cpp src/stb_image_write.cpp -lfftw3 -o bin/fft_bonus
bin/fft_bonus scenes/checker.txt 256 0.02
```

- Arguments (all optional): `[scene] [image size] [square size] [threshold]`, defaults `scenes/checker.txt 256 0.006 0.10`.
- Results: `part1/output/fft/` - images with 1 ray and k x k rays per pixel, the reference, their spectra and `report.txt`.

## Part 2 - Fragment shader ray tracer

```
cd part2
python -m http.server 8080
```

Open http://127.0.0.1:8080/ - click the screen, move with W A S D, Space / Shift for up / down, mouse to look around, P to move the scene.

## Bonus - Shadows, reflection and refraction in the shader

Enabled by default. To compare with the basic version, set this at the top of
`part2/shaders/raytracer.frag` and refresh the page:

```
const bool ENABLE_BONUS = false;
```
