/*
 * CUI++ example - Curve, gradient and timeline editors
 * ----------------------------------------------------
 * The three editors edit caller-owned arrays in place. CUI++ widgets keep
 * those arrays (and the timeline's parallel selection array) as members.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Visual editors")
                .size(900, 920)
                .accent(Accent::Green));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(10).width(Size::fill()).scrollY(true));

    root.add<Heading>("Curve, gradient and timeline editors", 1);
    Label& status = root.add<Label>("Drag keys, stops and clips");

    /* ---- curve editor -------------------------------------------------- */
    root.add<Heading>("Easing curve", 3);
    std::vector<CurveKey> keys;
    keys.push_back(CurveKey(0.0f, 0.0f));
    keys.push_back(CurveKey(0.42f, 0.15f, CurveMode::Smooth));
    keys.push_back(CurveKey(1.0f, 1.0f, CurveMode::Linear));
    CurveEditor& curve = root.add<CurveEditor>(keys,
        CurveEditorOptions().width(Size::fill()).height(180.0f)
                            .labels("Time", "Value").playhead(0.35f), 8);
    curve.onChange([&](CurveEditor&, const CurveEditorResult& r) {
        if (r.added() >= 0) status.setText("Curve key added");
        else if (r.removed() >= 0) status.setText("Curve key removed");
        else status.setText("Curve changed");
    });
    Label& curveReadout = root.add<Label>("");

    /* ---- gradient editor ----------------------------------------------- */
    root.add<Heading>("Color ramp", 3);
    std::vector<GradientStop> stops;
    stops.push_back(GradientStop(0.0f, Color::rgb(0x1E293B)));
    stops.push_back(GradientStop(0.5f, Color::rgb(0x38BDF8)));
    stops.push_back(GradientStop(1.0f, Color::rgb(0xF8FAFC)));
    GradientEditor& gradient = root.add<GradientEditor>(stops,
        GradientEditorOptions().width(Size::fill()).height(32.0f), 8);
    gradient.onChange([&](GradientEditor&, const GradientEditorResult&) {
        status.setText("Gradient stop changed");
    });
    Label& gradientReadout = root.add<Label>("");

    /* ---- timeline editor ----------------------------------------------- */
    root.add<Heading>("Animation timeline", 3);
    TimelineTrack rotation("Rotation", std::string(), 0, 16, 8);
    rotation.addKey(CurveKey(0.0f, 0.0f));
    rotation.addKey(CurveKey(2.0f, 30.0f));
    rotation.addKey(CurveKey(4.0f, 0.0f));
    TimelineTrack audio("Audio", std::string(), 0, 8, 8);
    audio.addClip(TimelineClip("theme.wav", 0.0f, 3.5f));
    std::vector<TimelineTrack> tracks;
    tracks.push_back(std::move(rotation));
    tracks.push_back(std::move(audio));
    TimelineEditor& timeline = root.add<TimelineEditor>(std::move(tracks),
        TimelineEditorOptions().range(0.0f, 5.0f).fps(24.0f)
                               .ruler(TimelineRuler::Seconds)
                               .height(220.0f).toggles());
    timeline.onChange([&](TimelineEditor&, const TimelineEditorResult& r) {
        if (r.playToggled()) status.setText("Play toggled");
        else if (r.timeChanged()) status.setText("Playhead moved");
        else if (r.changed()) status.setText("Timeline edited");
    });

    root.add<Button>("Add curve key", ButtonStyle::Secondary).onClick([&](Button&) {
        if (curve.addKey(CurveKey(0.7f, 0.5f))) status.setText("Curve key added");
    });
    root.add<Button>("Advance playhead", ButtonStyle::Secondary).onClick([&](Button&) {
        timeline.setTime(timeline.time() + 0.25f);
        status.setText("Playhead advanced");
    });

    app.onFrame([&](Frame&) {
        char msg[96];
        std::snprintf(msg, sizeof msg, "curve(0.5) = %.3f", curve.eval(0.5f));
        curveReadout.setText(msg);
        std::snprintf(msg, sizeof msg, "ramp(0.25) = 0x%08X",
                      gradient.eval(0.25f).rgbHex());
        gradientReadout.setText(msg);
    });

    return app.run();
}
