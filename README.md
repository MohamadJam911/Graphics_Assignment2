# Computer Graphics - Assignment 2: Ray Tracing

- `part1/` - C++ ray tracer (BasicOpenGL engine). Renders a scene file to a PNG.
  Also contains the checkerboard FFT bonus (`part1/bonus/fft_bonus.cpp`).
- `part2/` - real-time ray tracer in a WebGL fragment shader (`part2/shaders/raytracer.frag`),
  including the shadows / reflection / refraction bonus.

See `Explanation.txt` for the list of changes and how to run each part.

## Part 1

```
cd part1
make
bin/main scenes/scene1.txt      # result: output/scene1.png
```

## Part 2

```
cd part2
python -m http.server 8080
# open http://127.0.0.1:8080/
```
