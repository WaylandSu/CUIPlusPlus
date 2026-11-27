/*
 * CUI++ example - Charts & images
 * -------------------------------
 * Demonstrates line/bar/donut charts, sparkline, gauges, heatmap, treemap,
 * funnel, bar list, activity rings, scatter, candlestick and avatars.
 * Interactive charts report the clicked mark through onClick().
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Charts & images")
                .size(940, 1000)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(24).gap(14).width(Size::fill()).scrollY(true));

    root.add<Heading>("Charts & images", 1);
    Label& status = root.add<Label>("Click a chart mark to see its index");

    /* ---- Line & bar charts -------------------------------------------- */
    std::vector<float> a{3, 6, 4, 8, 7, 10};
    std::vector<float> b{2, 4, 5, 3, 6, 5};
    std::vector<std::string> months{"Jan", "Feb", "Mar", "Apr", "May", "Jun"};

    root.add<Heading>("Line chart", 3);
    LineChart& line = root.add<LineChart>(
        "trend",
        std::vector<Series>{Series("Revenue", a, Color::accent()), Series("Cost", b)},
        ChartOptions().height(200).labels(months).area().smooth().format("%.0f"));
    (void)line;

    root.add<Heading>("Bar chart", 3);
    root.add<BarChart>(
        "bars",
        std::vector<Series>{Series("Revenue", a), Series("Cost", b)},
        ChartOptions().height(200).labels(months).stacked());

    /* ---- Donut, sparkline, gauges ------------------------------------- */
    root.add<Heading>("Donut & gauges", 3);
    Row& gaugecol = root.add<Row>(BoxStyle().gap(24).width(Size::fill()));
    gaugecol.add<DonutChart>(
        "share",
        std::vector<float>{45, 30, 25},
        std::vector<std::string>{"A", "B", "C"},
        ChartOptions().width(Size::px(240)).height(200));
    Column& gauges = gaugecol.add<Column>(BoxStyle().gap(10));
    gauges.add<Gauge>("CPU", 0.68f, 110.0f);
    gauges.add<RadialGauge>(
        "load", 72.0f, 0.0f, 100.0f,
        RadialGaugeOptions().label("Load").unit("%").size(180.0f)
            .bands(std::vector<GaugeBand>{
                GaugeBand(60, Tone::Success), GaugeBand(85, Tone::Warning),
                GaugeBand(100, Tone::Danger)}));

    root.add<Text>("Sparkline", TextStyle().size(13.0f).color(Color::textSecondary()));
    root.add<Sparkline>(a, Size::px(220), 36.0f, Color::accent());

    /* ---- Heatmap & treemap -------------------------------------------- */
    root.add<Heading>("Heatmap & treemap", 3);
    Heatmap& heat = root.add<Heatmap>(
        "activity",
        std::vector<float>{1, 3, 2, 4, 5, 2, 3, 1, 4, 6, 5, 3},
        3, 4,
        HeatmapOptions().rowLabels({"Mon", "Tue", "Wed"})
            .colLabels({"9", "10", "11", "12"}));
    heat.onClick([&](Heatmap&, int i) {
        char buf[64];
        std::snprintf(buf, sizeof buf, "Heatmap cell %d clicked", i);
        status.setText(buf);
    });

    Treemap& tree = root.add<Treemap>(
        "sizes",
        std::vector<VizItem>{VizItem("src", 50), VizItem("docs", 25), VizItem("assets", 25)},
        TreemapOptions().height(160.0f));
    tree.onClick([&](Treemap&, int i) {
        char buf[64];
        std::snprintf(buf, sizeof buf, "Treemap item %d clicked", i);
        status.setText(buf);
    });

    /* ---- Funnel, bar list, rings -------------------------------------- */
    root.add<Heading>("Funnel, bar list & rings", 3);
    root.add<Funnel>(
        "funnel",
        std::vector<VizItem>{VizItem("Visits", 100), VizItem("Signups", 45), VizItem("Buyers", 12)});
    root.add<BarList>(
        "langs",
        std::vector<VizItem>{VizItem("C++", 62), VizItem("Rust", 24), VizItem("Go", 14)},
        BarListOptions().maxRows(5));
    root.add<ActivityRings>(
        "rings",
        std::vector<VizItem>{VizItem("Move", 0.8f), VizItem("Exercise", 0.5f), VizItem("Stand", 1.0f)},
        RingsOptions().size(150.0f).center("82%").legend(true));

    /* ---- Scatter & candlestick ---------------------------------------- */
    root.add<Heading>("Scatter & candlestick", 3);
    root.add<ScatterChart>(
        "points",
        std::vector<ScatterSeries>{
            ScatterSeries("group", std::vector<Vec2>{Vec2(1, 2), Vec2(2, 4), Vec2(3, 3), Vec2(4, 6)})},
        ScatterOptions().height(180.0f).xLabel("x").yLabel("y"));
    root.add<Candlestick>(
        "btc",
        std::vector<Candle>{Candle(100, 105, 98, 103, 120), Candle(103, 110, 101, 108, 150),
                            Candle(108, 112, 106, 109, 130)},
        CandlestickOptions().labels(std::vector<std::string>{"D1", "D2", "D3"}));

    /* ---- Avatars ------------------------------------------------------- */
    root.add<Heading>("Avatars", 3);
    Row& people = root.add<Row>(BoxStyle().gap(16).width(Size::fill()));
    people.add<Avatar>("Ada Lovelace", AvatarOptions().status("online"));
    people.add<Avatar>("Grace Hopper", AvatarOptions().status("busy").square());
    people.add<AvatarGroup>(
        std::vector<std::string>{"Alan Turing", "Linus Torvalds", "Barbara Liskov"}, 3, 28.0f);

    return app.run();
}
