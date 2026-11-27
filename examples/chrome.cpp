/*
 * CUI++ example - App chrome
 * --------------------------
 * Toolbar with icon/toggle tools, a status bar (text, clickable item,
 * progress), editor-style document tabs, an IDE dockspace with panels,
 * a user account menu, a floating speed dial and theme controls.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - App chrome")
                .size(1000, 760)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(16).gap(10).width(Size::fill()).height(Size::fill()));

    root.add<Heading>("App chrome", 1);
    Label& status = root.add<Label>("Try the toolbar, tabs, dock and theme controls");

    /* ---- Toolbar ------------------------------------------------------- */
    Toolbar& toolbar = root.add<Toolbar>(ToolbarOptions().noBorder());
    ToolButton& bold = toolbar.add<ToolButton>(
        "Bold", "bold", ToolOptions().tooltip("Bold").shortcut("Ctrl B"));
    bold.toggleable(false).onClick([&](ToolButton& b) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Bold %s", b.toggled() ? "on" : "off");
        status.setText(buf);
    });
    toolbar.add<ToolButton>("Save", "save", ToolOptions().tooltip("Save").shortcut("Ctrl S"))
        .onClick([&](ToolButton&) { status.setText("Saved"); });
    toolbar.add<ToolSeparator>();
    toolbar.add<ToolButton>("Disabled", "x", ToolOptions().tooltip("Disabled").disabled());
    toolbar.add<ToolSpacer>();
    toolbar.add<ToolButton>("Help", "help", ToolOptions().tooltip("Help"))
        .onClick([&](ToolButton&) { status.setText("Help"); });

    /* ---- Document tabs ------------------------------------------------- */
    root.add<Heading>("Document tabs", 3);
    DocTabs& tabs = root.add<DocTabs>(
        std::vector<DocTab>{
            DocTab("main.cpp", "cpp", "Main source"),
            DocTab("app.h##header", "h", "Header", true),
            DocTab("README.md", "md", "Docs")},
        DocTabsOptions().shortcuts());
    tabs.onChange([&](DocTabs& t, const DocTabsResult& r) {
        char buf[100];
        if (r.hasClose()) {
            std::snprintf(buf, sizeof buf, "Close tab %d (%zu left)",
                          r.close(), t.tabs().size());
        } else if (r.hasMove()) {
            std::snprintf(buf, sizeof buf, "Move tab %d -> %d",
                          r.moveFrom(), r.moveTo());
        } else {
            std::snprintf(buf, sizeof buf, "Active tab %d", t.selected());
        }
        status.setText(buf);
    });

    /* ---- Dockspace ----------------------------------------------------- */
    root.add<Heading>("Dockspace", 3);
    Dockspace& dock = root.add<Dockspace>(
        "main",
        DockspaceOptions()
            .layout("dock1 h0.28([Explorer],[Editor,Console])")
            .height(Size::px(300)));

    DockPanel& explorer = dock.add<DockPanel>("Explorer", DockPanelOptions().icon("folder"), true);
    explorer.add<Label>("project/");
    explorer.add<SecondaryText>("  main.cpp");
    explorer.add<SecondaryText>("  app.h");

    DockPanel& editor = dock.add<DockPanel>("Editor", DockPanelOptions().icon("file"), true);
    editor.add<Code>("int main() { return 0; }");

    DockPanel& console = dock.add<DockPanel>("Console", DockPanelOptions().icon("terminal"), true);
    console.add<MutedText>("Ready.");

    /* ---- Status bar ---------------------------------------------------- */
    StatusBar& statusbar = root.add<StatusBar>(StatusBarOptions());
    statusbar.add<StatusText>("All checks passed",
                              StatusItemOptions().icon("check").tone(Tone::Success));
    statusbar.add<StatusSpacer>();
    statusbar.add<StatusItem>("UTF-8", StatusItemOptions().tooltip("File encoding"))
        .onClick([&](StatusItem&) { status.setText("Encoding: UTF-8"); });
    statusbar.add<StatusProgress>(0.75f,
                                   StatusProgressOptions().label("Sync").width(80));

    /* ---- User menu, speed dial, theme --------------------------------- */
    root.add<Heading>("Chrome extras", 3);
    Row& extras = root.add<Row>(BoxStyle().gap(16).align(Align::Start));

    UserMenu& user = extras.add<UserMenu>(
        "Ada Lovelace",
        UserMenuOptions().detail("ada@example.com").status("online").placement(Placement::BottomEnd));
    user.add<MenuItem>("Profile").onClick([&](MenuItem&) { status.setText("Profile"); });
    user.add<MenuItem>("Sign out").onClick([&](MenuItem&) { status.setText("Signed out"); });

    ThemeSwitcher& theme = extras.add<ThemeSwitcher>(0, true);
    theme.onChange([&](ThemeSwitcher&, int mode) {
        char buf[60];
        std::snprintf(buf, sizeof buf, "Theme mode %d", mode);
        status.setText(buf);
    });
    extras.add<ThemeToggle>().onClick([&](ThemeToggle&) { status.setText("Theme toggled"); });

    SpeedDial& dial = extras.add<SpeedDial>(
        "actions",
        std::vector<SpeedAction>{
            SpeedAction("plus", "New file"),
            SpeedAction("folder", "New folder"),
            SpeedAction("upload", "Upload")},
        SpeedDialOptions().icon("plus").placement(Placement::TopEnd).tooltip("Actions"));
    dial.onClick([&](SpeedDial&, int index) {
        char buf[60];
        std::snprintf(buf, sizeof buf, "Speed action %d", index);
        status.setText(buf);
    });

    return app.run();
}
