@echo off
rem Build and run the FFT bonus. Usage: build_fft.bat [scene] [image size] [square size] [threshold]
rem Needs FFTW from MSYS2: C:\msys64\usr\bin\pacman.exe -S --needed mingw-w64-ucrt-x86_64-fftw
rem make/g++ cannot read folders with Hebrew in the path, so we map Assignment2 to drive R: first
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
pushd "%~dp0.."
subst R: /d >nul 2>&1
subst R: "%CD%"
R:
cd \part1
if not exist bin mkdir bin
echo === build fft_bonus ===
g++ -std=c++17 -O2 -Wall -I./include -I./src bonus/fft_bonus.cpp src/Scene.cpp src/SceneObjects.cpp src/Lights.cpp src/RayTracer.cpp src/stb_image_write.cpp -lfftw3 -o bin/fft_bonus.exe
if errorlevel 1 goto done
echo === run ===
bin\fft_bonus.exe %*
:done
C:
subst R: /d
popd
