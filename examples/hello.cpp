/*
 * CUI++ example - "Hello, CUI++"
 * --------------------------------
 * Demonstrates the full CUI++ closed loop:
 *   - create an App with a fluent AppConfig (title / size / theme / accent)
 *   - build a retained widget tree (Window > Column > Card > widgets)
 *   - attach C++ callbacks with lambdas (Button / Toggle / Slider / TextInput)
 *   - keep state inside widgets and update a Label from a callback
 *   - react to a keyboard shortcut via the optional onFrame hook
 *   - switch theme at runtime and quit
 *
 * Compare with CUI's examples/hello.c: there `int clicks` and `bool
 * notifications` are loose locals in main(); here they live inside widgets.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main(void) {
    /* 1. Configure the app. CUI++ enums are strongly typed. */
    App app(AppConfig()
                .title("Hello, CUI++")
                .size(560, 540)
                .theme(Theme::Light)
                .accent(Accent::Blue));

    /* 2. The root Window, filled with a padded Column. */
    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(28).gap(14).width(Size::fill()).bg(Color::surfaceMuted()));

    /* 3. Header. */
    root.add<Heading>("Hello, CUI++", 1);
    root.add<SecondaryText>(
        "An OOP wrapper over CUI - pure C++11, no Qt required.");
    root.add<Separator>();

    /* 4. A card groups the interactive controls. */
    Card& card = root.add<Card>(20.0f);
    card.add<Label>("Interaction");

    /* Click count lives inside the Button; the Label is updated in the
     * callback. This is the retained-widget style CUI++ encourages. */
    Label& status = card.add<Label>("Button clicks: 0");
    Button& btn = card.add<Button>("Click me", ButtonStyle::Primary);
    btn.onClick([&](Button& b) {
        char buf[64];
        std::snprintf(buf, sizeof buf, "Button clicks: %d", b.clicks());
        status.setText(buf);
        std::printf("Button clicked %d times\n", b.clicks());
    });

    /* Toggle + CheckBox: bound bools stored in the widget objects. */
    Toggle& notifications = card.add<Toggle>("Notifications", true);
    notifications.onChange([](Toggle&, bool on) {
        std::printf("Notifications: %s\n", on ? "on" : "off");
    });
    card.add<CheckBox>("Join the beta program", false);

    /* Slider: bound float + change callback. */
    Slider& volume = card.add<Slider>("Volume", 60.0f, 0.0f, 100.0f, 1.0f, true);
    volume.onChange([](Slider&, float v) {
        std::printf("Volume: %.0f\n", v);
    });

    /* TextInput keeps its own UTF-8 buffer. */
    card.add<TextInput>("Your name", "Ada", 128);

    /* 5. Footer with actions. */
    Row& footer = root.add<Row>(BoxStyle().gap(12));
    footer.add<Button>("Apply", ButtonStyle::Secondary);
    footer.add<Button>("Quit", ButtonStyle::Danger)
        .onClick([&](Button&) { app.quit(); });

    root.add<MutedText>("Tip: press Ctrl/_cmd + D to toggle dark mode.");

    /* 6. Optional immediate-mode hook: keyboard shortcut + theme switch. */
    bool dark = false;
    app.onFrame([&](Frame& f) {
        if (f.shortcut(CUI_MOD_PRIMARY, CUI_KEY_D)) {
            dark = !dark;
            app.setTheme(dark ? Theme::Dark : Theme::Light);
        }
    });

    std::printf("CUI++ example starting (native backend resolves at runtime)\n");
    return app.run();
}
