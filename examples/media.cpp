/*
 * CUI++ example - Media / playback widgets
 * ----------------------------------------
 * Waveform with seek, now-playing card with transport events, level meter
 * with peak hold and clip light, scrub field, usage meter, readout and an
 * uptime status page. All values are owned by the widgets.
 */
#include <cui++/cui++.hpp>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Media & playback")
                .size(860, 900)
                .accent(Accent::Violet));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(10).width(Size::fill()).scrollY(true));

    root.add<Heading>("Media and playback", 1);
    root.add<SecondaryText>(
        "Drag the waveform or scrub field; use the player buttons and clip light.");
    Label& status = root.add<Label>("No player event yet");

    /* ---- waveform ------------------------------------------------------ */
    root.add<Heading>("Waveform", 3);
    std::vector<float> peaks;
    for (int i = 0; i < 96; ++i) {
        float t = static_cast<float>(i) / 96.0f;
        peaks.push_back(0.25f + 0.6f * t * (1.0f - 0.5f * t) *
                        (0.7f + 0.3f * std::sin(static_cast<float>(i) * 0.7f)));
    }
    Waveform& wave = root.add<Waveform>(peaks, 0.15f,
        WaveformOptions().width(Size::fill()).height(56.0f).bar(4.0f).gap(2.0f));
    wave.onSeek([&](Waveform&, float p) {
        char msg[64];
        std::snprintf(msg, sizeof msg, "Seek to %.0f%%", p * 100.0f);
        status.setText(msg);
    });

    /* ---- now playing --------------------------------------------------- */
    root.add<Heading>("Now playing", 3);
    NowPlaying& player = root.add<NowPlaying>(
        NowPlayingState("Midnight Drive", "CUI++ Radio", 42.0f, 214.0f, false),
        NowPlayingOptions().width(Size::px(360.0f)));
    player.onAction([&](NowPlaying&, int flags) {
        if (hasPlayerAction(flags, PlayerAction::Toggle))
            status.setText(player.state().playing() ? "Playing" : "Paused");
        if (hasPlayerAction(flags, PlayerAction::Prev)) status.setText("Previous track");
        if (hasPlayerAction(flags, PlayerAction::Next)) status.setText("Next track");
        if (hasPlayerAction(flags, PlayerAction::Seek)) {
            char msg[64];
            std::snprintf(msg, sizeof msg, "Player seek to %.1fs", player.state().position());
            status.setText(msg);
        }
    });

    /* ---- level meter --------------------------------------------------- */
    root.add<Heading>("Level meter", 3);
    float t = 0.0f;
    LevelMeter& meter = root.add<LevelMeter>(
        std::vector<float>{0.72f, 0.68f},
        LevelMeterOptions().length(180.0f).thickness(7.0f).scale().segmented());
    meter.onClipCleared([&](LevelMeter&) { status.setText("Clip light cleared"); });
    app.onFrame([&](Frame&) {
        t += 0.08f;
        std::vector<float> levels;
        levels.push_back(0.62f + 0.28f * std::sin(t));
        levels.push_back(0.58f + 0.30f * std::sin(t * 0.83f + 1.0f));
        meter.setLevels(levels);
    });

    /* ---- scrub field --------------------------------------------------- */
    root.add<Heading>("Scrub value", 3);
    Scrub& scrub = root.add<Scrub>("Gain", 12.0f, -60.0f, 12.0f,
        ScrubOptions().step(0.5f).format("%.1f").suffix(" dB").width(Size::px(200.0f)));
    scrub.onChange([&](Scrub&, float v) {
        char msg[64];
        std::snprintf(msg, sizeof msg, "Gain %.1f dB", v);
        status.setText(msg);
    });

    /* ---- usage meter & readout ----------------------------------------- */
    root.add<Heading>("Usage meter", 3);
    Meter& usage = root.add<Meter>("Storage", 68.0f, 100.0f, "GB");
    (void)usage;
    root.add<Readout>("Latency", "42",
        ReadoutOptions().unit("MS").detail("under the 50 MS line")
            .size(ControlSize::Large).tone(Tone::Success));

    /* ---- uptime status page -------------------------------------------- */
    root.add<Heading>("Uptime", 3);
    std::vector<float> apiDays, webDays;
    for (int i = 0; i < 30; ++i) {
        apiDays.push_back(i == 7 ? 0.91f : 0.995f + 0.004f * std::sin(static_cast<float>(i)));
        webDays.push_back(i == 19 ? -1.0f : 0.999f);
    }
    std::vector<UptimeService> services;
    services.push_back(UptimeService("API", apiDays));
    services.push_back(UptimeService("Web", webDays));
    Uptime& uptime = root.add<Uptime>(services,
        UptimeOptions().width(Size::fill()).lastDay(Date::today()));
    uptime.onHover([&](Uptime&, int s, int d) {
        if (s >= 0 && d >= 0) {
            char msg[64];
            std::snprintf(msg, sizeof msg, "Uptime: service %d, day %d", s, d);
            status.setText(msg);
        }
    });

    return app.run();
}
