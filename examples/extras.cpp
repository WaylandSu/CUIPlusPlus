/*
 * CUI++ example - Extra tools: dot chart, dock, tiles, avatar upload
 * -------------------------------------------------------------------
 * Small utilities that were left over: the dot-matrix chart, the macOS-style
 * icon dock, large control tiles, avatar upload, plus reading log lines back
 * from a LogBuffer and formatted table cells.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Extra tools")
                .size(780, 720)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(10).width(Size::fill()).scrollY(true));

    root.add<Heading>("Dot chart / dock / tiles / avatar", 1);
    Label& status = root.add<Label>("Ready");

    /* Dot chart: three samples with a readout and an accent series. */
    std::vector<DotSeries> series;
    series.push_back(DotSeries(std::vector<float>{3, 7, 5}, "mg", true));
    DotChart& dots = root.add<DotChart>("dots", series, 3,
        DotChartOptions().height(180).unit("MG").format("%.0f"));
    dots.onClick([&](DotChart&, const DotChartResult& r) {
        char buf[128];
        std::snprintf(buf, sizeof buf, "Dot clicked: sample=%d x=%.1f value=%.1f",
                      r.hovered(), r.x(), r.value());
        status.setText(buf);
    });

    /* Control tile toggles its own bool. */
    ControlTile& wifi = root.add<ControlTile>("Wi-Fi", true,
        TileOptions().icon("wifi").detail("Connected"));
    wifi.onChange([&](ControlTile&, bool on) {
        status.setText(on ? "Wi-Fi on" : "Wi-Fi off");
    });

    /* Icon dock with a separator and a badge. */
    Dock& dock = root.add<Dock>("dock", 48.0f, 1.5f);
    DockItemOptions running;
    running.running(true).badge(3);
    dock.add("home", "Home", running)
        .add("mail", "Mail")
        .separator()
        .add("gear", "Settings");
    dock.onClick([&](Dock&, int i) {
        char buf[64]; std::snprintf(buf, sizeof buf, "Dock item %d clicked", i);
        status.setText(buf);
    });

    /* Avatar with upload affordance. */
    AvatarUpload& avatar = root.add<AvatarUpload>("avatar", "Ada", 40.0f);
    avatar.onClick([&](AvatarUpload&, int) { status.setText("Avatar clicked"); });

    /* LogBuffer: append a few lines and read them back as owned LogLine. */
    root.add<Heading>("Log line readback", 3);
    std::shared_ptr<LogBuffer> log(new LogBuffer(64, 4096));
    log->append(LogLevel::Info, "started");
    log->append(LogLevel::Warn, "temperature high");
    Label& logLabel = root.add<Label>("");
    std::vector<LogLine> lines = log->lines();
    char logmsg[256];
    std::snprintf(logmsg, sizeof logmsg, "%d log lines, first=\"%s\"",
                  (int)lines.size(), lines.empty() ? "" : lines[0].text().c_str());
    logLabel.setText(logmsg);

    /* A tiny table whose cell uses the printf-style helper. */
    root.add<Heading>("Formatted table cell", 3);
    app.onFrame([&](Frame& f) {
        cui_table_column cols[1];
        cols[0] = cui_table_column();
        cols[0].title = "Value";
        TableScope table(f.native(), "extras-table", cols, 1, cui_table_opts());
        if (table.open()) {
            if (f.tableRow(false)) {
                f.tableCell();
                f.tableCellTextf("row %d", 1);
            }
        }
    });

    return app.run();
}
