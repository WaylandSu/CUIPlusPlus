/*
 * CUI++ example - Selection widgets
 * ---------------------------------
 * Demonstrates the complete selection family: CheckBox / Toggle / Radio /
 * RadioGroup / RadioCards / Chip / Slider / RangeSlider / Rating /
 * RulerSlider / HistogramSlider / Knob / Fader / MultiSelect.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Selection widgets")
                .size(820, 780)
                .accent(Accent::Green));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(28).gap(12).width(Size::fill()).scrollY(true));

    root.add<Heading>("Selection controls", 1);
    Label& status = root.add<Label>("Nothing changed yet");

    /* ---- Check / Toggle / Chip -------------------------------------- */
    root.add<CheckBox>("Accept terms", false,
        CheckOptions().description("with a description"));
    root.add<Toggle>("Dark mode", true);
    Row& chips = root.add<Row>(BoxStyle().gap(6));
    chips.add<Chip>("C++", true);
    chips.add<Chip>("Rust", false);

    /* ---- Radio group + cards ---------------------------------------- */
    RadioGroup& rg = root.add<RadioGroup>(
        std::vector<std::string>{"Small", "Medium", "Large"}, 1);
    rg.onChange([&](RadioGroup&, int i) {
        char buf[64]; std::snprintf(buf, sizeof buf, "RadioGroup = %d", i); status.setText(buf);
    });
    root.add<RadioCards>(
        std::vector<Choice>{
            Choice("Free", "For hobby projects"),
            Choice("Pro", "For teams", nullptr, "Popular")}, 0)
        .onChange([&](RadioCards&, int i) {
            char buf[64]; std::snprintf(buf, sizeof buf, "RadioCards = %d", i); status.setText(buf);
        });

    /* ---- Sliders ----------------------------------------------------- */
    root.add<Slider>("Volume", 0.4f, 0.0f, 1.0f, 0.01f)
        .onChange([&](Slider&, float v) {
            char buf[64]; std::snprintf(buf, sizeof buf, "Volume = %.2f", v); status.setText(buf);
        });
    root.add<RangeSlider>("Price range", 20.0f, 80.0f, 0.0f, 100.0f)
        .onChange([&](RangeSlider&, float lo, float hi) {
            char buf[80]; std::snprintf(buf, sizeof buf, "Range = %.0f..%.0f", lo, hi); status.setText(buf);
        });
    root.add<RulerSlider>("Position", 5.0f, 0.0f, 10.0f)
        .step(0.5f).majorEvery(2).unit("cm").format("%.1f");

    std::vector<float> bins{1, 3, 5, 8, 6, 4, 2, 1};
    root.add<HistogramSlider>("Filter", bins, 20.0f, 80.0f, 0.0f, 100.0f);

    /* ---- Rating ------------------------------------------------------ */
    root.add<Rating>(4, 5).onChange([&](Rating&, int v) {
        char buf[64]; std::snprintf(buf, sizeof buf, "Rating = %d", v); status.setText(buf);
    });

    /* ---- Knob + Fader (audio-style controls) ------------------------- */
    Row& audio = root.add<Row>(BoxStyle().gap(16));
    Knob& knob = audio.add<Knob>("Cutoff", 1000.0f, 20.0f, 20000.0f);
    knob.label("Cutoff").unit("Hz").format("%.0f").logScale(true).size(56.0f);
    Fader& fader = audio.add<Fader>("Gain", 0.0f, -60.0f, 6.0f);
    fader.label("Gain").unit("dB").length(180.0f).reset(0.0f);

    /* ---- Multi-select ------------------------------------------------ */
    root.add<MultiSelect>(
        std::vector<std::string>{"Apple", "Banana", "Cherry", "Date"},
        std::vector<bool>{true, false, false, false})
        .label("Fruits")
        .placeholder("Search fruits...")
        .searchable(true);

    root.add<MutedText>("Press Q to quit");
    app.onFrame([&](Frame& f) {
        if (f.shortcut(0, CUI_KEY_Q)) app.quit();
    });
    return app.run();
}
