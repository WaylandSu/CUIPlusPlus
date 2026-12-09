/* P0/P1 showcase: focus semantics, dispatch, tree services, collection
 * binding, theme stylesheet and Grid/Flex layouts. */
#include <cui++/cui++.hpp>
#include <cui++/binding.hpp>
#include <cui++/focus.hpp>
#include <cui++/theme_sheet.hpp>

#include <string>

int main() {
    cuiplus::App app(cuiplus::AppConfig()
        .title("CUI++ framework services").size(760, 560)
        .accent(cuiplus::Accent::Violet));

    cuiplus::ThemeSheet sheet;
    sheet.set("metrics.radius.control", 8.0f)
         .set("metrics.field.pad", 10.0f)
         .set("color.accent", "#7C5CFF");
    app.onPreFrame([&](cuiplus::Frame& f) { cuiplus::applyThemeSheet(f, sheet); });

    cuiplus::Property<std::string> name("Ada");
    cuiplus::Property<int> choice(0);
    cuiplus::ObservableVector<std::string> options;
    options.push_back("Design");
    options.push_back("Build");
    options.push_back("Ship");

    cuiplus::Window& win = app.window();
    cuiplus::Heading& title = win.add<cuiplus::Heading>("Framework services", 1);
    (void)title;

    cuiplus::Grid& grid = win.add<cuiplus::Grid>(
        2, cuiplus::BoxStyle().gap(12).pad(20));

    (void)name;
    (void)choice;
    (void)options;

    /* Focus manager marks interactive widgets and keeps a C++-side view of
     * keyboard focus; CUI still paints the focus ring. */
    cuiplus::TextInput& field = grid.add<cuiplus::TextInput>("Label", "Ada");
    field.setFocusable(true).accessibleName("label")
         .accessibleRole(cuiplus::AccessibleRole::TextBox);
    app.focus().onChange([](cuiplus::Widget* now, cuiplus::Widget*) {
        if (now) now->requestFocus();
    });

    cuiplus::Select& select = grid.add<cuiplus::Select>(options.get());
    select.setFocusable(true).accessibleName("phase");
    cuiplus::BindingGroup bindings;
    bindings.bindItems(options, select);
    bindings.bindIndex(choice, select);

    cuiplus::Button& add = grid.add<cuiplus::Button>("Add phase");
    add.setFocusable(true);
    add.onClick([&](cuiplus::Button&) {
        options.push_back("Phase " + std::to_string(options.size() + 1));
    });

    cuiplus::Button& remove = grid.add<cuiplus::Button>("Remove last");
    remove.setFocusable(true);
    remove.onClick([&](cuiplus::Button&) {
        if (!options.empty()) options.erase(options.size() - 1);
    });

    /* Dispatch example: a background thread queues a UI update safely. */
    app.dispatch([&](cuiplus::Frame&) { name.set("Dispatched"); });

    return app.run();
}
