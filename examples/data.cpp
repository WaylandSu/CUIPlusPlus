/*
 * CUI++ example - Data display
 * ----------------------------
 * Demonstrates accordions, tree nodes, list items, a virtual list, a table
 * with sortable headers and custom cells, plus timeline / empty state.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Data display")
                .size(900, 980)
                .accent(Accent::Green));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(24).gap(12).width(Size::fill()).scrollY(true));

    root.add<Heading>("Data display", 1);
    Label& status = root.add<Label>("Nothing selected yet");

    /* ---- Accordion ----------------------------------------------------- */
    Accordion& details = root.add<Accordion>("Details", true);
    details.add<SecondaryText>("Accordion content animates when opened.");
    details.onToggle([&](Accordion&, bool open) {
        status.setText(open ? "Details opened" : "Details closed");
    });

    /* ---- Tree ---------------------------------------------------------- */
    TreeNode& src = root.add<TreeNode>("src", true);
    src.onToggle([&](TreeNode&, bool open) {
        status.setText(open ? "src expanded" : "src collapsed");
    });
    TreeNode& main = src.add<TreeNode>("main.cpp", false, TreeOptions().leaf());
    main.onClick([&](TreeNode&) { status.setText("Opened main.cpp"); });
    src.add<TreeNode>("include", true).add<TreeNode>("api.h", false, TreeOptions().leaf());

    /* ---- List item ----------------------------------------------------- */
    ListItem& mail = root.add<ListItem>(
        "Inbox", ListItemOptions().subtitle("Design review notes").trailing("2m"));
    mail.onSelect([&](ListItem&) { status.setText("Inbox selected"); });

    /* ---- Virtual list: 1000 rows, only the visible ones are built ------ */
    VirtualList& rows = root.add<VirtualList>("rows", 1000, 34.0f, Size::px(180));
    rows.onBuild([&](Frame& f, int i) {
        char buf[64];
        std::snprintf(buf, sizeof buf, "Row %d", i);
        f.text(buf);
    });

    /* ---- Table --------------------------------------------------------- */
    Table& table = root.add<Table>(
        "files",
        std::vector<TableColumn>{
            TableColumn("Name", Size::grow(2), TextAlign::Start, true),
            TableColumn("Size", Size::px(90), TextAlign::Right, true),
            TableColumn("Kind", Size::px(100))
        },
        TableOptions().striped().compact().height(Size::px(210)).selectable());
    table.onSort([&](Table&, int col, bool desc) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Sorted by column %d (%s)", col, desc ? "desc" : "asc");
        status.setText(buf);
    });

    TableRow& r1 = table.add<TableRow>();
    r1.cell("main.cpp"); r1.cell("12 KB"); r1.cell("C++");
    r1.onClick([&](TableRow&) { status.setText("main.cpp row clicked"); });
    TableRow& r2 = table.add<TableRow>();
    r2.cell("README.md"); r2.cell("3 KB"); r2.cell("Markdown");
    TableRow& r3 = table.add<TableRow>();
    r3.cell("Enabled");
    r3.cellWidget<CheckBox>("On", true);
    r3.cell("bool");

    /* ---- Timeline & empty state ---------------------------------------- */
    root.add<TimelineItem>(
        "Committed", TimelineOptions().time("2h ago")
                         .description("Refactor data display widgets")
                         .tone(Tone::Success));
    EmptyState& empty = root.add<EmptyState>(
        "No results", EmptyOptions().description("Try a different search.").action("Clear"));
    empty.onAction([&](EmptyState&) { status.setText("Filters cleared"); });

    root.add<MutedText>("Press Q to quit");
    app.onFrame([&](Frame& f) {
        if (f.shortcut(0, CUI_KEY_Q)) app.quit();
    });
    return app.run();
}
