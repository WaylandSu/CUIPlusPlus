/*
 * CUI++ example - Button family widgets
 * --------------------------------------
 * Demonstrates the complete button family wrapped as C++ widgets:
 *   Button (full ButtonOptions), IconButton, CopyButton, Segmented,
 *   HoldButton, SplitButton, ToggleGroup, ConfirmButton, StatusButton.
 *
 * Also shows ButtonGroupScope (RAII around cui_button_group_begin/end).
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Buttons")
                .size(760, 700)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(28).gap(12).width(Size::fill()));

    root.add<Heading>("Button family", 1);
    root.add<SecondaryText>("Every button-style control from CUI, typed and stateful.");

    /* ---- Button with full options ------------------------------------ */
    Label& status = root.add<Label>("No button pressed yet");
    root.add<Button>("Primary with loading + width",
            ButtonOptions()
                .variant(ButtonStyle::Primary)
                .icon(CUI_ICON_PLUS)
                .shortcut("Ctrl N")
                .width(Size::fill())
                .tooltip("Create a new item"))
        .onClick([&](Button& b) {
            char buf[80];
            std::snprintf(buf, sizeof buf, "Primary clicked %d times", b.clicks());
            status.setText(buf);
        });

    /* ---- Connected button group (RAII scope) ------------------------- */
    root.add<MutedText>("Connected buttons:");
    Column& groupBox = root.add<Column>(BoxStyle().gap(2).width(Size::fill()));
    ButtonGroup& group = groupBox.add<ButtonGroup>();
    group.add<Button>("Left", ButtonStyle::Outline);
    group.add<Button>("Center", ButtonStyle::Outline);
    group.add<Button>("Right", ButtonStyle::Outline);

    /* ---- Segmented ---------------------------------------------------- */
    Segmented& seg = root.add<Segmented>(
        std::vector<std::string>{"Day", "Week", "Month"}, 0);
    seg.onChange([&](Segmented&, int i) {
        char buf[64];
        std::snprintf(buf, sizeof buf, "Segmented: index %d", i);
        status.setText(buf);
    });

    /* ---- Hold / Confirm / Status ------------------------------------- */
    Row& actions = root.add<Row>(BoxStyle().gap(8));
    actions.add<HoldButton>("Hold to fire").onClick([&](HoldButton&) {
        status.setText("Hold completed");
    });
    actions.add<ConfirmButton>("Delete", "Yes, delete", 3.0f)
        .onClick([&](ConfirmButton&) { status.setText("Confirmed delete"); });
    StatusButton& sb = actions.add<StatusButton>("Save", Status::Idle);
    sb.onClick([&](StatusButton& b) {
        b.setStatus(Status::Busy);
        status.setText("Saving...");
    });

    /* Status transitions are app-driven (a timer would do this in real code). */
    int frameNo = 0;
    app.onFrame([&](Frame& f) {
        if (++frameNo == 90 && sb.status() == Status::Busy) {
            sb.setStatus(Status::Success);
            status.setText("Saved");
        }
        if (f.shortcut(0, CUI_KEY_Q)) app.quit();
    });

    /* ---- Split button ------------------------------------------------- */
    root.add<SplitButton>("Export", std::vector<std::string>{"PDF", "PNG", "CSV"})
        .onAction([&](SplitButton&, int r) {
            char buf[80];
            std::snprintf(buf, sizeof buf, "SplitButton action = %d", r);
            status.setText(buf);
        });

    /* ---- Toggle group (exclusive) ------------------------------------ */
    ToggleGroup& tg = root.add<ToggleGroup>(
        std::vector<std::string>{"Bold", "Italic", "Underline"},
        std::vector<bool>{true, false, false});
    tg.exclusive(true);
    tg.onChange([&](ToggleGroup&, int i, bool) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "ToggleGroup active = %d", i);
        status.setText(buf);
    });

    /* ---- Copy button -------------------------------------------------- */
    root.add<CopyButton>("copy-id", "CUI++ is easy")
        .onClick([&](CopyButton&) { status.setText("Copied to clipboard"); });

    root.add<MutedText>("Press Q to quit");
    return app.run();
}
