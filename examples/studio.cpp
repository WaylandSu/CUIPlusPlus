/*
 * studio.cpp - C++ port of CUI's examples/studio.c
 * -------------------------------------------------
 * An engine-editor style docking workspace, rebuilt with the CUI++ retained
 * widget tree. Same layout, panels and behaviour as the original C example:
 *
 *   top       toolbar (panel toggles, run, save, full screen, reset layout)
 *   left      Scene tree / Assets tabs
 *   center    Viewport tab with a custom-painted 3D-style canvas
 *   bottom    Log tab with a searchable log console
 *   right     Inspector tab with transform and material properties
 *
 * The dock layout is saved to studio-layout.txt on change and restored on the
 * next run. Editing an object in the inspector moves the cube in the viewport.
 *
 * Key differences from the C version:
 *   - global `Studio g`  -> a Studio struct captured by reference in callbacks
 *   - cui_* immediate calls -> retained TreeNode / ListItem / Canvas / Prop*
 *   - log_appendv helper -> LogBuffer shared with LogView via shared_ptr
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <cstdarg>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

using namespace cuiplus;

#define LAYOUT_FILE      "studio-layout.txt"

#define LAYOUT_DEFAULT \
    "dock1 h0.23([*Scene tree,Assets],h0.62(v0.66([*Viewport],[*Log]),[*Inspector]))"
#define LAYOUT_NARROW \
    "dock1 v0.55([*Viewport,Scene tree,Assets],[*Inspector,Log])"

static const char* const panel_titles[5] = {
    "Scene tree", "Assets", "Viewport", "Log", "Inspector"
};
static const char* const panel_icons[5] = {
    CUI_ICON_LAYERS, CUI_ICON_FOLDER, CUI_ICON_BOX,
    CUI_ICON_SQUARE_TERMINAL, CUI_ICON_SLIDERS_HORIZONTAL
};
static const char* const shader_names[4] = {
    "Standard PBR", "Unlit", "Toon", "Glass"
};
static const char* const gizmo_names[3] = { "Move", "Rotate", "Scale" };

struct Studio;

/* Variadic log helper: the C++ LogBuffer takes an owned std::string, so we
 * format first instead of passing the va_list straight through. */
static void studioLog(Studio& s, LogLevel level, const char* fmt, ...);

/* ------------------------------------------------------------------------ */
/* State                                                                     */
/* ------------------------------------------------------------------------ */
struct StudioObject {
    std::string name;
    std::vector<float> pos, rot;
    Color color;
    float roughness;
    int shader;

    StudioObject(const char* n, float x, float y, float z, float ry,
                 unsigned color_hex, float rough, int sh)
        : name(n), pos(3), rot(3), color(Color::rgb(color_hex)),
          roughness(rough), shader(sh) {
        pos[0] = x; pos[1] = y; pos[2] = z;
        rot[0] = 0.0f; rot[1] = ry; rot[2] = 0.0f;
    }
};

struct Studio {
    std::vector<StudioObject> objects;
    int selected;
    int gizmo;
    int asset_selected;
    int simulation_runs;

    std::shared_ptr<LogBuffer> log;

    /* Widget handles kept for state synchronisation. */
    std::vector<TreeNode*> treeLeaves;     /* ordered like `objects` */
    std::vector<ListItem*> assetItems;
    std::vector<DockPanel*> panels;
    std::vector<ToolButton*> toggles;
    PropVec* position;
    PropVec* rotation;
    PropEnum* shader;
    PropColor* baseColor;
    PropFloat* roughness;
    Canvas* viewport;

    /* Layout persistence. */
    bool layout_loaded;
    std::string last_saved;
    bool reset_layout;

    Studio()
        : selected(4), gizmo(0), asset_selected(-1), simulation_runs(0),
          log(std::make_shared<LogBuffer>(512, 128 * 1024)),
          position(nullptr), rotation(nullptr), shader(nullptr),
          baseColor(nullptr), roughness(nullptr), viewport(nullptr),
          layout_loaded(false), reset_layout(false) {
        objects.push_back(StudioObject("Terrain",        0.0f,  0.0f,   0.0f,  0.0f, 0x6E8B69, 0.95f, 0));
        objects.push_back(StudioObject("pier_01",      -12.5f,  0.0f,  -4.2f, 15.0f, 0x8A6B4A, 0.80f, 0));
        objects.push_back(StudioObject("pier_02",       -6.0f,  0.0f,  -4.2f,  0.0f, 0x8A6B4A, 0.80f, 0));
        objects.push_back(StudioObject("crate_large_01", 8.0f,  0.0f,  -7.0f, 30.0f, 0xB5814D, 0.55f, 0));
        objects.push_back(StudioObject("crate_large_02",12.5f,  0.0f, -4.25f, 45.0f, 0xC26A3D, 0.42f, 0));
        objects.push_back(StudioObject("sun",           30.0f, 18.0f,  12.0f,  0.0f, 0xFFD9A0, 0.10f, 1));
        objects.push_back(StudioObject("water",          0.0f, -0.2f,   0.0f,  0.0f, 0x3D7EA6, 0.18f, 3));

        studioLog(*this, LogLevel::Warn,  "Physics step took 21.4 ms (budget 16.6 ms) after the dock resize");
        studioLog(*this, LogLevel::Debug, "Streaming in market district, 31 cells");
        studioLog(*this, LogLevel::Info,  "Autosave written to save/slot_2.sav (1.2 MB)");
        studioLog(*this, LogLevel::Info,  "Loaded harbor_town.scene with 7 editable objects");
    }
};

static void studioLog(Studio& s, LogLevel level, const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    s.log->append(level, buf);
}

static void selectObject(Studio& s, int index) {
    if (index < 0 || index >= static_cast<int>(s.objects.size()) || s.selected == index) return;
    s.selected = index;
    studioLog(s, LogLevel::Info, "Selected %s", s.objects[index].name.c_str());

    /* Rebind the inspector widgets to the newly selected object. */
    const StudioObject& o = s.objects[index];
    s.position->setValue(o.pos);
    s.rotation->setValue(o.rot);
    s.shader->setValue(o.shader);
    s.baseColor->setValue(o.color);
    s.roughness->setValue(o.roughness);
    for (std::size_t i = 0; i < s.treeLeaves.size(); ++i)
        s.treeLeaves[i]->options().selected(static_cast<int>(i) == index);
}

static void refreshAssetSelection(Studio& s) {
    for (std::size_t i = 0; i < s.assetItems.size(); ++i)
        s.assetItems[i]->options().selected(static_cast<int>(i) == s.asset_selected);
}

/* ------------------------------------------------------------------------ */
/* Layout file helpers                                                       */
/* ------------------------------------------------------------------------ */
static std::string readLayoutFile(const char* path) {
    std::ifstream f(path);
    if (!f) return std::string();
    std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    while (!text.empty() && (text[text.size() - 1] == '\n' || text[text.size() - 1] == '\r'))
        text.erase(text.size() - 1);
    return text;
}

static void writeLayoutFile(const char* path, const std::string& text) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (f) f.write(text.data(), static_cast<std::streamsize>(text.size()));
}

/* A Dockspace that picks the layout from the viewport width, restores the
 * saved layout once, and autosaves on change. */
class StudioDockspace : public Dockspace {
public:
    explicit StudioDockspace(Studio& s)
        : Dockspace("studio", DockspaceOptions()
                        .width(Size::fill()).height(Size::fill()).shortcuts(true)),
          s_(s) {}

    void paint(Frame& f) override {
        const char* layout = f.viewportSize().x < 720 ? LAYOUT_NARROW : LAYOUT_DEFAULT;
        options().layout(layout);

        if (!s_.layout_loaded) {
            s_.layout_loaded = true;
            std::string saved = readLayoutFile(LAYOUT_FILE);
            if (!saved.empty()) {
                if (loadLayout(f, saved.c_str())) s_.last_saved = saved;
            }
        }

        Dockspace::paint(f);

        std::string current = saveLayout(f);
        if (!current.empty() && current != s_.last_saved) {
            writeLayoutFile(LAYOUT_FILE, current);
            s_.last_saved = current;
        }
    }
private:
    Studio& s_;
};

/* ------------------------------------------------------------------------ */
/* Viewport: a custom canvas painted with CUI's draw commands                */
/* ------------------------------------------------------------------------ */
static void paintViewport(Studio& s, Frame& f, const Rect& r) {
    const StudioObject& obj = s.objects[s.selected];

    f.drawRect(r, Corners(), f.colorOf(Color::surfaceMuted()));

    /* Perspective grid, shifted a little with the selected object's position. */
    float hx = r.x() + r.w() * 0.5f + obj.pos[0] * 0.25f;
    float hy = r.y() + r.h() * 0.30f;
    Color grid = f.colorOf(Color::token(CUI_TOKEN_BORDER_SUBTLE));
    for (int k = -10; k <= 10; ++k)
        f.drawLine(Vec2(hx + k * 9.0f, hy), Vec2(hx + k * 140.0f, r.y() + r.h()), 1.0f, grid);
    for (int k = 1; k <= 7; ++k) {
        float t = static_cast<float>(k * k) / 49.0f;
        float y = hy + (r.y() + r.h() - hy) * t;
        f.drawLine(Vec2(r.x(), y), Vec2(r.x() + r.w(), y), 1.0f, grid);
    }

    /* A cube representing the selected object. Rotation Y and position X/Z
     * are read from the inspector, so editing properties moves the object. */
    float size = (r.w() < r.h() ? r.w() : r.h()) * 0.15f;
    float skew = size * (0.18f + obj.rot[1] / 360.0f);
    if (skew < 0.05f) skew = 0.05f;
    float cx = hx + obj.pos[2] * 1.5f;
    float cy = hy + (r.y() + r.h() - hy) * 0.42f;

    std::vector<Vec2> front;
    front.push_back(Vec2(cx - size, cy - size * 0.2f));
    front.push_back(Vec2(cx + size, cy - size * 0.2f));
    front.push_back(Vec2(cx + size, cy + size * 1.2f));
    front.push_back(Vec2(cx - size, cy + size * 1.2f));

    std::vector<Vec2> top;
    top.push_back(front[0]);
    top.push_back(front[1]);
    top.push_back(Vec2(front[1].x() + skew, front[1].y() - skew));
    top.push_back(Vec2(front[0].x() + skew, front[0].y() - skew));

    std::vector<Vec2> side;
    side.push_back(front[1]);
    side.push_back(top[2]);
    side.push_back(Vec2(top[2].x(), front[2].y() - skew));
    side.push_back(front[2]);

    Color topFill = Color::rgba((obj.color.rgbHex() << 8) | 220);
    f.drawPolygon(front, obj.color);
    f.drawPolygon(top, topFill);
    f.drawPolygon(side, f.colorOf(Color::surface()));

    Color outline = f.colorOf(Color::accent());
    f.drawPolyline(front, 1.5f, outline, true);
    f.drawPolyline(top, 1.5f, outline, true);
    f.drawPolyline(side, 1.5f, outline, true);

    /* Transform gizmo handles around the object. */
    Color gizmo = f.colorOf(Color::token(CUI_TOKEN_SURFACE_RAISED));
    Color glyph = f.colorOf(Color::foreground());
    std::vector<Rect> icons;
    icons.push_back(Rect(cx - 14, cy - size * 0.2f - 70, 28, 28));
    icons.push_back(Rect(cx - 50, cy + size * 0.5f - 14, 28, 28));
    icons.push_back(Rect(cx - 14, cy + size * 0.5f - 14, 28, 28));
    icons.push_back(Rect(cx + 22, cy + size * 0.5f - 14, 28, 28));
    icons.push_back(Rect(cx - 14, cy + size * 1.2f + 14, 28, 28));

    const char* iconNames[5] = {
        CUI_ICON_BOX, CUI_ICON_MOVE,
        s.gizmo == 1 ? CUI_ICON_ROTATE_CCW : CUI_ICON_MOVE,
        CUI_ICON_MAXIMIZE_2, CUI_ICON_MOVE
    };
    for (int i = 0; i < 5; ++i) {
        f.drawRect(icons[static_cast<std::size_t>(i)], Corners::uniform(6), gizmo);
        f.drawIcon(iconNames[i], icons[static_cast<std::size_t>(i)], 14, glyph);
    }

    /* HUD text. */
    f.drawText(FontRole::Medium, 12, Vec2(r.x() + 12, r.y() + 10),
               f.colorOf(Color::textSecondary()), "Perspective");
    char hud[80];
    std::snprintf(hud, sizeof hud, "%d x %d   16.4 ms   %s",
                  static_cast<int>(r.w()), static_cast<int>(r.h()), obj.name.c_str());
    f.drawText(FontRole::Mono, 11, Vec2(r.x() + 12, r.y() + r.h() - 24),
               f.colorOf(Color::textMuted()), hud);
}

#ifdef _WIN32
static void toggleMaximize(App& app) {
    HWND hwnd = reinterpret_cast<HWND>(app.nativeWindow());
    if (!hwnd) return;
    if (IsZoomed(hwnd)) ShowWindow(hwnd, SW_RESTORE);
    else ShowWindow(hwnd, SW_MAXIMIZE);
}
#else
static void toggleMaximize(App&) {}
#endif

/* ------------------------------------------------------------------------ */
/* Panel builders                                                            */
/* ------------------------------------------------------------------------ */
static void buildSceneTree(Studio& s, DockPanel& panel) {
    ScrollView& scroll = panel.add<ScrollView>(BoxStyle().pad(8));
    TreeNode& rootNode = scroll.add<TreeNode>(
        "harbor_town", true, TreeOptions().icon(CUI_ICON_LAYERS));

    TreeNode& terrain = rootNode.add<TreeNode>(
        "Terrain", false, TreeOptions().icon(CUI_ICON_BOX).leaf(true));
    s.treeLeaves.push_back(&terrain);
    terrain.onClick([&s](TreeNode&) { selectObject(s, 0); });

    TreeNode& pier = rootNode.add<TreeNode>(
        "Pier", true, TreeOptions().icon(CUI_ICON_FOLDER));
    const char* pierNames[4] = { "pier_01", "pier_02", "crate_large_01", "crate_large_02" };
    for (int i = 0; i < 4; ++i) {
        TreeNode& leaf = pier.add<TreeNode>(
            pierNames[i], false, TreeOptions().icon(CUI_ICON_BOX).leaf(true));
        s.treeLeaves.push_back(&leaf);
        const int index = i + 1; /* C++11: copy into a local, capture by value. */
        leaf.onClick([&s, index](TreeNode&) { selectObject(s, index); });
    }

    TreeNode& lights = rootNode.add<TreeNode>(
        "Lights", false, TreeOptions().icon(CUI_ICON_FOLDER));
    TreeNode& sun = lights.add<TreeNode>(
        "sun", false, TreeOptions().icon(CUI_ICON_SUN).leaf(true));
    s.treeLeaves.push_back(&sun);
    sun.onClick([&s](TreeNode&) { selectObject(s, 5); });

    TreeNode& water = rootNode.add<TreeNode>(
        "Water", false, TreeOptions().icon(CUI_ICON_IMAGE).leaf(true));
    s.treeLeaves.push_back(&water);
    water.onClick([&s](TreeNode&) { selectObject(s, 6); });

    /* The C version starts with crate_large_02 selected. */
    for (std::size_t i = 0; i < s.treeLeaves.size(); ++i)
        s.treeLeaves[i]->options().selected(static_cast<int>(i) == s.selected);
}

static void buildAssets(Studio& s, DockPanel& panel) {
    struct Asset { const char* name; const char* icon; const char* size; };
    static const Asset files[6] = {
        { "barrel_d.png",       CUI_ICON_IMAGE,       "16.0 MB" },
        { "crate_large.obj",    CUI_ICON_BOX,         "412 KB"  },
        { "dock_planks.mat",    CUI_ICON_PALETTE,     "3 KB"    },
        { "gull_call.ogg",      CUI_ICON_AUDIO_LINES, "88 KB"   },
        { "harbor_town.scene",  CUI_ICON_LAYERS,      "1.2 MB"  },
        { "water_surface.frag", CUI_ICON_CODE,        "6 KB"    }
    };

    ScrollView& scroll = panel.add<ScrollView>(BoxStyle().pad(6));
    for (int i = 0; i < 6; ++i) {
        ListItem& item = scroll.add<ListItem>(
            files[i].name,
            ListItemOptions().icon(files[i].icon).trailing(files[i].size));
        s.assetItems.push_back(&item);
        /* C++11 has no init-capture: copy the loop values into locals first. */
        const std::string name(files[i].name);
        const std::string size(files[i].size);
        const int index = i;
        item.onSelect([&s, name, size, index](ListItem&) {
            s.asset_selected = index;
            refreshAssetSelection(s);
            studioLog(s, LogLevel::Debug, "Preview asset %s (%s)", name.c_str(), size.c_str());
        });
    }
}

static void buildViewport(Studio& s, DockPanel& panel) {
    Canvas& canvas = panel.add<Canvas>(Size::fill(), Size::fill());
    canvas.onPaint([&s](Canvas&, Frame& f, const Rect& r) { paintViewport(s, f, r); });
    s.viewport = &canvas;
}

static void buildInspector(Studio& s, DockPanel& panel) {
    ScrollView& scroll = panel.add<ScrollView>();
    Column& col = scroll.add<Column>(
        BoxStyle().width(Size::fill()).padX(12).padY(4));
    Inspector& inspector = col.add<Inspector>();

    const StudioObject& initial = s.objects[s.selected];

    InspectorGroup& transform = inspector.add<InspectorGroup>("Transform", true);
    s.position = &transform.add<PropVec>(
        "Position", initial.pos, PropOptions().step(0.05f).format("%.2f"));
    s.rotation = &transform.add<PropVec>(
        "Rotation", initial.rot, PropOptions().step(1.0f).format("%.0f"));

    s.position->onChange([&s](PropVec&, const std::vector<float>& v) {
        StudioObject& o = s.objects[s.selected];
        o.pos = v;
        studioLog(s, LogLevel::Debug, "%s position = (%.2f, %.2f, %.2f)",
                  o.name.c_str(), v[0], v[1], v[2]);
    });
    s.rotation->onChange([&s](PropVec&, const std::vector<float>& v) {
        StudioObject& o = s.objects[s.selected];
        o.rot = v;
        studioLog(s, LogLevel::Debug, "%s rotation = (%.0f, %.0f, %.0f)",
                  o.name.c_str(), v[0], v[1], v[2]);
    });

    InspectorGroup& material = inspector.add<InspectorGroup>("Material", true);
    std::vector<std::string> shaders(shader_names, shader_names + 4);
    s.shader = &material.add<PropEnum>("Shader", shaders, initial.shader);
    s.baseColor = &material.add<PropColor>("Base color", initial.color);
    s.roughness = &material.add<PropFloat>(
        "Roughness", initial.roughness, PropOptions().range(0.0f, 1.0f).step(0.01f));

    s.shader->onChange([&s](PropEnum&, int index) {
        s.objects[s.selected].shader = index;
        studioLog(s, LogLevel::Debug, "%s shader = %s",
                  s.objects[s.selected].name.c_str(), shader_names[index]);
    });
    s.baseColor->onChange([&s](PropColor&, Color) {
        studioLog(s, LogLevel::Debug, "%s base color changed",
                  s.objects[s.selected].name.c_str());
    });
    s.roughness->onChange([&s](PropFloat&, float v) {
        s.objects[s.selected].roughness = v;
        studioLog(s, LogLevel::Debug, "%s roughness = %.2f",
                  s.objects[s.selected].name.c_str(), v);
    });
}

/* ------------------------------------------------------------------------ */
/* Toolbar                                                                   */
/* ------------------------------------------------------------------------ */
static void buildToolbar(Studio& s, App& app, Toolbar& toolbar) {
    for (int i = 0; i < 5; ++i) {
        ToolButton& button = toolbar.add<ToolButton>("", panel_icons[i]);
        button.tooltip(panel_titles[i]).toggleable(true);
        const int index = i; /* C++11: capture a copy, not an init-capture. */
        button.onClick([&s, index](ToolButton& b) {
            s.panels[static_cast<std::size_t>(index)]->setOpen(b.toggled());
        });
        s.toggles.push_back(&button);
    }

    toolbar.add<ToolSeparator>();

    toolbar.add<ToolButton>("", CUI_ICON_PLAY)
        .tooltip("Run simulation")
        .onClick([&s](ToolButton&) {
            ++s.simulation_runs;
            studioLog(s, LogLevel::Warn,
                      "Physics step took 21.4 ms (budget 16.6 ms) - run %d", s.simulation_runs);
            studioLog(s, LogLevel::Info,
                      "Simulation %d finished, 31 cells streamed", s.simulation_runs);
        });

    toolbar.add<ToolButton>("", CUI_ICON_SAVE)
        .tooltip("Save layout (automatic)")
        .disabled();

    toolbar.add<ToolSpacer>();

    toolbar.add<ToolButton>("", CUI_ICON_MAXIMIZE_2)
        .tooltip("Full screen")
        .onClick([&app](ToolButton&) { toggleMaximize(app); });

    toolbar.add<ToolButton>("Reset layout", CUI_ICON_ROTATE_CCW)
        .onClick([&s](ToolButton&) { s.reset_layout = true; });
}

/* ------------------------------------------------------------------------ */
/* main                                                                      */
/* ------------------------------------------------------------------------ */
int main() {
    App app(AppConfig()
                .title("Studio - CUI++ Docking Workspace")
                .size(1440, 900)
                .minSize(640, 480)
                .theme(Theme::Light)
                .accent(Accent::Blue));

    Studio s;
    Window& win = app.window();

    Column& root = win.add<Column>(
        BoxStyle().width(Size::fill()).height(Size::fill()).bg(Color::background()));

    Toolbar& toolbar = root.add<Toolbar>();
    std::unique_ptr<StudioDockspace> dockPtr = make<StudioDockspace>(s);
    StudioDockspace& dock = *dockPtr;
    root.adopt(std::move(dockPtr));

    /* Build the five dock panels (in tab order). */
    for (int i = 0; i < 5; ++i) {
        DockPanel& panel = dock.add<DockPanel>(
            panel_titles[i], DockPanelOptions().icon(panel_icons[i]));
        s.panels.push_back(&panel);
        switch (i) {
            case 0: buildSceneTree(s, panel); break;
            case 1: buildAssets(s, panel);     break;
            case 2: buildViewport(s, panel);   break;
            case 3: panel.add<LogView>(s.log, LogOptions().width(Size::fill()).height(-1)); break;
            default: buildInspector(s, panel); break;
        }
    }

    buildToolbar(s, app, toolbar);

    /* Mixed mode: the retained tree paints first, an immediate pre-frame hook
     * updates state that must be visible in the very same frame, and the
     * post-frame hook reads back what CUI wrote during paint. */
    app.onPreFrame([&](Frame&) {
        /* Keep toolbar toggles in sync when a panel tab is closed by CUI. */
        for (std::size_t i = 0; i < s.toggles.size(); ++i)
            s.toggles[i]->setToggled(s.panels[i]->isOpen());
    });

    app.onFrame([&](Frame& f) {
        /* Clicking the viewport cycles the transform gizmo. */
        if (s.viewport && s.panels[2]->isOpen() && s.viewport->clicked()) {
            s.gizmo = (s.gizmo + 1) % 3;
            studioLog(s, LogLevel::Debug, "Viewport gizmo: %s", gizmo_names[s.gizmo]);
        }

        if (s.reset_layout) {
            s.reset_layout = false;
            const char* layout = f.viewportSize().x < 720 ? LAYOUT_NARROW : LAYOUT_DEFAULT;
            if (!dock.loadLayout(f, layout))
                studioLog(s, LogLevel::Error, "Could not reset the layout");
            else
                studioLog(s, LogLevel::Info, "Layout reset to default");
        }
    });

    return app.run();
}
