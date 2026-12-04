# CUI++

A lightweight framework that wraps the [CUI](https://github.com/yappologistic/CUI)
immediate-mode UI library in **pure C++11 / OOP**. The goal is to let C++ programmers
build CUI interfaces with objects, inheritance and lambda callbacks, instead of dealing
directly with `cui_ctx*`, `*_ex(opts)` and screens full of global state variables.

- **No Qt dependency**: only the C++ standard library; builds with MSVC, MinGW, GCC or Clang.
- **Mostly header-only**: `include/cui++/` is a header-only C++ layer; CUI itself is built
  as a regular static library.
- **Two styles**: a retained widget tree (recommended) and immediate callbacks (useful when
  porting existing C code). They can be mixed in the same frame.
- **No package manager**: CUI is the only external source tree. Once both repositories are
  on disk, the build is offline and does not need administrator rights.

> Chinese version: [readme-zh.md](readme-zh.md)

> **Status**: the retained tree and immediate callbacks can be mixed within one frame.
> `examples/studio.cpp` is a complete port of CUI's `studio.c`; `tests/smoke.cpp` covers
> widget state, layout and input round-trips with a hidden window.

---

## 1. Requirements

| Platform | What you need |
|---|---|
| Windows | Visual Studio 2019+ with "Desktop development with C++", or MinGW-w64; CMake 3.14+ |
| macOS | Xcode Command Line Tools (`xcode-select --install`); CMake 3.14+ |
| Linux | A C/C++ toolchain (`build-essential`), CMake 3.14+, and the X11 development headers (`libx11-dev` on Debian/Ubuntu) |

CUI++ uses C++11; CUI uses C99. CUI 1.4.0 is the version this repository is tested with.

## 2. Get the sources

CUI++ does not vendor CUI. Clone both repositories next to each other:

```text
workspace/
├── CUIPlusPlus/
└── CUI/
```

```sh
git clone https://github.com/WaylandSu/CUIPlusPlus.git
git clone --branch v1.4.0 --depth 1 https://github.com/yappologistic/CUI.git CUI
cd CUIPlusPlus
```

Omit `--branch v1.4.0` if you want to track CUI's `master` branch instead.

By default CUI++ looks for the CUI checkout at `../CUI` (or `../CUI-master`). If CUI lives
somewhere else, pass its path with `-DCUI_SOURCE_DIR=...`, set the `CUI_SOURCE_DIR`
environment variable, or use the `--cui` / `-CuiSource` script option.

## 3. Build

### Quick path: build scripts

The scripts configure a Release build, build all targets, and run the smoke test. They
accept either layout above without extra arguments.

Windows (PowerShell):

```powershell
.\scripts\build.ps1
```

Linux / macOS:

```sh
./scripts/build.sh
```

If the PowerShell execution policy blocks local scripts:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

Common options:

| PowerShell | Shell | Meaning |
|---|---|---|
| `-CuiSource PATH` | `--cui PATH` | CUI source tree |
| `-BuildDir DIR` | `--build-dir DIR` | Build directory (default `build`) |
| `-Configuration NAME` | `--config NAME` | `Debug`, `Release`, `RelWithDebInfo`, `MinSizeRel` |
| `-Clean` | `--clean` | Remove the build directory first |
| `-NoExamples` | `--no-examples` | Skip the example programs |
| `-NoTests` | `--no-tests` | Skip building and running the smoke test |

Examples:

```powershell
.\scripts\build.ps1 -CuiSource ..\CUI -Clean
.\scripts\build.ps1 -BuildDir build-debug -Configuration Debug
```

```sh
./scripts/build.sh --cui ../CUI --clean
./scripts/build.sh --build-dir build-debug --config Debug
```

### Manual CMake

Windows with Visual Studio (multi-config):

```powershell
cmake -S . -B build -DCUI_SOURCE_DIR=..\CUI
cmake --build build --config Release
```

Windows with MinGW or another single-config generator:

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCUI_SOURCE_DIR=..\CUI
cmake --build build
```

Linux / macOS:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCUI_SOURCE_DIR=../CUI
cmake --build build --parallel
```

CMake options:

| Option | Default | Meaning |
|---|---|---|
| `CUI_SOURCE_DIR` | auto-detected | Path to the CUI checkout (contains `CMakeLists.txt`) |
| `CUIXX_BUILD_EXAMPLES` | `ON` | Build the example programs |
| `CUIXX_BUILD_TESTS` | `ON` | Build the `cuixx_smoke` test |
| `CUIXX_BUILD_SHARED_CUI` | `OFF` | Build CUI as a shared library instead of a static one |
| `CUIXX_DISABLE_CUI_LTO` | `ON` | Disable CUI's `-flto` flags. Set to `OFF` if your toolchain supports LTO |

> Some MinGW distributions ship without the LTO plugin, so LTO is disabled by default.
> This only affects CUI's own Release flags.

## 4. Run the examples and the smoke test

Executable locations depend on the generator:

```sh
# Linux / macOS, or Windows with MinGW/Ninja (single-config)
./build/cuixx_hello
./build/cuixx_immediate

# Windows with Visual Studio (multi-config)
.\build\Release\cuixx_hello.exe
.\build\Release\cuixx_immediate.exe
```

The smoke test opens a hidden window, pumps a few frames and exits:

```sh
./build/cuixx_smoke
```

A successful run prints a line beginning with `SMOKE PASS:` followed by the frame count,
click count and platform backend. The exact values vary by platform.

Other examples in `examples/` cover text, buttons, inputs, menus, dialogs, tables, charts,
docking, canvas drawing and more; each one has a `cuixx_*` target.

## 5. Use CUI++ in your own CMake project

Add CUI++ as a subdirectory and link the interface target:

```cmake
set(CUI_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/CUI" CACHE PATH "")
set(CUIXX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CUIXX_BUILD_TESTS OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party/CUIPlusPlus)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE cuiplusplus::cuiplusplus)
```

Because the C++ layer is header-only, you can also skip `add_subdirectory(CUIPlusPlus)` and
link CUI yourself:

```cmake
target_include_directories(my_app PRIVATE path/to/CUIPlusPlus/include)
target_link_libraries(my_app PRIVATE cui::cui)
```

## 6. Example: studio.cpp

`examples/studio.cpp` is a C++ port of CUI's `examples/studio.c`: an engine-editor style
Dock workspace with a toolbar, scene tree, assets, custom-painted viewport, searchable log
and property inspector. It demonstrates both styles working together in one frame.

## 7. Usage 1: retained widget tree (recommended)

```cpp
#include <cui++/cui++.hpp>
using namespace cuiplus;

int main() {
    App app(AppConfig().title("Hello").size(560, 520).accent(Accent::Blue));

    Column& root = app.window().add<Column>(
        BoxStyle().pad(28).gap(14).width(Size::fill()));

    root.add<Heading>("Hello, CUI++", 1);
    Label& status = root.add<Label>("clicks: 0");

    root.add<Button>("Click me", ButtonStyle::Primary)
        .onClick([&](Button& b) {
            status.setText("clicks: " + std::to_string(b.clicks()));
        });

    root.add<Toggle>("Notifications", true)
        .onChange([](Toggle&, bool on) { /* ... */ });

    return app.run();
}
```

Key points:

- All widget state (click counts, toggle values, input buffers) lives inside the widget
  object; no global variables are needed.
- `Container::add<T>(args...)` constructs a widget on the heap and owns it, returning `T&`
  for convenient chaining.
- `onClick` / `onChange` accept lambdas or `std::function`, the standard C++ callback style.
- `BoxScope` / `ScrollScope` use RAII to pair `begin`/`end`, so neither can be forgotten.
- The `Window` root container defaults to `width(Size::fill()).height(Size::fill())` and
  fills the native window. Keep fill when supplying a custom `Window` style, otherwise
  `Size::fill()` children such as `Dockspace` get zero size and render blank;
  `tests/smoke.cpp` has a regression assertion for this.

## 8. Usage 2: immediate callbacks (porting legacy code)

```cpp
App app(AppConfig().title("Immediate").size(480, 360));

bool on = false;
int clicks = 0;
app.onFrame([&](Frame& f) {
    f.heading("Immediate-mode", 1);
    if (f.button("Click", ButtonStyle::Primary)) ++clicks;
    f.textf("Clicked %d", clicks);
    f.toggle("On", on);
});
return app.run();
```

`Frame` provides strongly typed methods (`button(CUI++ enum)`, `toggle`, `slider`, `input`,
`toast`, ...) as well as input queries (`shortcut` / `keyDown` / `mousePos`). The two styles
can be mixed; the per-frame order is:

1. `onPreFrame` (optional): immediate code updates state first so retained widgets see the
   new value **in the same frame**;
2. the retained widget tree: `window().paint(frame)`;
3. `onFrame` (optional): immediate code paints after the tree, or reads back state written
   by widgets this frame.

`examples/studio.cpp` demonstrates this mix: toolbar toggle state is synchronized in
`onPreFrame`, while viewport clicks and layout reset are handled in `onFrame`. When pumping
frames manually without `App`, `Context::paint()` offers the same `onPreFrame()` /
`onFrame()` hooks.

## 9. Core concept mapping

| CUI (C) | CUI++ (C++) |
|---|---|
| `cui_app` / `cui_app_run` | `App` |
| root `cui_column(ui, .width=CUI_FILL, .height=CUI_FILL)` | `Window` (root container that fills the native window by default) |
| `cui_ctx*` / per-frame `ui` | `Frame` (`app.onFrame([](Frame& f){})`) |
| named-argument macro `cui_button(ui, ...)` (unavailable in C++) | `Button` object / `f.button(...)` |
| `cui_column(ui, ...){ ... }` | `Column` container / `BoxScope` |
| external variables for `clicks`, `on` | widget-owned state + lambda callbacks |
| `cui_button_ex` and other `*_ex` functions | called internally by the framework; not exposed to users |

## 10. Extension guide

The framework is layered, so adding a wrapper is straightforward:

1. **New leaf widget**: derive from `Widget` in `widgets.hpp`, implement `paint(Frame&)`, call
   the corresponding `Frame` method or `cui_*_ex` internally, hold state and expose
   `onChange`.
2. **New container**: derive from `Container` in `layout.hpp`, and wrap `paintChildren(f)`
   with `BoxScope` (or another RAII scope) in `paint`.
3. **New `Frame` method**: add a strongly typed wrapper in `frame.hpp`, converting C++ enums
   to C enums (conversion helpers live in the `detail` namespace of `types.hpp`).
4. **Themes / colors**: prefer semantic tokens such as `Color::accent()` so light and dark
   themes are followed automatically.

When adding a new kind of wrapper, consider adding the corresponding widget to
`tests/smoke.cpp` to verify the closed loop.

---

## 11. License

CUI++ is licensed under the **Apache License, Version 2.0**.

Copyright 2026 WaylandSu

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.

The full license text is in [LICENSE](LICENSE).

The underlying [CUI](https://github.com/yappologistic/CUI) library is a separate
project under the MIT License (Copyright (c) 2026 The CUI authors). It is not
relicensed by this project; see CUI's own `LICENSE` file for its terms.
