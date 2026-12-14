# CProcessing starter project (CMake)

A starting point for a CProcessing game on Windows, Linux or macOS, built
with CMake. On Windows with Visual Studio, most students use the Visual
Studio template instead (`CProcessingTemplate.zip` on the
[Releases page](https://github.com/DigiPen-Faculty/CProcessing/releases)).

## What's here

| File | What it is |
|---|---|
| `main.c` | Your game. Every `.c` and `.cpp` file in this folder is built into it, except `gamestate_template.c`. |
| `gamestate_template.c` and `.h` | A blank game state to copy and rename, for a game with a menu, levels and so on. It is built once you rename the copy. See Project 6, "A game in many files", in the documentation. |
| `assets/` | Images, sounds and fonts. Each build copies it next to the game. `assets/icon.png` is the window's icon (see `CP_System_SetWindowIcon` in `main.c`). |
| `icon.ico` and `MyGame.rc` | The game's icon on Windows: in Explorer, the taskbar and the title bar. Replace `icon.ico` with your own. See "Giving your game an icon" in the documentation. |
| `CMakeLists.txt` | The build. Change `MyGame` in `project(MyGame C)` to rename the game. |
| `CProcessing/` | The CProcessing library, already built. Only in the release packages. |
| `examples/` | Small complete programs to read, run and copy from. Only in the release packages. |

## What you need

- **Linux:** a C compiler and CMake, for example
  `sudo apt install build-essential cmake` on Debian or Ubuntu.
- **macOS:** the Xcode Command Line Tools (`xcode-select --install`) and
  CMake (`brew install cmake`).
- **Windows:** Visual Studio 2026 with the "Desktop development with C++"
  workload, which includes CMake.

Without the `CProcessing/` folder, the first build downloads CProcessing and
builds it from source. That needs an internet connection and, on Linux, the
extra packages listed in
[BUILDING.md](https://github.com/DigiPen-Faculty/CProcessing/blob/main/BUILDING.md).

## Build and run

On macOS, first remove the mark macOS puts on downloaded files, from this
folder. Without it, macOS blocks the library with "Apple could not verify
'libCProcessing.dylib' is free of malware", because the library isn't
signed by Apple:

```sh
xattr -dr com.apple.quarantine .
```

Then, from this folder, on any system:

```sh
cmake -B build
cmake --build build && ./build/bin/MyGame
```

The first line sets up the build, once. The second builds the game and runs
it. After editing `main.c`, run the second line again. The `&&` runs the
game only if the build worked: when it fails, the game from the last build
that worked is still in `build/bin`, and running it would look as if your
change did nothing. Read the errors, fix them, and build again.

On Windows the game is `build\bin\MyGame.exe`. Windows PowerShell 5.1
doesn't have `&&`: run `cmake --build build`, and run the game only if the
build ends without errors.

CProcessing looks for assets from the current folder, and then next to the
game, so the `assets` folder in `build/bin` is found however the game is
started, from this folder, from `build/bin`, or by double-clicking it.

## Writing the game in C++

CProcessing works from C++ too. Rename `main.c` to `main.cpp` and build
again: every `.c` and `.cpp` file in this folder is part of the game, each
built by its extension, and C++ is turned on when there's a `.cpp` file.
On Linux that needs a C++ compiler too (`build-essential` includes one).

One difference to know: C++ won't turn a number into a named value, such as
a key, by itself. `CP_Input_KeyDown(CP_KEY_A + i)` needs a cast in C++:
`CP_Input_KeyDown((CP_KEY)(CP_KEY_A + i))`. The same goes for `malloc`, whose
result needs a cast: `(CP_Color*)malloc(...)`.

## Seeing `printf` output

- **Linux and macOS:** run the game from a terminal, as above.
- **Windows:** call `CP_System_ShowConsole(true);` (it's in `main.c`,
  commented out) to open a console window. In CLion, the output also goes to
  its Run window.

## Visual Studio Code

Open this folder in VS Code and install the recommended C/C++ and CMake
Tools extensions when asked. Pick a compiler ("kit") when CMake Tools asks.
Then use **Build** and **Debug** in the status bar. The debugger starts the
game in `build/bin`, so assets load.

## CLion

Open this folder in CLion (File > Open) and let it load the CMake project.
Then choose `MyGame` in the run configurations at the top, and Run or Debug.
CProcessing finds the assets in `build/bin` (CLion's own build folder is
`cmake-build-debug`, with the same `bin` inside), whatever working directory
the run configuration uses.

On Windows, CLion starts with the MinGW toolchain, but the prebuilt
CProcessing library is built with Visual Studio's compiler. Add a Visual
Studio toolchain (Settings > Build, Execution, Deployment > Toolchains, the
`+`, Visual Studio, architecture `amd64`), move it to the top, and choose it
in the CMake profile (Settings > Build, Execution, Deployment > CMake). The
configure step stops with a message about this if the toolchain is wrong.
Visual Studio needs to be installed, with the "Desktop development with C++"
workload.

To write the game in C++ in CLion, rename `main.c` to `main.cpp` (see above).
To choose the C++ standard, add `CXX_STANDARD 20` to the
`set_target_properties` line that sets `C_STANDARD` in `CMakeLists.txt`.

## macOS

CProcessing is tested on Apple silicon Macs (macOS 26). Intel Macs haven't
been tested yet. Please
[report anything that doesn't work](https://github.com/DigiPen-Faculty/CProcessing/issues).

### Gamepads

Connect an Xbox controller over **Bluetooth**. On a USB cable, macOS doesn't
recognize it as a game controller, so CProcessing can't see it, even if a
gamepad test website can (browsers include their own Xbox driver).

### "Apple could not verify libCProcessing.dylib is free of malware"

macOS may refuse to open `libCProcessing.dylib` from a downloaded package,
with a message like "Apple could not verify 'libCProcessing.dylib' is free
of malware that may harm your Mac or compromise your privacy" (older macOS
versions say it "cannot be opened because the developer cannot be
verified"). The library isn't signed by Apple, so macOS blocks it because it
came from the internet. If you skipped the first step in "Build and run",
remove the download quarantine from this folder and build again:

```sh
xattr -dr com.apple.quarantine .
```
