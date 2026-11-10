# Catan (IS project)

C++20, CMake. Three projects: `CatanLogic` (static library), `CatanUI` (executable), `CatanTests` (GoogleTest + GoogleMock).
Dependencies: `CatanUI -> CatanLogic <- CatanTests`.

## Layout

```
CatanLogic/include/api/   public API: interfaces, enums, simple structs, GameFactory  (UI sees only this)
CatanLogic/src/           concrete classes: Game, Board, Player, Bank, ...           (tests see this too)
CatanUI/src/              UI code
CatanTests/               tests, one file per class (e.g. GameTests.cpp)
CatanTests/mocks/         MockDice, MockGameObserver, ...
```

New `.cpp`/`.h` files are picked up automatically (no need to edit `CMakeLists.txt`); just re-run CMake (it does so on its own on the next build).

## Getting started

Nothing to install by hand besides the IDE. GoogleTest is downloaded on the first CMake run (needs internet once).

### Visual Studio 2026 (Windows)

1. In the Visual Studio Installer, make sure **Desktop development with C++** is installed (it includes *C++ CMake tools for Windows*).
2. **File > Open > Folder...** and pick the repo folder. Do **not** look for a `.sln`; there is none, Visual Studio reads `CMakePresets.json` directly.
3. In the toolbar, pick the configuration **Windows x64 Debug (MSVC)**.
4. Startup item: `CatanUI.exe`. Tests: **Test > Test Explorer**.

### CLion (Windows/Linux/macOS)

1. **File > Open** and pick the repo folder.
2. CLion loads the presets as CMake profiles. Enable `linux-debug` (Linux/macOS) or `x64-debug` (Windows with the Visual Studio toolchain).
3. Run configurations `CatanUI` and `CatanTests` appear automatically. You can also run single tests from the gutter icons.

On Linux you need a compiler: `sudo dnf install gcc-c++ gdb` (Fedora) or `sudo apt install g++ gdb` (Ubuntu).

### Command line

```
cmake --preset linux-debug          # or x64-debug in a "Developer PowerShell for VS"
cmake --build --preset linux-debug
ctest --preset linux-debug
```

## Rules for the repo

- Build output goes to `out/` and is never committed. Same for `.idea/`, `.vs/` and `CMakeUserPresets.json`.
- Code style: `.clang-format` (both IDEs format with it) and `.editorconfig` (UTF-8, 4 spaces).
- Files must be UTF-8. Visual Studio follows `.editorconfig`, so this happens automatically.
- `CatanUI` must include only `api/...` headers. Including something from `CatanLogic/src` will not compile, by design.
