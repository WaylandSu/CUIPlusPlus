/*
 * CUI++ example - More inputs
 * ---------------------------
 * Inline edit, emoji / emoji picker, signature pad, file dropzone, wheel
 * picker, shortcut recorder, reactions and an on-screen keymap.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - More inputs")
                .size(900, 1180)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(12).width(Size::fill()).scrollY(true));

    root.add<Heading>("More inputs", 1);
    Label& status = root.add<Label>("Interact with the widgets below");

    /* ---- Inline edit --------------------------------------------------- */
    root.add<Heading>("Inline edit", 3);
    InlineEdit& inlineEdit = root.add<InlineEdit>("Click to rename");
    inlineEdit.options().placeholder("Type a name").width(Size::fill());
    inlineEdit.onChange([&](InlineEdit&, const std::string& v) {
        status.setText("Renamed to: " + v);
    });

    /* ---- Emoji --------------------------------------------------------- */
    root.add<Heading>("Emoji", 3);
    Row& emojiRow = root.add<Row>(BoxStyle().gap(8));
    emojiRow.add<Emoji>("smile", 26);
    emojiRow.add<Emoji>("rocket", 26);
    emojiRow.add<Emoji>("heart", 26);
    emojiRow.add<Label>("Inline emoji components");

    /* The picker opens from a button via a Popover anchored after the button. */
    root.add<Heading>("Emoji picker", 3);
    Button& openEmoji = root.add<Button>("Pick an emoji");
    Popover& emojiPop = root.add<Popover>(
        "emoji-pop", PopoverOptions().placement(Placement::BottomStart).width(380));
    EmojiPicker& picker = emojiPop.add<EmojiPicker>(
        EmojiPickerOptions().height(260).recent("").tone(0));
    picker.onPick([&](EmojiPicker&, const std::string& e) {
        status.setText("Picked emoji: " + e);
    });
    openEmoji.onClick([&](Button&) { emojiPop.toggle(); });

    /* ---- Signature pad ------------------------------------------------- */
    root.add<Heading>("Signature pad", 3);
    SignaturePad& signature = root.add<SignaturePad>(
        SignatureOptions().height(140).placeholder("Sign here").width(Size::fill()));
    signature.options().ink(Color::accent());
    signature.onStroke([&](SignaturePad&) { status.setText("Signature changed"); });
    root.add<Button>("Clear signature", ButtonStyle::Outline)
        .onClick([&](Button&) { signature.clear(); });

    /* ---- Dropzone ------------------------------------------------------ */
    root.add<Heading>("File dropzone", 3);
    Dropzone& dropzone = root.add<Dropzone>(
        DropzoneOptions().title("Drop files here").description("or click to browse")
                         .accept("png;jpg;pdf").height(140));
    dropzone.onDrop([&](Dropzone&, const std::vector<std::string>& files) {
        char msg[128];
        std::snprintf(msg, sizeof msg, "Dropped %d file(s)", static_cast<int>(files.size()));
        status.setText(msg);
    });
    dropzone.onBrowse([&](Dropzone&) { status.setText("Browse requested"); });

    /* ---- Wheel picker -------------------------------------------------- */
    root.add<Heading>("Wheel picker", 3);
    WheelPicker& wheel = root.add<WheelPicker>(
        std::vector<std::string>{"Monday", "Tuesday", "Wednesday", "Thursday", "Friday"},
        0, WheelOptions().rows(5).loop().width(Size::px(160)));
    wheel.onChange([&](WheelPicker&, int i) {
        char msg[64];
        std::snprintf(msg, sizeof msg, "Wheel selection: %d", i);
        status.setText(msg);
    });

    /* ---- Shortcut recorder -------------------------------------------- */
    root.add<Heading>("Shortcut recorder", 3);
    ShortcutRecorder& recorder = root.add<ShortcutRecorder>(
        KeyCombo(Key::K, CUI_MOD_CTRL));
    recorder.options().placeholder("Press keys...").width(Size::fill());
    recorder.onChange([&](ShortcutRecorder&, KeyCombo) {
        status.setText("Shortcut changed");
    });
    root.add<SecondaryText>("Backspace clears, Esc cancels");

    /* ---- Reactions ----------------------------------------------------- */
    root.add<Heading>("Reactions", 3);
    Reactions& reactions = root.add<Reactions>(std::vector<Reaction>{
        Reaction("heart", 12, false), Reaction("fire", 4, true), Reaction("star", 7)
    });
    reactions.onChange([&](Reactions&, int i) {
        char msg[64];
        std::snprintf(msg, sizeof msg, "Reaction %d toggled", i);
        status.setText(msg);
    });

    /* ---- Keymap -------------------------------------------------------- */
    root.add<Heading>("Keymap", 3);
    std::vector<KeymapBinding> bindings;
    bindings.push_back(KeymapBinding(KeyCombo(Key::C, CUI_MOD_CTRL), "Copy", 0));
    bindings.push_back(KeymapBinding(KeyCombo(Key::V, CUI_MOD_CTRL), "Paste", 0));
    bindings.push_back(KeymapBinding(KeyCombo(Key::S, CUI_MOD_CTRL), "Save", 1));
    Keymap& keymap = root.add<Keymap>(
        std::move(bindings), KeymapOptions().width(Size::fill())
                                .categories({"Edit", "File"})
                                .mods(CUI_MOD_CTRL));
    keymap.onClick([&](Keymap&, Key k) {
        status.setText("Key: " + Frame::keyName(k));
    });

    return app.run();
}
