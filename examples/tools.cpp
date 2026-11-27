/*
 * CUI++ example - Developer tools
 * -------------------------------
 * Demonstrates command palette, code block / editor, JSON / markdown views,
 * diff, inspector with property rows, log console, terminal and hex viewer.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Developer tools")
                .size(960, 1020)
                .accent(Accent::Violet));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(24).gap(14).width(Size::fill()).scrollY(true));

    root.add<Heading>("Developer tools", 1);
    Label& status = root.add<Label>("Interact with any tool below");

    /* ---- Command palette ---------------------------------------------- */
    CommandPalette& palette = root.add<CommandPalette>(
        std::vector<Command>{
            Command("New file", "file", "File", "Ctrl N"),
            Command("Open file", "folder", "File", "Ctrl O"),
            Command("Build project", "play", "Build", "F7")});
    palette.setOpen(true);
    palette.onChange([&](CommandPalette&, int index) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Command %d chosen", index);
        status.setText(buf);
    });

    /* ---- Code block ---------------------------------------------------- */
    root.add<Heading>("Code block", 3);
    root.add<CodeBlock>(
        "int main() {\n    return 0;\n}\n",
        CodeOptions().lang("cpp").title("main.cpp").lineNumbers());

    /* ---- Code editor --------------------------------------------------- */
    root.add<Heading>("Code editor", 3);
    CodeEditor& editor = root.add<CodeEditor>(
        "// edit me\nint x = 1;\n",
        CodeEditorOptions().lang("cpp").height(160.0f));
    editor.onChange([&](CodeEditor&, const CodeEditorResult& r) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Editor: Ln %d Col %d", r.line, r.column);
        status.setText(buf);
    });

    /* ---- JSON & Markdown ---------------------------------------------- */
    root.add<Heading>("JSON & Markdown", 3);
    JsonView& json = root.add<JsonView>(
        "{\"name\":\"CUI++\",\"ok\":true,\"items\":[1,2,3]}",
        JsonOptions().expandDepth(3).maxHeight(160.0f));
    json.onValidChanged([&](JsonView&, bool valid) {
        status.setText(valid ? "Valid JSON" : "Invalid JSON");
    });

    Markdown& md = root.add<Markdown>(
        "## Release notes\n- [ ] Tag the release\n- [x] Write docs\nVisit [example](https://example.com)",
        MarkdownOptions().compact());
    md.onLink([&](Markdown&, const std::string& url) {
        status.setText("Link: " + url);
    });
    md.onTask([&](Markdown&, int offset, bool checked) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Task at %d toggled to %d", offset, checked ? 1 : 0);
        status.setText(buf);
    });

    /* ---- Diff ---------------------------------------------------------- */
    root.add<Heading>("Diff", 3);
    DiffView& diff = root.add<DiffView>(
        "int add(int a, int b) {\n  return a + b;\n}\n",
        "int add(int a, int b) {\n  return a - b;\n}\n",
        DiffOptions().mode(DiffMode::Split).language("cpp")
            .oldTitle("old.cpp").newTitle("new.cpp").height(180.0f));
    diff.onChange([&](DiffView&, int index) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Change %d selected", index);
        status.setText(buf);
    });

    /* ---- Inspector with property rows --------------------------------- */
    root.add<Heading>("Inspector", 3);
    Inspector& inspector = root.add<Inspector>();
    InspectorGroup& transform = inspector.add<InspectorGroup>("Transform", true);
    PropFloat& scale = transform.add<PropFloat>("Scale", 1.0f,
        PropOptions().range(0.01f, 100.0f).step(0.01f).suffix("x"));
    scale.onChange([&](PropFloat&, float v) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Scale = %.2f", v);
        status.setText(buf);
    });
    transform.add<PropBool>("Visible", true);
    transform.add<PropVec>("Position", std::vector<float>{0, 0, 0}, PropOptions().range(-100, 100));

    /* ---- Log console --------------------------------------------------- */
    root.add<Heading>("Log console", 3);
    std::shared_ptr<LogBuffer> logs(new LogBuffer());
    logs->append(LogLevel::Info, "Application started");
    logs->append(LogLevel::Warn, "Shader compile took 42 ms");
    logs->append(LogLevel::Error, "Texture not found: missing.png");
    LogView& logView = root.add<LogView>(logs, LogOptions().height(160.0f).timestamps());
    (void)logView;

    /* ---- Terminal ------------------------------------------------------ */
    root.add<Heading>("Terminal", 3);
    std::shared_ptr<TerminalBuffer> term(new TerminalBuffer());
    term->write("\033[32mready\033[0m\nType a command and press Enter.\n");
    Terminal& terminal = root.add<Terminal>(term, TerminalOptions().height(180.0f).prompt("> "));
    terminal.onCommand([&](Terminal&, const std::string& cmd) {
        status.setText("Command: " + cmd);
        term->write("echo: " + cmd + "\n");
    });

    /* ---- Hex viewer ---------------------------------------------------- */
    root.add<Heading>("Hex viewer", 3);
    std::vector<uint8_t> bytes;
    for (int i = 0; i < 48; ++i) bytes.push_back(static_cast<uint8_t>(i));
    HexView& hex = root.add<HexView>(bytes, HexOptions().height(180.0f).base(0x1000)
        .bytesPerRow(16).ranges({HexRange(0, 4, Tone::Warning, "header")}));
    hex.onChange([&](HexView&, const HexResult& r) {
        if (r.selectionChanged()) status.setText("Hex selection changed");
    });

    return app.run();
}
