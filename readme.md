# CUI++

A lightweight framework that wraps the [CUI](https://github.com/) immediate-mode UI library in **pure C++11 / OOP**.
The goal is to let C++ programmers build CUI interfaces with objects, inheritance and lambda callbacks,
instead of dealing directly with `cui_ctx*`, `*_ex(opts)` and screens full of global state variables.

- **No Qt dependency**: only the C++ standard library; builds with MSVC / MinGW / GCC / Clang.
- **Mostly header-only**: `include/cui++/` is a header-only C++ layer; CUI itself is built as a regular static library.
- **Two styles**: retained widget tree (recommended) + immediate callbacks (easy porting of legacy CUI code), and they can be mixed.
- **Builds offline**: by default it uses the workspace copy at `../CUI-Workspace/CUI-master`; no administrator rights required.

> Chinese version: [readme-zh.md](readme-zh.md)

> **Current status (2026-11-27)**: the retained tree and immediate callbacks can be mixed within
> one frame; `examples/studio.cpp` is a complete port of `studio.c`; the `Window` root container
> fills the native window by default, with a regression assertion in the smoke test. Full builds,
> smoke tests and strict C++11 checks pass, and GUI screenshots match the C version.

---

## 1. Building

This machine already has a portable w64devkit (GCC 16.2) and CMake (no admin rights needed):

```bash
export PATH="/c/Users/suwei/AppData/Local/cui-toolchain/w64devkit/bin:$PATH"
cd C:/Users/suwei/Desktop/CUI++

cmake -S . -B build-out -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build-out -j8

# run the examples
./build-out/cuixx_hello.exe
./build-out/cuixx_immediate.exe

# automated smoke test (hidden window, no display interaction)
./build-out/cuixx_smoke.exe
```

If the CUI source tree is not in the default location, specify it explicitly:

```bash
cmake -S . -B build-out -DCUI_SOURCE_DIR=/path/to/CUI-master
```

> Note: this w64devkit ships without the LTO plugin, so CMake enables
> `CUIXX_DISABLE_CUI_LTO=ON` by default to turn off CUI's `-flto` flag. With MSVC/MinGW
> toolchains that have full LTO support, add `-DCUIXX_DISABLE_CUI_LTO=OFF`.

Current verification results:

- `cmake --build build-out -j8`: all example and test targets build successfully;
- `./build-out/cuixx_smoke.exe`: `SMOKE PASS: frames=3 clicks=1 backend=win32`;
- `c++ -std=c++11 -pedantic-errors -Wall -Wextra -fsyntax-only`: zero warnings;
- live screenshots of `cuixx_studio.exe` / `cuixx_chrome.exe` match the C version's layout.

## 2. Example: studio.cpp

`examples/studio.cpp` is a C++ port of CUI's `examples/studio.c`: an engine-editor style Dock
workspace with a toolbar, scene tree, assets, custom-painted viewport, searchable log and
property inspector. It demonstrates both styles working together in one frame.

## 3. Usage 1: retained widget tree (recommended)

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

- All widget state (click counts, toggle values, input buffers) lives inside the widget object;
  no global variables needed.
- `Container::add<T>(args...)` constructs a widget on the heap and owns it, returning `T&` for
  convenient chaining.
- `onClick` / `onChange` accept lambdas / `std::function`, the standard C++ callback style.
- `BoxScope` / `ScrollScope` use RAII to pair `begin`/`end`, so neither can be forgotten.
- The `Window` root container defaults to `width(Size::fill()).height(Size::fill())` and fills
  the native window. Keep fill when supplying a custom `Window` style, otherwise `Size::fill()`
  children such as Dockspace get zero size and render blank; `tests/smoke.cpp` has a regression
  assertion for this.

## 4. Usage 2: immediate callbacks (porting legacy code)

```cpp
App app(AppConfig().title("Immediate").size(480, 360));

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
`toast`, …) as well as input queries (`shortcut` / `keyDown` / `mousePos`). The two styles can
be mixed; the per-frame order is:

1. `onPreFrame` (optional): immediate code updates state first so retained widgets see the new
   value **in the same frame**;
2. the retained widget tree: `window().paint(frame)`;
3. `onFrame` (optional): immediate code paints after the tree, or reads back state written by
   widgets this frame.

`examples/studio.cpp` demonstrates this mix: toolbar toggle state is synchronized in
`onPreFrame`, while viewport clicks and layout reset are handled in `onFrame`. When pumping
frames manually without `App`, `Context::paint()` offers the same `onPreFrame()` / `onFrame()`
hooks.

## 5. Core concept mapping

| CUI (C) | CUI++ (C++) |
|---|---|
| `cui_app` / `cui_app_run` | `App` |
| root `cui_column(ui, .width=CUI_FILL, .height=CUI_FILL)` | `Window` (root container that fills the native window by default) |
| `cui_ctx*` / per-frame `ui` | `Frame` (`app.onFrame([](Frame& f){})`) |
| named-argument macro `cui_button(ui, ...)` (unavailable in C++) | `Button` object / `f.button(...)` |
| `cui_column(ui, ...){ ... }` | `Column` container / `BoxScope` |
| external variables for `clicks`, `on` | widget-owned state + lambda callbacks |
| `cui_button_ex` and other `*_ex` functions | called internally by the framework; not exposed to users |

## 6. Extension guide

The framework is layered, so adding a wrapper is straightforward:

1. **New leaf widget**: derive from `Widget` in `widgets.hpp`, implement `paint(Frame&)`, call the
   corresponding `Frame` method or `cui_*_ex` internally, hold state and expose `onChange`.
2. **New container**: derive from `Container` in `layout.hpp`, and wrap `paintChildren(f)` with
   `BoxScope` (or another RAII scope) in `paint`.
3. **New `Frame` method**: add a strongly typed wrapper in `frame.hpp`, converting C++ enums to
   C enums (conversion helpers live in the `detail` namespace of `types.hpp`).
4. **Themes / colors**: prefer semantic tokens such as `Color::accent()` so light and dark themes
   are followed automatically.

When adding a new kind of wrapper, consider adding the corresponding widget to
`tests/smoke.cpp` to verify the closed loop.
