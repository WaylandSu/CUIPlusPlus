/* P0/P1 framework services: tree, focus, collections, theme sheet, layout. */
#include <cui++/cui++.hpp>
#include <cui++/binding.hpp>
#include <cui++/context.hpp>
#include <cui++/focus.hpp>
#include <cui++/theme_sheet.hpp>

#include <cstdio>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL line %d: %s\n", __LINE__, #cond); ++failures; } } while (0)

int main() {
    /* 1. Widget tree services. */
    {
        cuiplus::Box root;
        cuiplus::Button& a = root.add<cuiplus::Button>("A");
        cuiplus::Column& box = root.add<cuiplus::Column>();
        cuiplus::Button& b = box.add<cuiplus::Button>("B");
        CHECK(root.childCount() == 2);
        CHECK(root.findById(b.id()) == &b);
        CHECK(root.find<cuiplus::Button>(b.id()) == &b);
        CHECK(box.findById(a.id()) == nullptr);
        CHECK(root.removeById(b.id()));
        CHECK(root.findById(b.id()) == nullptr);
        CHECK(!root.remove(&b));

        cuiplus::Button& c = box.add<cuiplus::Button>("C");
        CHECK(box.reparent(&c, root));
        CHECK(root.findById(c.id()) == &c);
        CHECK(box.findById(c.id()) == nullptr);
        root.clear();
        CHECK(root.childCount() == 0);
    }

    /* 2. Focus manager and accessible metadata. */
    {
        cuiplus::Column root;
        cuiplus::TextInput& first = root.add<cuiplus::TextInput>("Name");
        cuiplus::TextInput& second = root.add<cuiplus::TextInput>("Email");
        first.setFocusable(true).accessibleName("name")
             .accessibleRole(cuiplus::AccessibleRole::TextBox);
        second.setFocusable(true).accessibleName("email");
        CHECK(first.accessibleName() == "name");
        CHECK(first.accessibleRole() == cuiplus::AccessibleRole::TextBox);
        CHECK(second.accessibleName() == "email");

        cuiplus::FocusManager focus;
        int changes = 0;
        focus.onChange([&](cuiplus::Widget*, cuiplus::Widget*) { ++changes; });
        focus.attach(root);
        CHECK(focus.count() == 2);
        focus.focusNext();
        CHECK(focus.current() == &first);
        CHECK(first.focused());
        CHECK(changes == 1);
        focus.focusNext();
        CHECK(focus.current() == &second);
        CHECK(!first.focused() && second.focused());
        focus.focusPrev();
        CHECK(focus.current() == &first);
        CHECK(focus.focusById(second.id()));
        CHECK(focus.current() == &second);
        focus.clear();
        CHECK(focus.current() == nullptr);
        CHECK(!second.focused());
    }

    /* 3. ObservableVector + item binding. */
    {
        cuiplus::ObservableVector<std::string> items;
        items.push_back("one");
        int notified = 0;
        items.onChange([&](const std::vector<std::string>&,
                           const std::vector<std::string>&) { ++notified; });
        cuiplus::Select select(items.get());
        cuiplus::BindingGroup bindings;
        bindings.bindItems(items, select);
        CHECK(select.items().size() == 1);
        items.push_back("two");
        CHECK(notified == 1);
        CHECK(select.items().size() == 2);
        CHECK(items.erase(0));
        CHECK(select.items()[0] == "two");
        CHECK(notified == 2);
        items.clear();
        CHECK(select.items().empty());
    }

    /* 4. Theme stylesheet parse / serialize / apply. */
    {
        cuiplus::ThemeSheet sheet;
        CHECK(sheet.parse("[metrics]\nradius_control = 6\n[color]\naccent = #7C5CFF\n"));
        CHECK(sheet.size() == 2);
        CHECK(sheet.get("metrics.radius_control") == "6");
        const std::string text = sheet.serialize();
        cuiplus::ThemeSheet copy;
        CHECK(copy.parse(text));
        CHECK(copy.size() == 2);

        cuiplus::ThemeSheet json;
        CHECK(json.parse("{ \"motion\": 0.5, \"color.accent\": \"#112233\" }"));
        CHECK(json.size() == 2);

        cuiplus::Context ctx;
        CHECK(ctx.valid());
        cuiplus::Frame frame = ctx.frame();
        cuiplus::ThemeStyle style = frame.theme();
        cuiplus::ThemeSheet saved = cuiplus::ThemeSheet::capture(style);
        CHECK(saved.size() > 10);
        const float original = style.radiusControl();
        sheet.apply(style);
        CHECK(style.radiusControl() == 6.0f);
        saved.apply(style);
        CHECK(style.radiusControl() == original);
    }

    /* 5. New layout containers compile and stay header-only. */
    {
        cuiplus::Flex flex(cuiplus::LayoutDirection::Row,
                           cuiplus::BoxStyle().gap(8).wrap(true).minWidth(120));
        cuiplus::Grid grid(3, cuiplus::BoxStyle().gap(6));
        cuiplus::Grid autoGrid(120.0f);
        cuiplus::Stack stack;
        flex.add<cuiplus::Button>("Flex");
        grid.add<cuiplus::Button>("Grid");
        autoGrid.add<cuiplus::Button>("Auto");
        stack.add<cuiplus::Button>("Stack");
        CHECK(flex.childCount() == 1);
        CHECK(grid.childCount() == 1);
        CHECK(autoGrid.childCount() == 1);
        CHECK(stack.childCount() == 1);
    }

    if (failures == 0) std::printf("framework_test: all checks passed\n");
    return failures ? 1 : 0;
}
