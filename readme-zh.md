# CUI++

一个轻量级框架，用**纯 C++11 / 面向对象**方式封装 [CUI](https://github.com/yappologistic/CUI)
immediate-mode UI 库。目标是让 C++ 程序员用对象、继承和 lambda 回调编写 CUI 界面，而不是直接
操作 `cui_ctx*`、`*_ex(opts)` 和满屏的全局状态变量。

- **不依赖 Qt**：只使用 C++ 标准库；支持 MSVC、MinGW、GCC、Clang。
- **以头文件为主**：`include/cui++/` 是 header-only 的 C++ 层；CUI 本身按普通静态库编译。
- **两种风格**：retained 控件树（推荐）+ immediate 回调（便于移植已有 C 代码），两者可以在
  同一帧内混用。
- **不依赖包管理器**：唯一的外部源码树是 CUI。两个仓库都下载到本地后，构建可离线完成，
  且不需要管理员权限。

> 英文版：[readme.md](readme.md)

> **当前状态**：retained 控件树和 immediate 回调可以在同一帧内混用。`examples/studio.cpp`
> 完整移植了 CUI 的 `studio.c`；`tests/smoke.cpp` 使用隐藏窗口覆盖控件状态、布局和输入回环。

---

## 1. 环境要求

| 平台 | 需要安装 |
|---|---|
| Windows | Visual Studio 2019+（勾选“使用 C++ 的桌面开发”）或 MinGW-w64；CMake 3.14+ |
| macOS | Xcode Command Line Tools（`xcode-select --install`）；CMake 3.14+ |
| Linux | C/C++ 工具链（`build-essential`）、CMake 3.14+，以及 X11 开发头文件（Debian/Ubuntu 上为 `libx11-dev`） |

CUI++ 使用 C++11；CUI 使用 C99。本仓库测试使用的 CUI 版本为 1.4.0。

## 2. 获取源码

CUI++ 不内置 CUI，需要把两个仓库克隆到相邻目录：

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

如果需要跟踪 CUI 的 `master` 分支，可以去掉 `--branch v1.4.0`。

默认情况下，CUI++ 会在 `../CUI`（或 `../CUI-master`）查找 CUI 源码。如果 CUI 在其他位置，
可以用 `-DCUI_SOURCE_DIR=...` 指定，或设置 `CUI_SOURCE_DIR` 环境变量，或使用构建脚本的
`--cui` / `-CuiSource` 选项。

## 3. 构建

### 快速方式：构建脚本

脚本会配置 Release 构建、编译全部目标并运行冒烟测试。按上面的目录布局放置仓库后，不需要
额外参数。

Windows（PowerShell）：

```powershell
.\scripts\build.ps1
```

Linux / macOS：

```sh
./scripts/build.sh
```

如果 PowerShell 执行策略阻止运行本地脚本：

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

常用选项：

| PowerShell | Shell | 含义 |
|---|---|---|
| `-CuiSource PATH` | `--cui PATH` | CUI 源码目录 |
| `-BuildDir DIR` | `--build-dir DIR` | 构建目录（默认 `build`） |
| `-Configuration NAME` | `--config NAME` | `Debug`、`Release`、`RelWithDebInfo`、`MinSizeRel` |
| `-Clean` | `--clean` | 配置前删除构建目录 |
| `-NoExamples` | `--no-examples` | 不编译示例程序 |
| `-NoTests` | `--no-tests` | 不编译、不运行冒烟测试 |

示例：

```powershell
.\scripts\build.ps1 -CuiSource ..\CUI -Clean
.\scripts\build.ps1 -BuildDir build-debug -Configuration Debug
```

```sh
./scripts/build.sh --cui ../CUI --clean
./scripts/build.sh --build-dir build-debug --config Debug
```

### 手动 CMake

Windows + Visual Studio（多配置生成器）：

```powershell
cmake -S . -B build -DCUI_SOURCE_DIR=..\CUI
cmake --build build --config Release
```

Windows + MinGW 或其他单配置生成器：

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCUI_SOURCE_DIR=..\CUI
cmake --build build
```

Linux / macOS：

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCUI_SOURCE_DIR=../CUI
cmake --build build --parallel
```

CMake 选项：

| 选项 | 默认值 | 含义 |
|---|---|---|
| `CUI_SOURCE_DIR` | 自动查找 | CUI 源码目录（包含 `CMakeLists.txt`） |
| `CUIXX_BUILD_EXAMPLES` | `ON` | 编译示例程序 |
| `CUIXX_BUILD_TESTS` | `ON` | 编译 `cuixx_smoke` 测试 |
| `CUIXX_BUILD_SHARED_CUI` | `OFF` | 将 CUI 编译为动态库而不是静态库 |
| `CUIXX_DISABLE_CUI_LTO` | `ON` | 关闭 CUI 的 `-flto` 参数。工具链支持 LTO 时可设为 `OFF` |

> 部分 MinGW 发行版不带 LTO 插件，因此默认关闭 LTO。该选项只影响 CUI 自身的 Release 编译参数。

## 4. 运行示例与冒烟测试

可执行文件的位置取决于生成器：

```sh
# Linux / macOS，或 Windows 上的 MinGW/Ninja（单配置）
./build/cuixx_hello
./build/cuixx_immediate

# Windows + Visual Studio（多配置）
.\build\Release\cuixx_hello.exe
.\build\Release\cuixx_immediate.exe
```

冒烟测试会打开一个隐藏窗口，推进几帧后自动退出：

```sh
./build/cuixx_smoke
```

运行成功时会输出以 `SMOKE PASS:` 开头的一行，后面是帧数、点击次数和平台后端。具体数值随
平台不同。

`examples/` 中的其他示例覆盖文本、按钮、输入框、菜单、对话框、表格、图表、停靠面板、
画布绘制等；每个示例都有对应的 `cuixx_*` 目标。

## 5. 在自己的 CMake 项目中使用

把 CUI++ 作为子目录加入，并链接 interface 目标：

```cmake
set(CUI_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/CUI" CACHE PATH "")
set(CUIXX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CUIXX_BUILD_TESTS OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party/CUIPlusPlus)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE cuiplusplus::cuiplusplus)
```

由于 C++ 层是 header-only 的，也可以跳过 `add_subdirectory(CUIPlusPlus)`，自行链接 CUI：

```cmake
target_include_directories(my_app PRIVATE path/to/CUIPlusPlus/include)
target_link_libraries(my_app PRIVATE cui::cui)
```

## 6. 示例：studio.cpp

`examples/studio.cpp` 是 CUI 官方 `examples/studio.c` 的 C++ 移植：一个引擎编辑器风格的
Dock 工作区，包含工具栏、场景树、资源面板、自绘视口、可搜索日志和属性检查器。它演示了两种
风格如何在同一个帧内协作。

## 7. 用法一：retained 控件树（推荐）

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

- 所有控件状态（点击次数、开关值、输入缓冲区）都保存在控件对象内部，不需要全局变量。
- `Container::add<T>(args...)` 在堆上构造控件并由容器持有，返回 `T&`，便于链式调用。
- `onClick` / `onChange` 接受 lambda / `std::function`，是标准 C++ 回调风格。
- `BoxScope` / `ScrollScope` 使用 RAII 保证 `begin`/`end` 成对，不会遗漏。
- `Window` 根容器默认 `width(Size::fill()).height(Size::fill())`，铺满原生窗口。
  自定义 `Window` 样式时也要保留 fill，否则 `Size::fill()` 子控件（例如 `Dockspace`）
  会得到 0 尺寸并显示为空白；`tests/smoke.cpp` 中有对应的回归断言。

## 8. 用法二：immediate 回调（移植旧代码）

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

`Frame` 提供强类型方法（`button(CUI++ 枚举)`、`toggle`、`slider`、`input`、`toast` 等），
也提供输入查询（`shortcut` / `keyDown` / `mousePos`）。两种风格可以混用，每帧顺序为：

1. `onPreFrame`（可选）：immediate 代码先更新状态，使 retained 控件在**同一帧**看到新值；
2. retained 控件树：`window().paint(frame)`；
3. `onFrame`（可选）：immediate 代码在控件树之后绘制，或读取本帧控件写入的状态。

`examples/studio.cpp` 演示了这种混用：工具栏开关状态在 `onPreFrame` 中同步，视口点击和
布局重置在 `onFrame` 中处理。不用 `App` 手动驱动帧时，`Context::paint()` 提供同样的
`onPreFrame()` / `onFrame()` 钩子。

## 9. 核心概念对照

| CUI (C) | CUI++ (C++) |
|---|---|
| `cui_app` / `cui_app_run` | `App` |
| 根 `cui_column(ui, .width=CUI_FILL, .height=CUI_FILL)` | `Window`（默认铺满原生窗口的根容器） |
| `cui_ctx*` / 每帧 `ui` | `Frame`（`app.onFrame([](Frame& f){})`） |
| 命名参数宏 `cui_button(ui, ...)`（C++ 中不可用） | `Button` 对象 / `f.button(...)` |
| `cui_column(ui, ...){ ... }` | `Column` 容器 / `BoxScope` |
| 外部变量 `clicks`、`on` | 控件内部状态 + lambda 回调 |
| `cui_button_ex` 等 `*_ex` 函数 | 由框架内部调用，用户不直接接触 |

## 10. 扩展指南

框架是分层的，新增封装比较直接：

1. **新的叶子控件**：在 `widgets.hpp` 中继承 `Widget`，实现 `paint(Frame&)`，内部调用对应的
   `Frame` 方法或 `cui_*_ex`，保存状态并暴露 `onChange` 回调。
2. **新的容器**：在 `layout.hpp` 中继承 `Container`，在 `paint` 中用 `BoxScope`（或其他
   RAII scope）包住 `paintChildren(f)`。
3. **新的 Frame 方法**：在 `frame.hpp` 中新增强类型封装，将 C++ 枚举转换为 C 枚举
   （转换辅助函数位于 `types.hpp` 的 `detail` 命名空间）。
4. **主题 / 颜色**：优先使用 `Color::accent()` 这类语义 token，以便自动跟随明暗主题。

新增一类封装时，建议在 `tests/smoke.cpp` 中加入对应控件以验证闭环。

---

## 11. 许可证

CUI++ 使用 **Apache License 2.0** 协议。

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

完整协议文本见 [LICENSE](LICENSE)。

底层 [CUI](https://github.com/yappologistic/CUI) 是独立项目，使用 MIT 协议
（Copyright (c) 2026 The CUI authors）。本项目不会改变其授权条款，具体条款
请参阅 CUI 仓库自带的 `LICENSE` 文件。
