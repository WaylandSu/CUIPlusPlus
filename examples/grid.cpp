/*
 * CUI++ example - Data grid & file dialogs
 * ----------------------------------------
 * Virtualized data grid, tree table, tree cell, filter bar, path bar with
 * per-segment menus, a CUI-drawn file browser and open/save picker.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Data grid & files")
                .size(960, 1000)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(24).gap(12).width(Size::fill()).scrollY(true));

    root.add<Heading>("Data grid & file dialogs", 1);
    Label& status = root.add<Label>("Interact with the controls below");

    std::vector<std::string> names{"Ada", "Grace", "Linus", "Barbara", "Dennis"};

    /* ---- Data grid ----------------------------------------------------- */
    root.add<Heading>("Data grid", 3);
    DataGrid& grid = root.add<DataGrid>(
        "people",
        std::vector<GridColumn>{
            GridColumn("Name", 160, TextAlign::Start, true),
            GridColumn("Role", 200, TextAlign::Start, false, false, 1),
            GridColumn("City", 140)},
        static_cast<int>(names.size()),
        GridOptions().height(Size::px(180)).striped().rowHeight(32));
    grid.selectable(static_cast<int>(names.size())).sortable();
    grid.onBuild([&](DataGrid&, Frame& f, int row) {
        f.dataGridCellText(names[static_cast<std::size_t>(row)].c_str());
        f.dataGridCellText("Engineer");
        f.dataGridCellText("Remote");
    });
    grid.onRowClick([&](DataGrid&, int row) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Selected row %d", row);
        status.setText(buf);
    });
    grid.onSort([&](DataGrid&, const SortState& s) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Sort by column %d (%s)", s.column(),
                      s.descending() ? "desc" : "asc");
        status.setText(buf);
    });

    /* ---- Tree table ---------------------------------------------------- */
    root.add<Heading>("Tree table", 3);
    /* Flat linked nodes: two top-level folders and their children.
     * Node 0 -> children 2, 3 ; node 1 -> child 4. */
    root.add<TreeTable>(
        "tree", std::vector<GridColumn>{GridColumn("Name", 260), GridColumn("Kind", 120)},
        std::vector<TreeTableNode>{
            TreeTableNode(-1, 2, 1, true, true),   // 0: src (open)
            TreeTableNode(-1, 4, -1, true, false), // 1: docs (closed)
            TreeTableNode(0, -1, 3),               // 2: main.cpp
            TreeTableNode(0, -1, -1),              // 3: util.cpp
            TreeTableNode(1, -1, -1)               // 4: readme.md
        },
        TreeTableOptions().height(Size::px(180)).guides())
        .onBuild([](TreeTable& t, Frame& f, int node) {
            const char* labels[] = {"src", "docs", "main.cpp", "util.cpp", "readme.md"};
            t.treeTableName(f, node, labels[node], node < 2 ? "folder" : "file");
            f.dataGridCellText(node < 2 ? "Folder" : "File");
        });

    /* ---- Tree cell (inside a row) -------------------------------------- */
    root.add<Heading>("Tree cell", 3);
    root.add<TreeCell>("src", 0, true, true);

    /* ---- Filter bar ---------------------------------------------------- */
    root.add<Heading>("Filter bar", 3);
    FilterBar& filters = root.add<FilterBar>(
        std::vector<FilterField>{
            FilterField("Role", {"Engineer", "Designer", "Manager"}, "user"),
            FilterField("City", {"Remote", "Onsite"}, "pin")});
    filters.onChange([&](FilterBar&) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Filter: %s (role=%u)",
                      filters.search().c_str(), filters.mask(0));
        status.setText(buf);
    });

    /* ---- Path bar ------------------------------------------------------ */
    root.add<Heading>("Path bar", 3);
    PathBar& path = root.add<PathBar>(std::vector<std::string>{"C:", "Users", "Ada", "src"},
                                      PathBarOptions().icon("folder").menus());
    path.onClick([&](PathBar&, const PathBarResult& r) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Path segment %d", r.clicked());
        status.setText(buf);
    });
    PathBarMenu& menu = path.add<PathBarMenu>(2);
    menu.add<MenuItem>("Projects").onClick([&](MenuItem&) {
        status.setText("Opened Projects");
    });

    /* ---- File browser -------------------------------------------------- */
    root.add<Heading>("File browser", 3);
    FileBrowser& browser = root.add<FileBrowser>(
        ".", FileBrowserOptions().height(Size::px(220)).filter("*.cpp;*.h"));
    browser.onChange([&](FileBrowser&, const FileBrowserResult& r) {
        if (r.hasPicked()) status.setText("Picked: " + r.picked());
        else if (r.navigated()) status.setText("Browsing: " + browser.path());
    });

    /* ---- File picker --------------------------------------------------- */
    root.add<Heading>("File picker", 3);
    FilePicker& picker = root.add<FilePicker>(
        FilePickerOptions().title("Open C++ source").filter("*.cpp;*.h").filterLabel("C++ files"));
    root.add<Button>("Open file...", ButtonStyle::Outline)
        .onClick([&](Button&) { picker.openDialog(); });
    picker.onPick([&](FilePicker&, const std::string& path) {
        status.setText("Chosen: " + path);
    });

    return app.run();
}
