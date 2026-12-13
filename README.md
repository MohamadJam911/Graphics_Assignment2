# Computer Graphics - Assignment 2: Ray Tracing

All commands are run in PowerShell from the main project folder (`Assignment2`).
`Explanation.txt` has the full list of changes.

## Part 1 - C++ ray tracer

Run:

```
cd part1
.\build_and_run.bat scenes\scene1.txt
```

See the result:

```
start output\scene1.png
```

Other scenes: `scene2` - `scene6`, `scene21`, `scene41`, `scene51` (change the name in both commands).
The expected image of each scene is next to it, for example `scenes\scene1.png`.

## Bonus - Checkerboard FFT

Run:

```
cd part1
.\build_fft.bat
```

With another square size:

```
.\build_fft.bat scenes\checker.txt 256 0.02
```

See the result (images, spectra and `report.txt`):

```
start output\fft
```

## Part 2 - Fragment shader ray tracer

Run:

```
cd part2
python -m http.server 8080
```

See the result: open http://127.0.0.1:8080/ in the browser.
Click the screen, move with W A S D, Space / Shift for up / down, mouse to look around, P to move the scene.

## Bonus - Shadows, reflection and refraction in the shader

Already on in Part 2. To see the scene without the bonus, change this line at the top of
`part2\shaders\raytracer.frag` to `false` and refresh the page:

```
const bool ENABLE_BONUS = true;
```
