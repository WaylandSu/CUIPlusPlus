/*
 * CUI++ example - Profiling and timing views
 * ------------------------------------------
 * Flame graph, trace viewer, stack trace, network waterfall, editable event
 * track and time histogram. Each widget owns its data arrays and view state.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Profiling views")
                .size(900, 980)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(10).width(Size::fill()).scrollY(true));

    root.add<Heading>("Profiling and timing views", 1);
    root.add<SecondaryText>(
        "Zoom the flame graph / trace, click the waterfall, drag events on the track.");
    Label& status = root.add<Label>("No profiling event yet");

    /* ---- flame graph --------------------------------------------------- */
    root.add<Heading>("Flame graph", 3);
    std::vector<FlameSpan> spans;
    spans.push_back(FlameSpan("main", 0.0, 1.0, 0));
    spans.push_back(FlameSpan("render", 0.1, 0.75, 1));
    spans.push_back(FlameSpan("layout", 0.12, 0.4, 2));
    spans.push_back(FlameSpan("paint", 0.42, 0.7, 2));
    spans.push_back(FlameSpan("idle", 0.78, 0.98, 1));
    FlameGraph& flame = root.add<FlameGraph>(spans,
        FlameOptions().width(Size::fill()).height(160.0f));
    flame.onEvent([&](FlameGraph&, const FlameResult& r) {
        if (r.selectionChanged()) status.setText("Flame span selected");
        if (r.viewChanged()) status.setText("Flame view changed");
    });

    /* ---- trace viewer -------------------------------------------------- */
    root.add<Heading>("Trace viewer", 3);
    std::vector<TraceTrack> tracks;
    tracks.push_back(TraceTrack("main"));
    tracks.push_back(TraceTrack("worker"));
    std::vector<TraceSpan> tspans;
    tspans.push_back(TraceSpan("frame", 0.0, 0.8, 0, 0));
    tspans.push_back(TraceSpan("update", 0.05, 0.3, 0, 1));
    tspans.push_back(TraceSpan("decode", 0.1, 0.6, 1, 0));
    std::vector<TraceMarker> markers;
    markers.push_back(TraceMarker("VSync", 0.25, Tone::Info));
    TraceViewWidget& trace = root.add<TraceViewWidget>(tracks, tspans,
        TraceOptions().width(Size::fill()).height(180.0f).markers(markers));
    trace.onEvent([&](TraceViewWidget&, const TraceResult& r) {
        if (r.selectionChanged()) status.setText("Trace span selected");
    });

    /* ---- stack trace --------------------------------------------------- */
    root.add<Heading>("Stack trace", 3);
    std::vector<std::string> src;
    src.push_back("void render() {");
    src.push_back("  draw_scene();  // <- here");
    src.push_back("}");
    std::vector<StackFrame> frames;
    frames.push_back(StackFrame("draw_scene", "src/render.cpp", 42, 3, false, src, 40));
    frames.push_back(StackFrame("render", "src/render.cpp", 61, 1));
    frames.push_back(StackFrame("main", "src/app.cpp", 12, 1));
    StackTrace& stack = root.add<StackTrace>(frames,
        StackTraceOptions().width(Size::fill()).title("RenderError")
            .message("Scene graph is empty").lang("cpp"));
    stack.onClick([&](StackTrace&, int idx) {
        char msg[64];
        std::snprintf(msg, sizeof msg, "Stack frame %d opened", idx);
        status.setText(msg);
    });

    /* ---- waterfall ----------------------------------------------------- */
    root.add<Heading>("Network waterfall", 3);
    std::vector<NetRequest> requests;
    requests.push_back(NetRequest("/index.html", "GET", 200, "document", 12000, 0.0,
                                  0.005, 0.01, 0.02, 0.01, 0.08, 0.03));
    requests.push_back(NetRequest("/app.js", "GET", 200, "script", 84000, 0.12,
                                  0.002, 0.008, 0.015, 0.01, 0.06, 0.05));
    requests.push_back(NetRequest("/logo.png", "GET", 404, "image", 0, 0.21,
                                  0.001, 0.006, 0.012, 0.008, 0.02, 0.01));
    Waterfall& waterfall = root.add<Waterfall>(requests,
        WaterfallOptions().width(Size::fill()).height(150.0f).marks(0.18, 0.34));
    waterfall.onEvent([&](Waterfall&, const WaterfallResult& r) {
        if (r.clicked() >= 0) {
            char msg[64];
            std::snprintf(msg, sizeof msg, "Request %d selected", r.clicked());
            status.setText(msg);
        }
    });

    /* ---- event track --------------------------------------------------- */
    root.add<Heading>("Event track", 3);
    std::vector<double> events;
    events.push_back(2.0); events.push_back(8.5); events.push_back(15.0);
    EventTrack& track = root.add<EventTrack>(events, 0.0, 24.0,
        EventTrackOptions().width(Size::fill()).step(0.5).units(AxisUnits::Hours));
    track.onEvent([&](EventTrack&, const EventTrackResult& r) {
        if (r.added() >= 0) status.setText("Event added");
        else if (r.removed() >= 0) status.setText("Event removed");
    });

    /* ---- time histogram ------------------------------------------------ */
    root.add<Heading>("Time histogram", 3);
    std::vector<float> errs, warns, infos;
    for (int i = 0; i < 12; ++i) {
        errs.push_back(static_cast<float>(i % 3));
        warns.push_back(static_cast<float>((i + 1) % 4));
        infos.push_back(static_cast<float>(4 + i % 5));
    }
    std::vector<HistogramSeries> series;
    series.push_back(HistogramSeries("error", errs, Tone::Danger));
    series.push_back(HistogramSeries("warn", warns, Tone::Warning));
    series.push_back(HistogramSeries("info", infos, Tone::Info));
    TimeHistogram& hist = root.add<TimeHistogram>(0.0, 60.0, 12, series,
        TimeHistogramOptions().width(Size::fill()).height(130.0f));
    hist.onEvent([&](TimeHistogram&, const TimeHistogramResult&) {
        status.setText("Histogram range selected");
    });

    return app.run();
}
