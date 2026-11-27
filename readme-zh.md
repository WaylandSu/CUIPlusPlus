# CUI++

用 **纯 C++11 / OOP** 封装 [CUI](https://github.com/) immediate-mode UI 库的轻量框架。
目标是让 C++ 程序员用对象、继承和 lambda 回调就能写 CUI 界面，而不用直接面对 C 的
`cui_ctx*`、`*_ex(opts)` 和满屏的全局状态变量。

- **零 Qt 依赖**：只用 C++ 标准库；MSVC / MinGW / GCC / Clang 均可编译。
- **头文件为主**：`include/cui++/` 是 header-only 的 C++ 层；CUI 本体作为普通静态库编译。
- **两种风格**：retained 控件树（推荐）+ immediate 回调（便于移植旧 CUI 代码），可混用。
- **可离线构建**：默认引用工作区里的 `../CUI-Workspace/CUI-master` 源码，无需管理员权限。

> 英文版：[readme.md](readme.md)

> **当前状态（2026-11-27）**：retained 控件树与 immediate 回调可逐帧混用；
> `examples/studio.cpp` 完成了 `studio.c` 的完整移植；`Window` 根容器默认填满
> 原生窗口，冒烟测试包含对应的尺寸回归断言。全量构建、冒烟测试与严格 C++11
> 检查均通过，GUI 截图与 C 版一致。

---

## 1. 构建

本机已备好免安装的 w64devkit（GCC 16.2）与 CMake（无需管理员权限）：

```bash
export PATH="/c/Users/suwei/AppData/Local/cui-toolchain/w64devkit/bin:$PATH"
cd C:/Users/suwei/Desktop/CUI++

cmake -S . -B build-out -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build-out -j8

# 运行示例
./build-out/cuixx_hello.exe
./build-out/cuixx_immediate.exe

# 自动化冒烟测试（隐藏窗口，无显示器交互）
./build-out/cuixx_smoke.exe
```

CUI 源码不在默认位置时，显式指定：

```bash
cmake -S . -B build-out -DCUI_SOURCE_DIR=/path/to/CUI-master
```

> 备注：本机的 w64devkit 未带 LTO 插件，CMake 默认开启了
> `CUIXX_DISABLE_CUI_LTO=ON` 来关闭 CUI 的 `-flto` 标志。用带完整 LTO 的
> MSVC/MinGW 时可加 `-DCUIXX_DISABLE_CUI_LTO=OFF`。

当前验证结果：

- `cmake --build build-out -j8`：全部示例与测试目标构建通过；
- `./build-out/cuixx_smoke.exe`：`SMOKE PASS: frames=3 clicks=1 backend=win32`；
- `c++ -std=c++11 -pedantic-errors -Wall -Wextra -fsyntax-only`：零警告；
- `cuixx_studio.exe` / `cuixx_chrome.exe` 实机截图与 C 版布局一致。

## 2. 示例：studio.cpp

`examples/studio.cpp` 是 CUI 官方 `examples/studio.c` 的 C++ 版：包含工具栏、场景树、
资源面板、自绘视口、可搜索日志与属性面板的引擎编辑器式 Dock 工作区，并演示两种风格
在同一帧内混用。

## 3. 用法一：retained 控件树（推荐）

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

要点：
- 所有控件状态（点击数、开关值、输入框缓冲）都保存在控件对象内部，无需全局变量。
- `Container::add<T>(args...)` 在堆上构造控件并持有所有权，返回 `T&` 便于链式设置。
- `onClick` / `onChange` 接受 lambda / `std::function`，是标准的 C++ 回调风格。
- `BoxScope` / `ScrollScope` 用 RAII 保证 `begin`/`end` 成对，不会漏掉。
- `Window` 根容器默认 `width(Size::fill()).height(Size::fill())`，占满原生窗口。
  自定义 `Window` 样式时也要保留 fill，否则 `Size::fill()` 子控件（如 Dockspace）
  会拿到 0 尺寸并整片空白；`tests/smoke.cpp` 已有对应回归断言。

## 4. 用法二：immediate 回调（移植旧代码）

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

`Frame` 提供强类型方法（`button(CUI++枚举)`、`toggle`、`slider`、`input`、`toast`…）
以及输入查询（`shortcut` / `keyDown` / `mousePos`）。两种风格可以混用，每帧顺序为：

1. `onPreFrame`（可选）：immediate 代码先更新状态，使 retained 控件在**同一帧**看到新值；
2. retained 控件树：`window().paint(frame)`；
3. `onFrame`（可选）：immediate 代码绘制在控件树之后，或读回本帧控件写入的状态。

`examples/studio.cpp` 展示了这种混用：工具栏开关状态在 `onPreFrame` 中同步，
视口点击与布局重置在 `onFrame` 中处理。脱离 `App` 手动泵帧时，`Context::paint()`
提供同名的 `onPreFrame()` / `onFrame()` 两个钩子。

## 5. 核心概念对照

| CUI (C)                          | CUI++ (C++)                              |
|----------------------------------|------------------------------------------|
| `cui_app` / `cui_app_run`        | `App`                                    |
| 根 `cui_column(ui, .width=CUI_FILL, .height=CUI_FILL)` | `Window`（默认填满原生窗口的根容器） |
| `cui_ctx*` / 每帧 `ui`           | `Frame`（`app.onFrame([](Frame& f){})`） |
| 具名参数宏 `cui_button(ui, ...)`（C++ 下不可用） | `Button` 对象 / `f.button(...)`        |
| `cui_column(ui, ...){ ... }`     | `Column` 容器 / `BoxScope`               |
| 外部变量存 `clicks`、`on`        | 控件对象内部状态 + lambda 回调           |
| `cui_button_ex` 等 `*_ex` 函数   | 由框架内部调用，用户不直接接触           |

## 6. 后续扩展指引

框架是分层的，添加新封装很直接：

1. **新叶子控件**：在 `widgets.hpp` 中继承 `Widget`，实现 `paint(Frame&)`，
   内部调用对应的 `Frame` 方法或 `cui_*_ex`，持有状态并暴露 `onChange` 回调。
2. **新容器**：在 `layout.hpp` 中继承 `Container`，在 `paint` 里用 `BoxScope`
   （或其它 RAII scope）包住 `paintChildren(f)`。
3. **新的 Frame 方法**：在 `frame.hpp` 里添加一个强类型包装，把 C++ 枚举转换为
   C 枚举（转换函数集中在 `types.hpp` 的 `detail` 命名空间）。
4. **主题/颜色**：优先用 `Color::accent()` 等语义 token，跟随明暗主题。

每加一类封装，建议在 `tests/smoke.cpp` 中加入对应控件以验证闭环。
