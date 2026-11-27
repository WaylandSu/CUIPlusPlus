/*
 * CUI++ example - Input injection & platform services
 * ----------------------------------------------------
 * Synthetic input is mainly useful for headless tests and automation: queue
 * mouse/keyboard/file events for the next frame, then read back the resulting
 * state (dropped files, clipboard, cursor). Also demonstrates disabled scopes
 * and the app window size query.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Input injection")
                .size(720, 620)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(8).width(Size::fill()).scrollY(true));

    root.add<Heading>("Input injection / platform services", 1);
    Label& status = root.add<Label>("Ready - click a button to inject input");
    root.add<TextInput>("Injected text lands here");

    /* Buttons only record a request; injection happens on the next frame so
     * the queued event is consumed by that same frame. */
    enum Request { None, Mouse, Scroll, KeyText, FileDrop, Clipboard };
    Request pending = None;

    root.add<Button>("Inject mouse move + click", ButtonStyle::Secondary).onClick([&](Button&) {
        pending = Mouse;
        status.setText("Mouse move + click queued");
    });
    root.add<Button>("Inject scroll down", ButtonStyle::Secondary).onClick([&](Button&) {
        pending = Scroll;
        status.setText("Scroll queued");
    });
    root.add<Button>("Inject Ctrl+A then text", ButtonStyle::Secondary).onClick([&](Button&) {
        pending = KeyText;
        status.setText("Key + text queued");
    });
    root.add<Button>("Inject file drop", ButtonStyle::Secondary).onClick([&](Button&) {
        pending = FileDrop;
        status.setText("File drop queued");
    });
    root.add<Button>("Copy status to clipboard", ButtonStyle::Secondary).onClick([&](Button&) {
        pending = Clipboard;
    });

    root.add<Heading>("Disabled scope", 3);
    root.add<Label>("The immediate button below is drawn inside a disabled scope");

    app.onFrame([&](Frame& f) {
        /* Execute any queued injection once, at the start of the frame. */
        Request r = pending;
        pending = None;
        switch (r) {
            case Mouse:
                f.injectMouseMove(120.0f, 90.0f);
                f.injectMouseButton(MouseButton::Left, true);
                f.injectMouseButton(MouseButton::Left, false);
                break;
            case Scroll:
                f.injectScroll(0.0f, -3.0f);
                break;
            case KeyText:
                f.injectKey(Key::A, true, detail::to_c(Mod::Ctrl));
                f.injectKey(Key::A, false, detail::to_c(Mod::Ctrl));
                f.injectText("CUI++ injected");
                break;
            case FileDrop: {
                std::vector<std::string> paths;
                paths.push_back("C:/tmp/report.txt");
                paths.push_back("C:/tmp/notes.md");
                f.injectFileDrop(paths, 40.0f, 60.0f);
                break;
            }
            case Clipboard:
                f.setClipboard(status.text());
                status.setText("Clipboard written");
                break;
            case None:
                break;
        }

        /* DisabledScope makes the immediate button non-interactive. */
        {
            Frame::DisabledScope sc = f.disabledScope(true);
            f.button("(disabled) immediate button");
        }

        Vec2 sz = app.size();
        int n = f.droppedFileCount();
        char msg[256];
        std::snprintf(msg, sizeof msg,
                      "frame=%llu size=%.0fx%.0f dropped=%d drag=%d cursor=%d "
                      "clipboard=\"%s\" disabled=%d",
                      static_cast<unsigned long long>(f.frameCount()),
                      sz.x(), sz.y(), n, f.fileDragActive() ? 1 : 0,
                      static_cast<int>(f.cursor()),
                      f.getClipboard().c_str(), f.isDisabled() ? 1 : 0);
        status.setText(msg);
    });

    return app.run();
}
