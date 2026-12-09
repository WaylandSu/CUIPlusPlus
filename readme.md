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
| `CUIXX_BUILD_SVG_TOOLS` | `ON` | Build `cuixx_svg_compile` and compile `.svg` icons into `.cuivg` at build time |
| `CUIXX_BUILD_SHARED_CUI` | `OFF` | Build CUI as a shared library instead of a static one |
| `CUIXX_DISABLE_CUI_LTO` | `ON` | Disable CUI's `-flto` flags. Set to `OFF` if your toolchain supports LTO |

> Some MinGW distributions ship without the LTO plugin, so LTO is disabled by default.
> This only affects CUI's own Release flags.

## 4. CUI dependency details

CUI++ is a thin, header-only C++11 wrapper: it does not vendor CUI. Instead, the
CUI source tree is compiled from a separate checkout in the **same CMake build**,
so both libraries always use the same compiler, flags and configuration.

### CUI version

The required and tested version is **CUI 1.4.0** (release tag `v1.4.0`, released
2026-11-11). The version is declared in CUI's `CMakeLists.txt` (`project(... VERSION
1.4.0)`) and in `include/cui/cui.h` (`CUI_VERSION_MAJOR 1`,
`CUI_VERSION_MINOR 4`, `CUI_VERSION_PATCH 0`, `CUI_VERSION_STRING "1.4.0"`).
The clone commands above pin `v1.4.0`; tracking CUI's `master` also works, but
newer APIs or breaking changes there are outside the tested configuration.

CUI++ only uses CUI's public C API exposed by `include/cui/cui.h`. CUI remains a
separate MIT-licensed project; see section 16.

### Source directory layout

CUI++ expects the CUI checkout as a **sibling directory**, relative to the CUI++
repository root:

```
parent/
├── CUIPlusPlus/    # this repository (CUI++)
└── CUI/            # CUI source: CUI/CMakeLists.txt, CUI/include/cui/cui.h
```

`../CUI-master` is accepted as an alternative for an archive extracted with that
name. No CUI source files are copied into this repository, and no package manager
or network access is needed once both checkouts are on disk.

If CUI lives elsewhere, any of these overrides works (the path must contain
CUI's `CMakeLists.txt`):

- `-DCUI_SOURCE_DIR=/path/to/CUI` when invoking CMake directly
- `CUI_SOURCE_DIR=/path/to/CUI` as an environment variable
- `--cui /path/to/CUI` (`scripts/build.sh`) or
  `-CuiSource C:\path\to\CUI` (`scripts/build.ps1`)

### How the build scripts compile CUI and CUI++ together

`scripts/build.sh` and `scripts/build.ps1` implement the same sequence:

1. Verify that CMake 3.14 or newer is available.
2. Resolve the CUI directory in this order: explicit option / `CUI_SOURCE_DIR`
   environment variable / `../CUI` / `../CUI-master`. If no directory contains
   a `CMakeLists.txt`, the script stops with clone instructions instead of
   producing a confusing configure error.
3. Configure CUI++ with `-DCUI_SOURCE_DIR=<resolved absolute path>` and the
   chosen build type.
4. CUI++'s `CMakeLists.txt` forces CUI's options for a wrapper build:
   `CUI_BUILD_EXAMPLES=OFF`, `CUI_BUILD_TESTS=OFF`, `CUI_WITH_APP=ON` (window and
   event layer required by CUI++), and `CUI_BUILD_SHARED` from
   `CUIXX_BUILD_SHARED_CUI` (static by default).
5. CUI is added with `add_subdirectory(CUI_SOURCE_DIR <build>/cui EXCLUDE_FROM_ALL)`.
   The target `cui::cui` is linked into the header-only `cuiplusplus` interface
   target, and every CUI++ example and test links `cuiplusplus::cuiplusplus`;
   CMake therefore builds CUI first and links it into every executable.
6. For MinGW, `CUIXX_DISABLE_CUI_LTO` is `ON` by default: CUI enables `-flto`
   for Release, but some MinGW distributions lack the LTO plugin. Set it to
   `OFF` only when the toolchain supports LTO.
7. The scripts then build all targets and run `cuixx_smoke` (a hidden-window,
   self-quitting test), which validates the combined CUI + CUI++ build.

The build-time SVG compiler also includes `${CUI_SOURCE_DIR}/include`, and the
example helper reuses CUI's `cui_app_target()` when available for GUI subsystem
and release-size settings.

## 5. Run the examples and the smoke test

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

## 6. Use CUI++ in your own CMake project

Add CUI++ as a subdirectory and link the interface target:

```cmake
set(CUI_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/CUI" CACHE PATH "")
set(CUIXX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CUIXX_BUILD_TESTS OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party/CUIPlusPlus)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE cuiplusplus::cuiplusplus)
```

You can also install both CUI and CUI++ into a prefix and consume the package:

```sh
cmake --build build --target cui
cmake --install build --prefix /path/to/prefix
```

```cmake
find_package(cuiplusplus REQUIRED)
target_link_libraries(my_app PRIVATE cuiplusplus::cuiplusplus)
```

Because the C++ layer is header-only, you can also skip `add_subdirectory(CUIPlusPlus)` and
link CUI yourself:

```cmake
target_include_directories(my_app PRIVATE path/to/CUIPlusPlus/include)
target_link_libraries(my_app PRIVATE cui::cui)
```

## 7. Example: studio.cpp

`examples/studio.cpp` is a C++ port of CUI's `examples/studio.c`: an engine-editor style
Dock workspace with a toolbar, scene tree, assets, custom-painted viewport, searchable log
and property inspector. It demonstrates both styles working together in one frame.

## 8. Usage 1: retained widget tree (recommended)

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

## 9. Usage 2: immediate callbacks (porting legacy code)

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

## 10. Core concept mapping

| CUI (C) | CUI++ (C++) |
|---|---|
| `cui_app` / `cui_app_run` | `App` |
| root `cui_column(ui, .width=CUI_FILL, .height=CUI_FILL)` | `Window` (root container that fills the native window by default) |
| `cui_ctx*` / per-frame `ui` | `Frame` (`app.onFrame([](Frame& f){})`) |
| named-argument macro `cui_button(ui, ...)` (unavailable in C++) | `Button` object / `f.button(...)` |
| `cui_column(ui, ...){ ... }` | `Column` container / `BoxScope` |
| external variables for `clicks`, `on` | widget-owned state + lambda callbacks |
| `cui_button_ex` and other `*_ex` functions | called internally by the framework; not exposed to users |

## 11. Extension guide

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

## 12. Framework services

The service layer added for P0/P1 keeps the lightweight, header-only design. Most pieces
are already included by `cui++.hpp`; `binding.hpp` and `theme_sheet.hpp` remain opt-in.

- **Focus and accessibility** (`focus.hpp`, included by `app.hpp`): `Widget::setFocusable()`,
  `accessibleName()` / `accessibleRole()`, `onFocus()`, and `FocusManager` for traversal,
  current focus and change callbacks. CUI still owns the visual focus ring and keyboard
  handling; the C++ layer adds retained-tree semantics and screen-reader metadata.
- **UI-thread dispatch**: `App::dispatch(fn)` is thread-safe; callbacks are drained before
  the retained tree each frame, so worker threads can safely update widgets and properties.
- **Tree services**: `Container::find<T>(id)`, `findById()`, `remove()`, `removeById()` and
  `reparent()` walk the whole subtree, so references survive normal tree edits.
- **Layout**: `Flex`, `Grid` and `Stack` join `Column` / `Row` / `Box` / `Card` / `ScrollView`.
  `BoxStyle` exposes `min/maxWidth`, `min/maxHeight`, `columns`, `minColumnWidth`,
  `direction()` and `wrap()` — CUI does the measuring, so there is no extra layout engine.
- **Collection binding** (`binding.hpp`): `ObservableVector<T>` notifies on mutations;
  `BindingGroup::bindItems()` synchronizes items to `Select`, `Segmented`, `RadioGroup` and
  `ToggleGroup`. Pair it with `bindIndex()` for a separate selection `Property<int>`.
- **Theme stylesheet** (`theme_sheet.hpp`): parse INI (`key = value`) or a flat JSON object,
  save/load from disk, and apply to a live `ThemeStyle` with `applyThemeSheet(frame, sheet)`.
  Colors use `#RRGGBB` or `#RRGGBBAA`. `ThemeSheet::capture(style)` snapshots current values.
- **Packaging and CI**: `cmake --install` exports `cuiplusplus::cuiplusplus` and a
  `cuiplusplusConfig.cmake`; the GitHub Actions workflow builds with GCC, Clang and MSVC.

See `examples/framework_showcase.cpp` and `tests/framework_test.cpp` for complete usage.

## 13. P2 framework services

The P2 layer adds three more opt-in headers. None of them is pulled in by `cui++.hpp`,
so applications that do not use them pay nothing.

- **Internationalization** (`i18n.hpp`): `Catalog` parses INI or flat JSON message files;
  `I18n` provides locale fallback chains (`zh_CN` -> `zh` -> fallback), CLDR-style plural
  selection for major languages, `{0}` / `{n}` interpolation, locale-aware number and date
  formatting without `<locale>`, and RTL hooks (`isRtl()`, `textDirection()`,
  `mirror(Align/Justify/TextAlign)`). `I18n::strings()` feeds CUI's date controls.
- **Settings** (`settings.hpp`): `Settings` stores typed values under dot-separated keys,
  offers `scope("window.main")` views, INI/JSON serialization with format inferred from the
  file extension, and schema migration via `setVersion()` / `migrate(target, fn)` /
  `migrateKey(old, new)`.
- **Undo/redo** (`undo.hpp`): `UndoCommand`, `ValueCommand<T>`, `PropertyCommand<T>` and
  `LambdaCommand` feed an `UndoStack` with merge keys, a size limit, labels and change
  callbacks. `UndoStack::track(property, key)` records property edits automatically;
  consecutive edits collapse into one step. `beginTransaction()` groups several commands,
  and `FormUndo` attaches FormModel fields by name.

Typical use:

```cpp
#include <cui++/i18n.hpp>
#include <cui++/settings.hpp>
#include <cui++/undo.hpp>

cuiplus::I18n i18n("zh_CN");
i18n.add("zh_CN", "greeting", "你好, {0}");
app.setStrings(i18n.strings());

cuiplus::Settings settings;
settings.set("profile.name", std::string("Ada"))
        .set("view.items", 1);

cuiplus::Property<std::string> name("Ada");
cuiplus::UndoStack history;
cuiplus::Connection tracked = history.track(name, "profile.name");
name.set("Bob");
history.undo();   // back to "Ada"
```

See `examples/framework_p2_showcase.cpp` and `tests/framework_p2_test.cpp`.

## 14. SVG images

Two opt-in headers add SVG support without pulling an XML parser into applications that
do not need it. Neither is included by `cui++.hpp`.

- **`svg.hpp`** — a small built-in SVG reader for text files or in-memory strings. It
  handles `<rect>`, `<circle>`, `<ellipse>`, `<line>`, `<polyline>`, `<polygon>` and
  `<path>`, plus `transform`, `viewBox`, linear/radial gradients, fill rules and
  stroke attributes. `Svg` is a retained `Widget`; it parses once and caches one
  RGBA texture per raster size. `Svg::rasterize()` also works without a window
  (useful in tests and offline tools).
- **`svg_binary.hpp`** — a separate, parser-free runtime for `.cuivg` files. Paths and
  transforms are flattened at build time by `tools/svg_compile.cpp`; the runtime only
  reads typed records and rasterizes them. The `CUIVG2` format uses a 40-byte header
  and signed 16-bit fixed-point coordinates (`value = raw / 2^coordScale`), which are
  smaller in code size and free of NaN cases compared with fp16. Rasterization happens
  on demand, so the same asset can be redrawn at any resolution for HiDPI / 4K screens.

The compiler is built as `cuixx_svg_compile` and can be invoked directly:

```sh
cuixx_svg_compile input.svg output.cuivg [--quality 3]
```

CMake compiles every file in `assets/icons/*.svg` into `.cuivg` automatically when
`CUIXX_BUILD_SVG_TOOLS` is `ON` (the default). In a stripped Release build, the text
SVG path adds about 187 KB of machine code and the binary path about 103 KB; the icon
assets themselves shrink from 7,854 B to 3,768 B.

Typical use:

```cpp
#include <cui++/svg.hpp>          // text SVG
#include <cui++/svg_binary.hpp>   // compiled .cuivg (no XML/path parser)

// Inline text SVG, parsed once, rasterized at 192x192, drawn at 96x96.
root.adopt(Svg::fromMemory(
    "<svg viewBox='0 0 64 64'><circle cx='32' cy='32' r='24' fill='#4f8cff'/></svg>",
    SvgOptions().rasterSize(192, 192)
                .width(Size::px(96)).height(Size::px(96))));

// Precompiled icon, re-rasterized at 384x384 for a high-DPI display.
root.adopt(std::unique_ptr<BinSvg>(new BinSvg(
    "assets/icons/gradient-card.cuivg",
    BinSvgOptions().rasterSize(384, 384)
                   .width(Size::px(96)).height(Size::px(96)))));
```

See `examples/svg.cpp`, `examples/svg_binary.cpp`, `examples/svg_showcase.cpp` and the
corresponding `tests/svg*_test.cpp`.

## 15. Observable properties, binding and forms

`binding.hpp` is opt-in and keeps view models independent of widget pointers.

- **`Property<T>`** — a typed observable value with change notifications, equal-value
  filtering and a re-entrancy-safe notification queue. `Connection` stops listening.
- **`Binding<T>` / `BindingGroup`** — one-way and two-way binding between properties
  and widgets, with text, value, bool, float and index adapters.
- **`FormModel`** — named fields with `required()`, `minLength()`, `maxLength()`,
  `email()` and `inRange()` validators, dirty tracking, `reset()` and `submit()`.
  Validation messages flow back into ordinary properties, so labels can display them.
- **`ObservableVector<T>`** — a notifying list; `BindingGroup::bindItems()` syncs it to
  `Select`, `Segmented`, `RadioGroup` and `ToggleGroup`.

Typical use:

```cpp
#include <cui++/binding.hpp>

Property<std::string> name("Ada");
FormModel form;
form.add("name", name, required(), minLength(2));

TextInput& input = root.add<TextInput>("Your name");
BindingGroup bindings;
bindings.bindText(name, input);   // two-way: edits update `name`

if (form.submit()) { /* ... */ }
```

See `examples/binding.cpp`, `examples/binding_showcase.cpp` and
`tests/binding_test.cpp`.

## 16. License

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
