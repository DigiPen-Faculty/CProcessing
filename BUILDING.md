# Building CProcessing

CProcessing builds on **Windows**, **Linux** and **macOS**. There are two ways
to build it:

- **Visual Studio solution (Windows):** the workflow students and faculty
  use, with Visual Studio 2026.
- **CMake (Windows, Linux, macOS):** builds the library, the examples
  and the tests from source on any platform.

Most students only need the
[latest release](https://github.com/DigiPen-Faculty/CProcessing/releases)
template project. This page is for building CProcessing itself. Before
changing the API, read [DESIGN.md](DESIGN.md): what CProcessing values, and the
rules for what goes in the library and how it is named.

## Repository layout

| Folder | What is in it |
|---|---|
| `CProcessing/` | The library: `src/` (our code), the public headers in `inc/`, and `third_party/` (the bundled libraries: `glad/`, `glfw/`, `nanovg/`, `soloud/`, `vect/`). |
| `CProcessing.sln` | The Visual Studio solution. |
| `examples/` | Small complete programs, and `lessons/`, one program per lesson. |
| `templates/vs/`, `templates/cmake/` | The student templates for Visual Studio and for CMake (Linux, macOS, or Windows). `templates/vs/assets/` is the assets folder every package and example uses. |
| `tests/` | `tier1/` and `tier2/` (the two test programs) and `unity/` (the test framework they share). |
| `docs/`, `tools/`, `cmake/` | The lessons, helper scripts (including `build_release_package.bat`), and CMake modules. |

The release packages students download hold one `CProcessingTemplate/` folder with `CProcessing/` (the headers and the library), `assets/` and `examples/`, and the project files.

### Naming and layout

One rule, checked in CI by `tools/check_layout.py`:

* Every folder and file we author is **lowercase, with words joined by
  underscores**: `third_party`, `01_first_window`, `test_cp_color.c`,
  `build_release_package.bat`. That includes `assets/` and `examples/` in the
  release packages, which are copies of repository folders.
* **Product and project names keep their case:** `CProcessing` (the folder, the
  solution and project files, the library), the `CProcessing_*` projects,
  `MyGame`.
* **A short list of fixed names is the exception** (each is a pattern in
  `tools/check_layout.py`, so adding one is visible in review):
  * documents with an ALL-CAPS name (`README.md`, `LICENSE`, `CHANGELOG.md`,
    `CPROCESSING.md`), `CMakeLists.txt` and dot-files;
  * the library's `CP_*.c` and `Internal_*.h` in `CProcessing/src/`, which
    mirror the `CP_` names of the API;
  * `docs/lessons/Lesson-NN-Title.md` and `docs/lessons/images/`, which become
    wiki pages and pictures, and the teachers' `Open CProcessing Docs.html`;
  * everything below `CProcessing/third_party/<library>/` and `tests/unity/`,
    which keep their upstream names (the folders around them are ours);
  * the image, sound and font files in an `assets/` folder, which programs
    refer to by name (`BassDrum.wav`, `SlimeSheet.png`).

### License headers

CProcessing is MIT licensed (`LICENSE`). Every source file we author says so in
its own comment syntax, near the top, and `tools/check_license_headers.py`
checks it in CI:

    SPDX-License-Identifier: MIT
    Copyright (c) <year, or first year-2026> DigiPen Institute of Technology and CProcessing contributors

* The years start when the file was first committed (the library and
  the examples that grew from its old demos say 2019, the year of the
  original code).
* **Not covered:** the bundled libraries and Unity (their own licenses, see
  `DEPENDENCIES.md`), the templates (the student's files), and the embedded
  Exo 2 font data, which says `SPDX-License-Identifier: OFL-1.1`.
* An example or lesson you copy over `main.c` keeps its two header lines: the
  MIT license asks for the copyright notice to stay with copies of the code.
  Your own changes are yours.

## Windows: Visual Studio solution

Open `CProcessing.sln` in Visual Studio 2026 and
build. The projects use Visual Studio 2026's compiler (platform toolset
v145), as does the student template. The solution contains:

| Project | Folder | What it is |
|---|---|---|
| `CProcessing` | `CProcessing/` | The library: `CProcessing.dll`, or `CProcessingd.dll` for Debug. |
| `CProcessing_Tests` | `tests/tier1/` | Tier 1 tests: pure functions, no window needed. |
| `CProcessing_Tests_Tier2` | `tests/tier2/` | Tier 2 tests: drives the real engine and checks the rendered pixels. |

### The Visual Studio template

`templates/vs/` is the student template, `CProcessingTemplate.zip` on
the Releases page. Its `CProcessing` folder (the headers and the built
DLLs) isn't in the repository; the Release workflow builds it fresh for
every package. To try the template locally, build the library in all four
configurations and package it, from a Visual Studio 2026 Developer Command
Prompt at the repository root:

```bat
tools\build_release_package.bat -r all -c -z
```

`-c` copies the headers and DLLs into `templates/vs/CProcessing`, so
`templates/vs/MyGame.sln` builds. `-z` writes the zip students download
to `Releases/CProcessingTemplate.zip`.

## Any platform: CMake

### Prerequisites

- **Windows:** Visual Studio 2026 with the "Desktop development with C++"
  workload, which includes CMake. Visual Studio 2022 and a standalone CMake
  3.20+ also work.
- **macOS:** Xcode Command Line Tools (`xcode-select --install`) and CMake
  3.20+ (`brew install cmake`).
- **Linux:** a C/C++ compiler, CMake 3.20+, and the X11/Wayland/OpenGL
  development packages GLFW needs:

  ```sh
  # Debian / Ubuntu
  sudo apt install build-essential cmake ninja-build pkg-config \
      libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libxext-dev \
      libwayland-dev libxkbcommon-dev wayland-protocols libgl1-mesa-dev

  # Fedora
  sudo dnf install gcc gcc-c++ cmake ninja-build pkgconf-pkg-config \
      libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel libXext-devel \
      wayland-devel libxkbcommon-devel wayland-protocols-devel mesa-libGL-devel

  # Arch
  sudo pacman -S base-devel cmake ninja \
      libx11 libxrandr libxinerama libxcursor libxi libxext wayland libxkbcommon wayland-protocols mesa
  ```

  No audio development packages are needed. Audio libraries (PulseAudio,
  PipeWire, ALSA) are loaded when the program runs.

The first configure downloads GLFW, SoLoud and miniaudio. Each one is pinned
to an exact version and checked against a SHA-256 hash, so an internet
connection is needed the first time. See [DEPENDENCIES.md](DEPENDENCIES.md),
including how to build offline.

### Build

From the repository root:

```sh
cmake -B build                       # configure (Release by default)
cmake --build build                  # build library, examples and tests
```

On Windows add `--config Release` (or `Debug`) to the build command, because
Visual Studio generators hold several configurations at once.

Everything ends up in one folder: `build/bin`, or `build/bin/Release` with
Visual Studio generators. That folder holds the CProcessing library, one
program for each example and lesson (`Example_movement`,
`Lesson_04_input` and so on), both test programs and an `assets`
folder.

### Run the examples

CProcessing looks for assets from the **current working directory**, and
then next to the program, so the examples find their `assets` folder however
they're started. From a terminal:

```sh
cd build/bin
./Example_gamepad            # Example_gamepad.exe on Windows
```

With a Visual Studio generator, each example is a project of its own in the
CMake build's solution (`build/CProcessing.sln`), under Examples. The
repository's own `CProcessing.sln` has no examples: copy one over a
template's `main.c` to run it there.

### Run the tests

```sh
ctest --test-dir build --output-on-failure            # add -C Release on Windows
ctest --test-dir build -L tier1                       # only the windowless tests
```

Tier 2 opens a real window. On a headless Linux machine, such as a server or
a CI runner, run it under a virtual display. Mesa's software renderer is
enough:

```sh
xvfb-run -a ctest --test-dir build -L tier2 --output-on-failure
```

On Windows without a GPU, such as a virtual machine or a CI runner, use
Mesa's software renderer: copy `opengl32.dll`, `libglapi.dll` and
`libgallium_wgl.dll` from a [Mesa for Windows](https://github.com/pal1000/mesa-dist-win/releases)
release (`x64` or `x86` folder, matching the build) next to
`CProcessing_Tests_Tier2.exe`, and set `GALLIUM_DRIVER=llvmpipe`. CI runs
Tier 2 this way for both the 64-bit and 32-bit builds (see
`.github/workflows/tests.yml`).

### Options

Pass options to the configure step with `-D`, for example
`cmake -B build -DCPROCESSING_BUILD_TESTS=OFF`.

| Option | Default | Meaning |
|---|---|---|
| `CMAKE_BUILD_TYPE` | `Release` | `Debug` or `Release`, for single-configuration generators. |
| `CPROCESSING_BUILD_SHARED` | `ON` | Build a shared library (`.dll`/`.so`/`.dylib`). Set `OFF` for a static library. |
| `CPROCESSING_BUILD_EXAMPLES` | `ON`* | Build each program in `examples/`, as `Example_movement` and so on. |
| `CPROCESSING_BUILD_TESTS` | `ON`* | Build the Tier 1 and Tier 2 tests. |
| `CPROCESSING_WARNINGS_AS_ERRORS` | `OFF` | Treat warnings in CProcessing's own code as errors. CI turns this on. |

\* Only when CProcessing is the top-level project. When it's added to another
project with `add_subdirectory`, the examples and tests are off by
default.

## Using CProcessing in your own CMake project

The easiest start is the CMake starter project in
[`templates/cmake/`](templates/cmake/). Copy the folder and
follow its README. It's also on the
[Releases page](https://github.com/DigiPen-Faculty/CProcessing/releases) for
Windows, Linux and macOS, with the library already built:
`CProcessingTemplate-windows-cmake.zip`, `CProcessingTemplate-linux-x64.zip`
and `CProcessingTemplate-macos.zip`. On Windows the library is built with
Visual Studio's compiler, so a program built from the package needs it too:
Visual Studio, or CLion with its Visual Studio toolchain (not MinGW).

To add CProcessing to an existing CMake project, download it with
`FetchContent`:

```cmake
project(MyGame C CXX)   # CXX is needed because SoLoud is C++

include(FetchContent)
FetchContent_Declare(cprocessing
    URL https://github.com/DigiPen-Faculty/CProcessing/archive/refs/tags/v3.1.0.tar.gz)
FetchContent_MakeAvailable(cprocessing)

target_link_libraries(MyGame PRIVATE CProcessing::CProcessing)
```

The game also needs the CProcessing library and its `assets` folder next to
it. The starter's `CMakeLists.txt` shows how to set that up, along with the
output folder, the library search path on Linux and macOS, and a window
without a console on Windows. `#include "cprocessing.h"` then works exactly as
it does in the Visual Studio template.

CProcessing can be used from C++ as well as C: the headers are wrapped in
`extern "C"`, and CI compiles the examples and lessons as C++11 with
`-Wpedantic` (or `/permissive-` with MSVC) and runs a small C++ program
against the library (`tests/tier1/cxx`).

To build against a local copy of CProcessing instead of the download, add
`-DFETCHCONTENT_SOURCE_DIR_CPROCESSING=/path/to/CProcessing` when configuring.

## Platform notes

- **Same API everywhere.** Student code written against `cprocessing.h`
  compiles unchanged on all three platforms. `cprocessing.h` includes no OS
  headers. Code that needs Windows APIs includes `<windows.h>` itself.
  `CP_System_GetWindowHandle` returns a `void*`; cast it to `HWND` on Windows.
- **Console output.** `CP_System_ShowConsole(true)` makes `printf` output
  visible. On Windows it uses the terminal the program was started from, or
  else opens a console window, which `CP_System_ShowConsole(false)` hides
  again. On Linux and macOS, output goes to the terminal the program was
  started from, so run it from a terminal to see it. On every platform,
  showing the console also turns off output buffering, so each `printf`
  appears immediately.
- **Drawing persists between frames**, as in Processing. Every platform draws
  into the same kind of offscreen canvas, which is copied to the window each
  frame.
- **Linux: X11 and Wayland** are both supported. GLFW picks the native one
  automatically. Under Wayland, `CP_System_SetWindowPosition` has no effect,
  because the compositor places windows, and `CP_System_GetWindowHandle`
  returns `NULL`.
- **Gamepads** use GLFW's gamepad mappings on every platform: Xbox
  controllers on Windows, plus most controllers on Linux and macOS. Buttons
  follow the Xbox layout.
- **macOS: connect Xbox controllers over Bluetooth.** On a USB cable,
  macOS doesn't recognize an Xbox controller as a game controller: it speaks
  Microsoft's own protocol there, not the standard one (HID) that GLFW uses
  on macOS. Browsers and Steam include their own Xbox drivers, so a
  controller that works there can still be invisible to CProcessing on a
  cable. Over Bluetooth, macOS supports it, and so does GLFW.
- **No audio device** (a headless machine, or a VM without sound) is not an
  error. Sounds still load and "play" silently.
- **One library file.** GLFW, SoLoud and miniaudio are linked into the
  CProcessing library itself. A game needs only `CProcessing.dll`
  (`libCProcessing.so` / `libCProcessing.dylib`) next to it.
- **macOS** is tested on Apple silicon (macOS 26): drawing, sound,
  gamepads, screenshots, the examples and both test tiers. Intel Macs haven't
  been tested yet. CI builds it and runs Tier 1 only: Tier 2
  and the examples need a GPU, which GitHub's hosted macOS runners don't have.
  Please report anything that misbehaves there.

## Making a release

1. **Set the version** in three places:
   - `CP_VERSION_MAJOR/MINOR/PATCH` in
     `CProcessing/inc/cprocessing_common.h`. CMake reads
     its version from these.
   - The download tag in `templates/cmake/CMakeLists.txt`.
   - The newest section heading in `CHANGELOG.md`, with the release date
     replacing "(unreleased)".
2. **Optionally, check the packages** by running the Release workflow by hand
   (Actions > Release > Run workflow). It builds all four packages and
   checks them, without releasing anything.
3. **Push a tag** named after the version, such as `v3.0.0`. The Release
   workflow checks that the version matches everywhere and builds:
   - `CProcessingTemplate.zip` (the Visual Studio template)
   - `CProcessingTemplate-windows-cmake.zip` (the CMake starter, for CLion and
     other CMake tools, with the library built from the Visual Studio template's)
   - `CProcessingTemplate-linux-x64.zip`
   - `CProcessingTemplate-macos.zip`

   It then creates a draft GitHub Release with those files and the
   changelog section as its notes.
4. **Review the draft** on GitHub and publish it.
