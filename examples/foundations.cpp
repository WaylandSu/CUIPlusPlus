/*
 * CUI++ example - Fonts, theme and localization
 * ----------------------------------------------
 * Shows the foundation services: query the frame/context, load a font (from
 * a file when available, otherwise use the built-in roles), customize the
 * live theme, and switch the localization table used by calendars.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Foundations")
                .size(760, 720)
                .accent(Accent::Blue));

    /* Localization: App owns the table so the pointer CUI keeps stays valid.
     * A partial table is fine - missing entries fall back to English. */
    Strings zh;
    std::vector<std::string> months;
    const char* mnames[] = {"一月", "二月", "三月", "四月", "五月", "六月",
                            "七月", "八月", "九月", "十月", "十一月", "十二月"};
    for (int i = 0; i < 12; ++i) months.push_back(mnames[i]);
    std::vector<std::string> weekdays;
    const char* wnames[] = {"星期一", "星期二", "星期三", "星期四", "星期五", "星期六", "星期日"};
    for (int i = 0; i < 7; ++i) weekdays.push_back(wnames[i]);
    zh.months(months).weekdays(weekdays).today("今天");
    app.setStrings(zh);

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(10).width(Size::fill()).scrollY(true));

    root.add<Heading>("Fonts, theme and localization", 1);
    Label& status = root.add<Label>("Foundations ready");

    /* Built-in fonts are always valid; a custom file is loaded once when
     * present (font loading is a context service, so it happens onFrame). */
    std::string fontPath;
#if defined(_WIN32)
    fontPath = "C:/Windows/Fonts/segoeui.ttf";
#else
    fontPath = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
#endif

    root.add<Button>("Dark theme", ButtonStyle::Secondary).onClick([&](Button&) {
        app.setTheme(app.themeMode() == Theme::Dark ? Theme::Light : Theme::Dark);
        status.setText("Theme toggled");
    });
    root.add<Button>("Next accent", ButtonStyle::Secondary).onClick([&](Button&) {
        app.setAccent(app.accent() == Accent::Rose ? Accent::Violet : Accent::Rose);
        status.setText("Accent changed");
    });
    root.add<Button>("Restore English", ButtonStyle::Secondary).onClick([&](Button&) {
        app.clearStrings();
        status.setText("Localization cleared");
    });

    /* A calendar displays the localized month/weekday names. */
    root.add<Heading>("Localized month (Chinese)", 3);
    std::vector<MonthEvent> events;
    root.add<MonthCalendar>(Date(), events);

    app.onFrame([&](Frame& f) {
        /* Load a custom font exactly once (frameCount starts at 1). */
        if (f.frameCount() == 1) {
            Font custom = f.fontLoadFile(fontPath);
            if (custom.valid()) {
                f.fontSetRole(FontRole::Body, custom);
                Font mono = Font::role(FontRole::Mono);
                f.fontAddFallback(custom, mono);
                status.setText("Custom font loaded from file");
            } else {
                status.setText("Using built-in fonts (no file found)");
            }

            /* Customize the live theme once. */
            ThemeStyle t = f.theme();
            if (t.valid()) {
                t.radius(12.0f, 16.0f, 20.0f).fontScale(1.05f).motion(1.0f);
            }
        }

        char msg[160];
        std::snprintf(msg, sizeof msg,
                      "frame=%llu theme=%s accent=%s fps_dt=%.3f mods=%d wake=%.1f",
                      static_cast<unsigned long long>(f.frameCount()),
                      f.themeMode() == Theme::Dark ? "dark" : "light",
                      Frame::accentName(f.accent()).c_str(),
                      f.deltaTime(), f.keyMods(), f.nextWakeup());
        status.setText(msg);
    });

    return app.run();
}
