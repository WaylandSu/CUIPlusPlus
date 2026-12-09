/* P2 showcase: internationalization, settings persistence and undo/redo.
 * All three modules are opt-in headers and have no external dependencies. */
#include <cui++/cui++.hpp>
#include <cui++/i18n.hpp>
#include <cui++/settings.hpp>
#include <cui++/undo.hpp>

#include <string>

int main() {
    cuiplus::App app(cuiplus::AppConfig()
        .title("CUI++ P2 services").size(760, 520)
        .accent(cuiplus::Accent::Blue));

    /* ---- i18n: two catalogs, runtime locale switch, CUI Strings bridge ---- */
    cuiplus::I18n i18n("en_US");
    i18n.add("en_US", "greeting",  "Hello, {0}");
    i18n.add("en_US", "items.one", "{n} item");
    i18n.add("en_US", "items.other", "{n} items");
    i18n.add("en_US", "undo",      "Undo");
    i18n.add("zh_CN", "greeting",  "你好，{0}");
    i18n.add("zh_CN", "items.one", "{n} 个项目");
    i18n.add("zh_CN", "items.other", "{n} 个项目");
    i18n.add("zh_CN", "undo",      "撤销");
    app.setStrings(i18n.strings());

    /* ---- settings: scoped keys and typed accessors ---- */
    cuiplus::Settings settings;
    settings.set("profile.name", std::string("Ada"))
            .set("view.items", 1);

    /* ---- undo: property tracking merges consecutive typing ---- */
    cuiplus::Property<std::string> name(settings.get("profile.name", "Ada"));
    cuiplus::Property<int> itemCount(settings.getInt("view.items", 1));
    cuiplus::UndoStack history;
    history.setLimit(50);
    cuiplus::Connection nameTrack = history.track(name, "profile.name");
    cuiplus::Connection countTrack = history.track(itemCount, "view.items");
    (void)nameTrack;
    (void)countTrack;

    name.onChange([&](const std::string& value) {
        settings.set("profile.name", value);
    });
    itemCount.onChange([&](int value) {
        settings.set("view.items", value);
    });

    cuiplus::Window& win = app.window();
    win.add<cuiplus::Heading>("i18n / settings / undo", 1);
    cuiplus::Grid& grid = win.add<cuiplus::Grid>(2, cuiplus::BoxStyle().gap(12).pad(20));

    cuiplus::Label& greeting = grid.add<cuiplus::Label>(i18n.trf("greeting", name.get()));
    cuiplus::Label& counter = grid.add<cuiplus::Label>(i18n.trn("items", itemCount.get()));

    cuiplus::TextInput& input = grid.add<cuiplus::TextInput>("Display name", name.get());
    input.onChange([&](cuiplus::TextInput&, const std::string& value) { name.set(value); });

    cuiplus::Button& addItem = grid.add<cuiplus::Button>("Add item");
    addItem.onClick([&](cuiplus::Button&) { itemCount.set(itemCount.get() + 1); });

    cuiplus::Button& undoButton = grid.add<cuiplus::Button>(i18n.tr("undo"));
    undoButton.onClick([&](cuiplus::Button&) {
        if (history.undo()) {
            input.setText(name.get());
            undoButton.setLabel(i18n.tr("undo"));
        }
    });

    cuiplus::Button& redoButton = grid.add<cuiplus::Button>("Redo");
    redoButton.onClick([&](cuiplus::Button&) {
        if (history.redo()) input.setText(name.get());
    });

    cuiplus::Button& localeButton = grid.add<cuiplus::Button>("Switch language");
    bool chinese = false;
    localeButton.onClick([&](cuiplus::Button&) {
        chinese = !chinese;
        i18n.setLocale(chinese ? "zh_CN" : "en_US");
        app.setStrings(i18n.strings());
    });

    /* Refresh translated labels each frame; the catalogs are plain maps so
     * this stays cheap and keeps the example free of manual bookkeeping. */
    app.onFrame([&](cuiplus::Frame&) {
        greeting.setText(i18n.trf("greeting", name.get()));
        counter.setText(i18n.trn("items", itemCount.get()));
        undoButton.setLabel(i18n.tr("undo"));
    });

    return app.run();
}
