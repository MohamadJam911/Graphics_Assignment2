@echo off
rem Build part1 and run one scene. Usage: build_and_run.bat [scene file], default scenes\scene1.txt
rem make cannot read folders with Hebrew in the path, so we map Assignment2 to drive R: first
set "SCENE=%~1"
if "%SCENE%"=="" set "SCENE=scenes\scene1.txt"
set "PATH=C:\msys64\ucrt64\bin;C:\intellij\ucrt64\bin;%PATH%"
pushd "%~dp0.."
subst R: /d >nul 2>&1
subst R: "%CD%"
R:
cd \part1
echo === mingw32-make ===> build_log.txt
mingw32-make >> build_log.txt 2>&1
echo === run %SCENE% ===>> build_log.txt
if exist bin\main.exe (bin\main.exe "%SCENE%" >> build_log.txt 2>&1) else (echo bin\main.exe not found >> build_log.txt)
type build_log.txt
C:
subst R: /d
popd
