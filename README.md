# CProcessing

[![Tests](https://github.com/DigiPen-Faculty/CProcessing/actions/workflows/tests.yml/badge.svg)](https://github.com/DigiPen-Faculty/CProcessing/actions/workflows/tests.yml)
[![Latest release](https://img.shields.io/github/v/release/DigiPen-Faculty/CProcessing)](https://github.com/DigiPen-Faculty/CProcessing/releases/latest)
[![MIT License](https://img.shields.io/github/license/DigiPen-Faculty/CProcessing)](LICENSE)

A Processing-style 2D game library for C, made for teaching. Windows, Linux and macOS.

![Six of the example programs: a sunset drawn with gradients, a brick wall at night with lit windows, a campfire of particles, an animated slime, curves with a car driving round a road, and shapes with curves and holes](docs/images/examples.gif)

## What is it?
* It's a framework that provides simple implementations for many of the common things used in 2D games all within the C programming language.
* Graphics, Audio, Input, Fonts, Colors, Math (Vectors and Matrices), Random
* It's a library with a C API: a DLL on Windows, a shared library on Linux and macOS. Programs use it from C, or from C++ (its headers and examples are checked as C++ too).
* It runs on Windows, Linux and macOS.
* It was patterned after Processing (Java) and P5.js (JavaScript)
* It exists so students learning C have a colorful, playful place to practice it. [DESIGN.md](DESIGN.md) says what it values and the rules for changing it.

## What does a program look like?
A whole program, a circle that follows the mouse:

```C
#include "cprocessing.h"

void game_init(void)
{
    CP_System_SetWindowSize(800, 600);
}

void game_update(void)
{
    // Clear the screen, then draw a circle that follows the mouse
    CP_Graphics_ClearBackground(CP_Color_Create(40, 40, 40, 255));
    CP_Settings_Fill(CP_Color_Create(255, 160, 0, 255));
    CP_Graphics_DrawCircle(CP_Input_GetMouseX(), CP_Input_GetMouseY(), 50);
}

void game_exit(void)
{
}

int main(void)
{
    CP_Engine_SetNextGameState(game_init, game_update, game_exit);
    CP_Engine_Run();
    return 0;
}
```

CProcessing calls `game_init` once at the start, `game_update` every frame, and `game_exit` at the end. [Your first program](https://github.com/DigiPen-Faculty/CProcessing/wiki/Your-first-program) explains it step by step.

## What can you do with it?
* It's currently used in GAM100 in Redmond, Malaysia and Singapore as a way for students to very quickly build prototype games and even do their first team game.
* R&D uses it for a whole curriculum series aimed at High School students.
* It could be used in other classes such as AI, Math, and Physics where course projects have students demonstrating cool enemy behaviors or dynamic body collisions and resolutions, but they wouldn't need to write a complete engine or know how to do graphics etc.

## What's next?
* Grab a copy of the [Latest Release](https://github.com/DigiPen-Faculty/CProcessing/releases):
  `CProcessingTemplate.zip` for Visual Studio on Windows, or the CMake starter project (for CLion and other CMake tools) for Windows (`CProcessingTemplate-windows-cmake.zip`), Linux (`CProcessingTemplate-linux-x64.zip`) or macOS (`CProcessingTemplate-macos.zip`).
  The macOS package is tested on Apple silicon Macs; Intel Macs haven't been tested yet. Please [report problems](https://github.com/DigiPen-Faculty/CProcessing/issues).
* Read through the [Documentation](https://github.com/DigiPen-Faculty/CProcessing/wiki). New to CProcessing? [Start here](https://github.com/DigiPen-Faculty/CProcessing/wiki/Start-here), then the lessons and projects listed on the documentation's home page: they go from a first window to a game of your own.
* Read, run and copy from the [Examples](examples/): small complete programs for movement, collision, sprite animation, a camera, game states, text and sound. They're also in every release package.
* See what changed in each release in the [Changelog](CHANGELOG.md).
* Have fun building awesome stuff!

## Building from source
* **Windows:** open `CProcessing.sln` in Visual Studio.
* **Windows, Linux and macOS:** use CMake (`cmake -B build && cmake --build build`).
* See [BUILDING.md](BUILDING.md) for details and platform notes, and
  [DEPENDENCIES.md](DEPENDENCIES.md) for the third-party libraries and how they're pinned.

## License
The library is offered under the [MIT License](https://github.com/DigiPen-Faculty/CProcessing/blob/main/LICENSE).

Default font, built into the library:
* Exo 2 by Natanael Gama - licensed under the [SIL Open Font License 1.1](templates/vs/assets/Exo2_license.txt)

## Acknowledgment
* [NanoVG](https://github.com/memononen/nanovg) by Mikko Mononen
* [SoLoud](https://solhsa.com/soloud/) by Jari Komppa
* [GLFW](https://www.glfw.org/) by Marcus Geelnard and Camilla Löwy
* [miniaudio](https://miniaud.io/) by David Reid
