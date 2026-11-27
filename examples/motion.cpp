/*
 * CUI++ example - Motion and text effects
 * ---------------------------------------
 * Shimmer, typewriter, word reveal, rotating words, rolling numbers,
 * gradient text, loaders and the animate()/animateSpring() helpers.
 * All CUI effects respect reduced motion; the button toggles it at runtime.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <string>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Motion & text effects")
                .size(820, 820)
                .accent(Accent::Violet));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(10).width(Size::fill()).scrollY(true));

    root.add<Heading>("Motion and text effects", 1);
    root.add<SecondaryText>(
        "Every effect snaps to its final state when reduced motion is on.");
    Label& status = root.add<Label>("Reduced motion: off");

    bool reduced = false;
    root.add<Button>("Toggle reduced motion", ButtonStyle::Outline)
        .onClick([&](Button&) {
            reduced = !reduced;
            app.setReducedMotion(reduced);
            status.setText(reduced ? "Reduced motion: on" : "Reduced motion: off");
        });

    /* ---- text effects -------------------------------------------------- */
    root.add<Heading>("Shimmer", 3);
    root.add<ShimmerText>("Thinking...", TextFxOptions().speed(1.1f).color(Color::accent()));

    root.add<Heading>("Typewriter", 3);
    Typewriter& typed = root.add<Typewriter>(
        "CUI++ keeps the state of each text effect for you, including streamed tokens.",
        TextFxOptions().speed(32.0f).caret());
    typed.onComplete([&](Typewriter&) { status.setText("Typewriter finished"); });
    Row& twActions = root.add<Row>(BoxStyle().gap(8));
    twActions.add<Button>("Restart typing", ButtonStyle::Outline).onClick([&](Button&) {
        typed.setText("A fresh sentence starts the typewriter over again.");
        status.setText("Typewriter restarted");
    });

    root.add<Heading>("Text reveal", 3);
    root.add<TextReveal>("Words fade and rise into place one after another.",
                         TextFxOptions().speed(4.0f));

    root.add<Heading>("Word rotate", 3);
    root.add<WordRotate>(std::vector<std::string>{"Shipping", "Building", "Deploying"},
                         1.8f, TextFxOptions().color(Color::accent()));

    root.add<Heading>("Number roll", 3);
    NumberRoll& roll = root.add<NumberRoll>(
        "$64,210", TextFxOptions().font(FontRole::Display).size(26.0f));
    Row& nrActions = root.add<Row>(BoxStyle().gap(8));
    nrActions.add<Button>("+1000", ButtonStyle::Outline).onClick([&](Button&) {
        static int amount = 64210;
        amount += 1000;
        char buf[32];
        std::snprintf(buf, sizeof buf, "$%d", amount);
        roll.setText(buf);
    });
    nrActions.add<Button>("-1000", ButtonStyle::Outline).onClick([&](Button&) {
        static int amount = 64210;
        amount -= 1000;
        char buf[32];
        std::snprintf(buf, sizeof buf, "$%d", amount);
        roll.setText(buf);
    });

    root.add<Heading>("Gradient text", 3);
    root.add<GradientText>(
        "A slowly drifting gradient",
        GradientTextOptions().font(FontRole::Display).size(26.0f)
            .from(Color::accent()).to(Color::foreground()).animate());

    /* ---- loaders ------------------------------------------------------- */
    root.add<Heading>("Loaders", 3);
    Row& loaders = root.add<Row>(BoxStyle().gap(18));
    loaders.add<Loader>(LoaderOptions().style(LoaderStyle::Dots).color(Color::accent()));
    loaders.add<Loader>(LoaderOptions().style(LoaderStyle::Bars).color(Color::accent()));
    loaders.add<Loader>(LoaderOptions().style(LoaderStyle::Pulse).color(Color::accent()));
    loaders.add<Loader>(LoaderOptions().style(LoaderStyle::Orbit).color(Color::accent()));
    loaders.add<Loader>(LoaderOptions().style(LoaderStyle::Grid).color(Color::accent()));

    /* ---- animate helpers ---------------------------------------------- */
    root.add<Heading>("Animated value", 3);
    AnimatedValue& animated = root.add<AnimatedValue>(0.0f, 0.55f, 0.35f);
    Progress& bar = root.add<Progress>(0.0f);
    Label& animLabel = root.add<Label>("animated value: 0.000");
    root.add<Button>("Bump target", ButtonStyle::Primary).onClick([&](Button&) {
        float t = animated.target() >= 0.9f ? 0.0f : animated.target() + 0.25f;
        animated.setTarget(t);
        status.setText("Animation target set");
    });

    app.onFrame([&](Frame&) {
        bar.setValue(animated.value());
        char msg[64];
        std::snprintf(msg, sizeof msg, "animated value: %.3f (target %.2f)",
                      animated.value(), animated.target());
        animLabel.setText(msg);
    });

    return app.run();
}
