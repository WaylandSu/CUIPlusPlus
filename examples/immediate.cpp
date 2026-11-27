/*
 * CUI++ example - immediate-mode style
 * -------------------------------------
 * Shows the second supported style: drive the UI directly from the onFrame
 * callback using the Frame facade. Useful when porting existing CUI code or
 * when you want maximum control. The Frame wrapper still gives you typed
 * enums (ButtonStyle, ...) and helper methods, unlike raw CUI.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main(void) {
    App app(AppConfig().title("Immediate style").size(480, 360).accent(Accent::Violet));

    int clicks = 0;
    bool on = true;
    float amount = 0.0f;
    char name[64] = "World";

    app.onFrame([&](Frame& f) {
        f.heading("Immediate-mode style", 1);
        f.secondary("Widgets are drawn directly from the frame callback.");
        f.separator();

        if (f.button("Click me", ButtonStyle::Primary)) {
            ++clicks;
            std::printf("clicks = %d\n", clicks);
        }
        f.textf("Clicked %d times", clicks);

        f.toggle("Notifications", on);
        f.checkBox("Enable sync", on);
        f.slider("Amount", amount, 0.0f, 1.0f);
        f.input("name", name, sizeof name, "Type here");
        f.textf("Hello, %s", name);
    });

    return app.run();
}
