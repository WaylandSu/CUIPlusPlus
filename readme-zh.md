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
| `CUIXX_BUILD_SVG_TOOLS` | `ON` | 编译 `cuixx_svg_compile`，构建时把 `.svg` 图标转成 `.cuivg` |
| `CUIXX_BUILD_SHARED_CUI` | `OFF` | 将 CUI 编译为动态库而不是静态库 |
| `CUIXX_DISABLE_CUI_LTO` | `ON` | 关闭 CUI 的 `-flto` 参数。工具链支持 LTO 时可设为 `OFF` |

> 部分 MinGW 发行版不带 LTO 插件，因此默认关闭 LTO。该选项只影响 CUI 自身的 Release 编译参数。

## 4. CUI 依赖详情

CUI++ 是轻量的 C++11 header-only 封装层，不把 CUI 源码 vendoring 到本仓库中。
CUI 通过**同一个 CMake 构建**从独立源码目录编译，因此两者始终使用相同的编译器、
编译选项和构建配置。

### CUI 版本

要求并已验证的版本为 **CUI 1.4.0**（发布标签 `v1.4.0`，发布于 2026-11-11）。
版本在 CUI 的 `CMakeLists.txt`（`project(... VERSION 1.4.0)`）与
`include/cui/cui.h`（`CUI_VERSION_MAJOR 1`、`CUI_VERSION_MINOR 4`、
`CUI_VERSION_PATCH 0`、`CUI_VERSION_STRING "1.4.0"`）中声明。上面的克隆命令固定
使用 `v1.4.0`；跟踪 CUI 的 `master` 分支通常也可以，但更新的 API 或破坏性变更
不属于已验证范围。

CUI++ 只使用 `include/cui/cui.h` 暴露的 CUI 公共 C API。CUI 仍是独立的 MIT
协议项目，见第 16 节。

### 源码目录位置

CUI++ 默认要求 CUI 检出目录与本仓库**同级**，相对于 CUI++ 仓库根目录：

```
parent/
├── CUIPlusPlus/    # 本仓库（CUI++）
└── CUI/            # CUI 源码：CUI/CMakeLists.txt、CUI/include/cui/cui.h
```

如果解压后的目录名为 `CUI-master`，也接受 `../CUI-master`。本仓库不包含 CUI
源码副本；只要两份源码都在磁盘上，构建不需要包管理器或网络访问。

如果 CUI 在其他位置，以下任意一种方式都可以覆盖默认路径（目录必须包含 CUI 的
`CMakeLists.txt`）：

- 直接调用 CMake 时使用 `-DCUI_SOURCE_DIR=/path/to/CUI`
- 设置环境变量 `CUI_SOURCE_DIR=/path/to/CUI`
- `scripts/build.sh` 使用 `--cui /path/to/CUI`，或 `scripts/build.ps1` 使用
  `-CuiSource C:\path\to\CUI`

### 构建脚本如何保证 CUI 与 CUI++ 一同编译通过

`scripts/build.sh` 与 `scripts/build.ps1` 执行相同流程：

1. 检查 CMake 3.14 或更高版本是否可用。
2. 按顺序解析 CUI 目录：显式参数 / `CUI_SOURCE_DIR` 环境变量 / `../CUI` /
   `../CUI-master`。若没有包含 `CMakeLists.txt` 的目录，脚本直接报错并给出克隆
   命令，而不是留下难以理解的 CMake 配置错误。
3. 使用 `-DCUI_SOURCE_DIR=<解析后的绝对路径>` 和指定的构建类型配置 CUI++。
4. CUI++ 的 `CMakeLists.txt` 会强制设置适合封装层的 CUI 选项：
   `CUI_BUILD_EXAMPLES=OFF`、`CUI_BUILD_TESTS=OFF`、`CUI_WITH_APP=ON`（CUI++ 需要
   窗口与事件层），以及由 `CUIXX_BUILD_SHARED_CUI` 决定的 `CUI_BUILD_SHARED`
   （默认静态库）。
5. 通过 `add_subdirectory(CUI_SOURCE_DIR <build>/cui EXCLUDE_FROM_ALL)` 加入 CUI。
   目标 `cui::cui` 链接到 header-only 的 `cuiplusplus` interface 目标，而每个
   CUI++ 示例和测试又链接 `cuiplusplus::cuiplusplus`；因此 CMake 会先编译 CUI，
   再把它链接到所有可执行文件。
6. MinGW 下 `CUIXX_DISABLE_CUI_LTO` 默认为 `ON`：CUI 的 Release 构建默认启用
   `-flto`，但部分 MinGW 发行版缺少 LTO 插件。仅当工具链支持 LTO 时才设为 `OFF`。
7. 脚本随后编译全部目标并运行 `cuixx_smoke`（隐藏窗口、自动退出的测试），
   以此验证 CUI + CUI++ 的组合构建。

构建期的 SVG 编译器同样包含 `${CUI_SOURCE_DIR}/include`；示例则在可用时复用 CUI
的 `cui_app_target()` 来设置 GUI 子系统与 Release 体积选项。

## 5. 运行示例与冒烟测试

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

## 6. 在自己的 CMake 项目中使用

把 CUI++ 作为子目录加入，并链接 interface 目标：

```cmake
set(CUI_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/CUI" CACHE PATH "")
set(CUIXX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CUIXX_BUILD_TESTS OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party/CUIPlusPlus)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE cuiplusplus::cuiplusplus)
```

也可以把 CUI 与 CUI++ 一起安装到指定前缀，再用包的方式引用：

```sh
cmake --build build --target cui
cmake --install build --prefix /path/to/prefix
```

```cmake
find_package(cuiplusplus REQUIRED)
target_link_libraries(my_app PRIVATE cuiplusplus::cuiplusplus)
```

由于 C++ 层是 header-only 的，也可以跳过 `add_subdirectory(CUIPlusPlus)`，自行链接 CUI：

```cmake
target_include_directories(my_app PRIVATE path/to/CUIPlusPlus/include)
target_link_libraries(my_app PRIVATE cui::cui)
```

## 7. 示例：studio.cpp

`examples/studio.cpp` 是 CUI 官方 `examples/studio.c` 的 C++ 移植：一个引擎编辑器风格的
Dock 工作区，包含工具栏、场景树、资源面板、自绘视口、可搜索日志和属性检查器。它演示了两种
风格如何在同一个帧内协作。

## 8. 用法一：retained 控件树（推荐）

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

## 9. 用法二：immediate 回调（移植旧代码）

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

## 10. 核心概念对照

| CUI (C) | CUI++ (C++) |
|---|---|
| `cui_app` / `cui_app_run` | `App` |
| 根 `cui_column(ui, .width=CUI_FILL, .height=CUI_FILL)` | `Window`（默认铺满原生窗口的根容器） |
| `cui_ctx*` / 每帧 `ui` | `Frame`（`app.onFrame([](Frame& f){})`） |
| 命名参数宏 `cui_button(ui, ...)`（C++ 中不可用） | `Button` 对象 / `f.button(...)` |
| `cui_column(ui, ...){ ... }` | `Column` 容器 / `BoxScope` |
| 外部变量 `clicks`、`on` | 控件内部状态 + lambda 回调 |
| `cui_button_ex` 等 `*_ex` 函数 | 由框架内部调用，用户不直接接触 |

## 11. 扩展指南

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

## 12. 框架服务

P0/P1 新增的服务层延续轻量、header-only 的设计。大部分能力已由 `cui++.hpp` 包含；
`binding.hpp` 与 `theme_sheet.hpp` 仍为按需引入。

- **焦点与可访问性**（`focus.hpp`，由 `app.hpp` 包含）：`Widget::setFocusable()`、
  `accessibleName()` / `accessibleRole()`、`onFocus()`，以及 `FocusManager` 的遍历、
  当前焦点与变化回调。视觉焦点环与键盘处理仍由 CUI 负责；C++ 层补充 retained 树语义与
  读屏所需的元数据。
- **UI 线程 dispatch**：`App::dispatch(fn)` 线程安全；回调在每帧 retained 树绘制前排空，
  工作线程可以安全地更新控件与属性。
- **树服务**：`Container::find<T>(id)`、`findById()`、`remove()`、`removeById()` 与
  `reparent()` 都会递归遍历子树，使引用在正常树操作后仍然可用。
- **布局**：`Flex`、`Grid`、`Stack` 与既有 `Column` / `Row` / `Box` / `Card` / `ScrollView`
  并存。`BoxStyle` 暴露 `min/maxWidth`、`min/maxHeight`、`columns`、`minColumnWidth`、
  `direction()` 与 `wrap()`；测量仍由 CUI 完成，无需额外布局引擎。
- **集合绑定**（`binding.hpp`）：`ObservableVector<T>` 在修改时通知；
  `BindingGroup::bindItems()` 把列表同步到 `Select`、`Segmented`、`RadioGroup` 与
  `ToggleGroup`。选中项可用单独的 `Property<int>` 配合 `bindIndex()`。
- **主题样式表**（`theme_sheet.hpp`）：解析 INI（`key = value`）或扁平 JSON 对象，
  可存取文件，并通过 `applyThemeSheet(frame, sheet)` 应用到实时 `ThemeStyle`。颜色使用
  `#RRGGBB` 或 `#RRGGBBAA`；`ThemeSheet::capture(style)` 可快照当前值。
- **打包与 CI**：`cmake --install` 导出 `cuiplusplus::cuiplusplus` 与
  `cuiplusplusConfig.cmake`；GitHub Actions 使用 GCC、Clang 与 MSVC 构建验证。

完整用法见 `examples/framework_showcase.cpp` 与 `tests/framework_test.cpp`。

## 13. P2 框架服务

P2 新增三个按需头文件，均不会被 `cui++.hpp` 自动包含；不使用它们的应用没有任何体积开销。

- **国际化**（`i18n.hpp`）：`Catalog` 解析 INI 或扁平 JSON 文案文件；`I18n` 提供地区回退链
  （`zh_CN` -> `zh` -> 兜底目录）、主流语言的 CLDR 风格复数选择、`{0}` / `{n}` 插值、
  不依赖 `<locale>` 的区域化数字与日期格式，以及 RTL 钩子（`isRtl()`、`textDirection()`、
  `mirror(Align/Justify/TextAlign)`）。`I18n::strings()` 可直接交给 CUI 日期控件。
- **设置持久化**（`settings.hpp`）：`Settings` 以点分键存储类型化值，支持
  `scope("window.main")` 作用域视图、按扩展名自动选择 INI/JSON 序列化，以及通过
  `setVersion()` / `migrate(target, fn)` / `migrateKey(old, new)` 进行版本迁移。
- **撤销/重做**（`undo.hpp`）：`UndoCommand`、`ValueCommand<T>`、`PropertyCommand<T>` 与
  `LambdaCommand` 进入 `UndoStack`，支持合并键、历史长度限制、标签与变更回调。
  `UndoStack::track(property, key)` 自动记录属性修改，连续编辑合并为一步；
  `beginTransaction()` 可将多条命令归为一步；`FormUndo` 按字段名绑定 FormModel 字段。

典型用法：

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
history.undo();   // 回到 "Ada"
```

完整用法见 `examples/framework_p2_showcase.cpp` 与 `tests/framework_p2_test.cpp`。

## 14. SVG 图片

两个按需头文件提供 SVG 支持；不需要 SVG 的程序不会因此引入 XML 解析器，二者都不会被
`cui++.hpp` 自动包含。

- **`svg.hpp`**：内置轻量 SVG 读取器，支持文本或内存字符串。可处理 `<rect>`、
  `<circle>`、`<ellipse>`、`<line>`、`<polyline>`、`<polygon>` 和 `<path>`，以及 `transform`、
  `viewBox`、线性/径向渐变、填充规则和描边属性。`Svg` 是 retained `Widget`，只解析一次，
  并按光栅尺寸缓存一份 RGBA 纹理。`Svg::rasterize()` 无需窗口即可使用，便于测试与离线工具。
- **`svg_binary.hpp`**：独立的、无解析器的 `.cuivg` 运行时。路径和变换在构建期由
  `tools/svg_compile.cpp` 展平，运行时只读取类型化记录并光栅化。`CUIVG2` 格式使用
  40 字节文件头和带符号 16 位定点坐标（`value = raw / 2^coordScale`）；相比 fp16，
  解码机器码更小且没有 NaN 问题。光栅化按需进行，同一资源可在 HiDPI / 4K 屏幕上以任意
  分辨率重绘。

编译器目标名为 `cuixx_svg_compile`，也可直接调用：

```sh
cuixx_svg_compile input.svg output.cuivg [--quality 3]
```

`CUIXX_BUILD_SVG_TOOLS` 为 `ON`（默认）时，CMake 会自动把 `assets/icons/*.svg` 全部编译为
`.cuivg`。在裁剪后的 Release 构建中，文本 SVG 路径约增加 187 KB 机器码，二进制路径约增加
103 KB；图标资源本身从 7,854 B 减小到 3,768 B。

典型用法：

```cpp
#include <cui++/svg.hpp>          // 文本 SVG
#include <cui++/svg_binary.hpp>   // 预编译 .cuivg（无 XML/path 解析器）

// 内联文本 SVG，解析一次，按 192x192 光栅化，显示为 96x96。
root.adopt(Svg::fromMemory(
    "<svg viewBox='0 0 64 64'><circle cx='32' cy='32' r='24' fill='#4f8cff'/></svg>",
    SvgOptions().rasterSize(192, 192)
                .width(Size::px(96)).height(Size::px(96))));

// 预编译图标，按 384x384 光栅化以适配高分屏。
root.adopt(std::unique_ptr<BinSvg>(new BinSvg(
    "assets/icons/gradient-card.cuivg",
    BinSvgOptions().rasterSize(384, 384)
                   .width(Size::px(96)).height(Size::px(96)))));
```

参见 `examples/svg.cpp`、`examples/svg_binary.cpp`、`examples/svg_showcase.cpp` 以及对应的
`tests/svg*_test.cpp`。

## 15. 可观察属性、数据绑定与表单

`binding.hpp` 为按需头文件，使视图模型不依赖任何控件指针。

- **`Property<T>`**：带类型可观察值，支持变更通知、相等值过滤和可重入安全的通知队列；
  `Connection` 可断开监听。
- **`Binding<T>` / `BindingGroup`**：属性与控件之间的单向/双向绑定，提供文本、数值、
  布尔、浮点和索引适配器。
- **`FormModel`**：命名字段，支持 `required()`、`minLength()`、`maxLength()`、`email()`、
  `inRange()` 校验器，以及脏跟踪、`reset()` 与 `submit()`。校验消息回写到普通属性，
  便于标签显示。
- **`ObservableVector<T>`**：带通知的列表；`BindingGroup::bindItems()` 可将其同步到
  `Select`、`Segmented`、`RadioGroup` 和 `ToggleGroup`。

典型用法：

```cpp
#include <cui++/binding.hpp>

Property<std::string> name("Ada");
FormModel form;
form.add("name", name, required(), minLength(2));

TextInput& input = root.add<TextInput>("Your name");
BindingGroup bindings;
bindings.bindText(name, input);   // 双向：编辑会更新 `name`

if (form.submit()) { /* ... */ }
```

参见 `examples/binding.cpp`、`examples/binding_showcase.cpp` 与 `tests/binding_test.cpp`。

## 16. 许可证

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
