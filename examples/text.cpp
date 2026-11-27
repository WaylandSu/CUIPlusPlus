/*
 * CUI++ example - Text / typography widgets
 * ------------------------------------------
 * Demonstrates the complete CUI "Text" section wrapped as C++ widgets:
 *   Text (with full TextStyle), Heading, Label, SecondaryText, MutedText,
 *   Code, Kbd, Link and Icon.
 *
 * Every widget here corresponds 1:1 to a CUI C function:
 *   cui_text_ex, cui_heading, cui_label, cui_secondary, cui_muted,
 *   cui_code, cui_kbd, cui_link, cui_icon.
 * Frame::textf (cui_textf) is shown in the frame callback at the end.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Text widgets")
                .size(760, 620)
                .accent(Accent::Violet));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(28).gap(12).width(Size::fill()));

    /* ---- Heading levels ---------------------------------------------- */
    root.add<Heading>("Text & Typography", 1);
    root.add<SecondaryText>(
        "The complete CUI Text section, wrapped as typed C++ widgets.");

    root.add<Separator>();

    /* ---- Text presets (CUI's built-in text roles) -------------------- */
    root.add<Label>("Label - medium weight (cui_label)");
    root.add<SecondaryText>("Secondary text - muted color (cui_secondary)");
    root.add<MutedText>("Muted text - small and quiet (cui_muted)");

    /* ---- Fully configurable Text (every cui_text_opts field) -------- */
    root.add<Text>("Custom: big, centered, tabular numbers 0123456789",
        TextStyle()
            .font(FontRole::Display)
            .size(22.0f)
            .color(Color::accent())
            .align(TextAlign::Center)
            .tabular()
            .width(Size::fill()));

    root.add<Text>(
        "Nowrap: this line is deliberately very long so that it is clipped "
        "with an ellipsis instead of wrapping onto a second line.",
        TextStyle().nowrap().color(Color::textSecondary()));

    /* ---- Inline code, keyboard keycaps, icons ------------------------ */
    Row& inlineRow = root.add<Row>(BoxStyle().gap(8));
    inlineRow.add<MutedText>("Inline:");
    inlineRow.add<Code>("cui_text_ex()");
    inlineRow.add<Kbd>("Ctrl K");
    inlineRow.add<Icon>("heart", 18.0f, Color::accent());
    inlineRow.add<Icon>("star", 18.0f); // unset color follows theme

    /* ---- Link with callback (cui_link) ------------------------------- */
    Link& link = root.add<Link>("Click this link (cui_link)");
    Label& counter = root.add<Label>("Link activated 0 times");
    link.onClick([&](Link& l) {
        char buf[64];
        std::snprintf(buf, sizeof buf, "Link activated %d times", l.clicks());
        counter.setText(buf);
    });

    /* ---- Quit hint using Kbd + MutedText ----------------------------- */
    Row& hint = root.add<Row>(BoxStyle().gap(6));
    hint.add<MutedText>("Press");
    hint.add<Kbd>("Q");
    hint.add<MutedText>("to quit; framed with cui_textf:");

    /* Frame callback runs after the retained tree; textf is immediate. */
    app.onFrame([&](Frame& f) {
        f.textf("link clicks this frame = %d", link.clicks());
        if (f.shortcut(0, CUI_KEY_Q)) app.quit();
    });

    return app.run();
}
