/*
 * CUI++ binding tests - observable properties, widget bindings, form model.
 * Pure logic: no window, no event loop, no display required.
 */
#include <cui++/binding.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cuiplus;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL line %d: %s\n", __LINE__, #cond); ++failures; } } while (0)

int main() {
    /* 1. Property notification basics. */
    {
        Property<int> p(1);
        int calls = 0, lastOld = -1, lastNew = -1;
        Connection c = p.onChange([&](int oldValue, int newValue) {
            ++calls;
            lastOld = oldValue;
            lastNew = newValue;
        });
        p.set(1);                       // equal values do not notify
        CHECK(calls == 0);
        p.set(2);
        CHECK(calls == 1 && lastOld == 1 && lastNew == 2);
        CHECK(p.get() == 2 && int(p) == 2);
        c.disconnect();
        CHECK(!c.connected());
        p.set(3);
        CHECK(calls == 1);
    }

    /* 2. One-argument observers, assignment syntax and reentrant set(). */
    {
        Property<int> p(0);
        std::vector<int> seen;
        Connection c = p.onChange([&](int value) {
            seen.push_back(value);
            if (value == 1) p.set(2);   // queued until the current round ends
        });
        int oneArgCalls = 0;
        Connection c2 = p.onChange([&](int, int) { ++oneArgCalls; });
        p = 1;
        CHECK(p.value() == 2);
        CHECK(seen.size() == 2 && seen[0] == 1 && seen[1] == 2);
        CHECK(oneArgCalls == 2);
        c.disconnect();
        c2.disconnect();
    }

    /* 3. A Connection outliving its Property is harmless. */
    {
        Connection c;
        {
            Property<int> p(0);
            c = p.onChange([](int) {});
            CHECK(c.connected());
        }
        CHECK(!c.connected());
        c.disconnect();
    }

    /* 4. One-way (Label) and two-way (TextInput) text bindings. */
    {
        Property<std::string> name("Ada");
        TextInput input(nullptr, "old");
        Label label("placeholder");
        BindingGroup bindings;
        bindings.bindText(name, input);
        bindings.bindText(name, label);
        CHECK(bindings.size() == 2);
        CHECK(input.text() == "Ada");
        CHECK(label.text() == "Ada");

        input.setText("Grace");
        input.trigger();                // simulates the widget firing onChange
        CHECK(name.get() == "Grace");
        CHECK(label.text() == "Grace");

        name.set("Lin");                // model change pushes into both widgets
        CHECK(input.text() == "Lin");
        CHECK(label.text() == "Lin");
    }

    /* 5. Bool / float / index bindings. */
    {
        Property<bool> flag(false);
        Property<float> volume(0.5f);
        Property<double> price(9.99);
        Property<int> choice(1);
        Toggle toggle("Feature", true);
        Slider slider("Volume", 0.0f, 0.0f, 1.0f);
        NumberInput number(0.0, 0.0, 100.0);
        Select select(std::vector<std::string>{"A", "B", "C"}, 0);
        Segmented segment(std::vector<std::string>{"X", "Y", "Z"}, 0);

        BindingGroup bindings;
        Binding<bool>& flagBinding = bindings.bindValue(flag, toggle);
        Binding<float>& volumeBinding = bindings.bindValue(volume, slider);
        bindings.bindValue(price, number);
        bindings.bindIndex(choice, select);
        bindings.bindIndex(choice, segment);

        CHECK(!toggle.value());
        CHECK(slider.value() == 0.5f);
        CHECK(number.value() == 9.99);
        CHECK(select.index() == 1 && segment.index() == 1);

        toggle.setValue(true);
        flagBinding.updateSource();     // simulates a user click
        CHECK(flag.get());

        slider.setValue(0.8f);
        volumeBinding.updateSource();
        CHECK(volume.get() == 0.8f);

        select.trigger(2);
        CHECK(choice.get() == 2);
        CHECK(segment.index() == 2);    // both index widgets share the model

        flag.set(false);
        CHECK(!toggle.value());
    }

    /* 6. Manual accessor binding for a custom widget-like object. */
    {
        Property<int> model(3);
        int target = 0;
        BindingGroup bindings;
        Binding<int>& b = bindings.add(model,
            [&]() { return target; },
            [&](const int& v) { target = v; });
        CHECK(target == 3);
        target = 7;
        b.updateSource();
        CHECK(model.get() == 7);
    }

    /* 7. Destroying the BindingGroup before the widget cannot dangle. */
    {
        Property<std::string> model("x");
        TextInput input(nullptr, "y");
        {
            BindingGroup bindings;
            bindings.bindText(model, input);
            CHECK(input.text() == "x");
        }
        input.setText("z");
        input.trigger();
        CHECK(model.get() == "x");
    }

    /* 8. Destroying the Property before the BindingGroup cannot dangle. */
    {
        TextInput input(nullptr, "y");
        BindingGroup bindings;
        {
            Property<std::string> model("x");
            bindings.bindText(model, input);
            CHECK(input.text() == "x");
        }
        input.setText("z");
        input.trigger();                // stale widget event is ignored
    }

    /* 9. Form validation, dirty tracking and reset. */
    {
        Property<std::string> name("Ada");
        Property<std::string> mail("not-an-email");
        Property<int> age(17);
        FormModel form;
        form.add("name", name, required(), minLength(2), maxLength(10));
        form.add("email", mail, required(), email());
        form.add("age", age, inRange(18, 120));

        CHECK(form.fieldCount() == 3);
        CHECK(form.has("name") && !form.has("missing"));
        CHECK(form.value<std::string>("name") == "Ada");
        CHECK(!form.isValid());
        CHECK(form.error("email") == "Enter a valid email address");
        CHECK(form.error("age") == "Must be between 18 and 120");
        CHECK(!form.isDirty());

        int validationEvents = 0;
        std::string lastField;
        form.onValidationChanged([&](FormModel&, const std::string& fieldName, const std::string&) {
            ++validationEvents;
            lastField = fieldName;
        });

        name.set("");
        CHECK(form.error("name").find("This field is required") == 0);
        CHECK(form.isDirty() && form.isDirty("name"));
        CHECK(validationEvents >= 1 && lastField == "name");
        CHECK(!form.submit());          // invalid form cannot submit

        int submits = 0;
        form.onSubmit([&](FormModel&) { ++submits; });
        name.set("Grace");
        mail.set("grace@example.com");
        age.set(30);
        CHECK(form.isValid());
        CHECK(form.submit() && submits == 1);

        form.reset();
        CHECK(form.value<std::string>("name") == "Ada");
        CHECK(name.get() == "Ada" && mail.get() == "not-an-email" && age.get() == 17);
        CHECK(!form.isDirty());
        CHECK(!form.isValid());         // initial email was invalid
    }

    /* 10. Typed field lookup, manual validation mode and clearing errors. */
    {
        Property<std::string> code("abc");
        FormModel form;
        form.add("code", code, minLength(4, "too short"));
        Property<std::string>* typed = form.field<std::string>("code");
        CHECK(typed == &code);
        CHECK(form.field<int>("code") == nullptr);
        CHECK(form.error("code") == "too short");

        form.autoValidate(false);
        code.set("abcd");
        CHECK(form.error("code") == "too short");   // not revalidated
        CHECK(form.validateField("code").empty());
        CHECK(form.isValid());

        code.set("a");
        CHECK(!form.validate());
        CHECK(form.error("code") == "too short");
        form.clearErrors();
        CHECK(form.isValid());
        form.clear();
        CHECK(form.fieldCount() == 0 && form.field<std::string>("code") == nullptr);
    }

    if (failures == 0) std::printf("binding_test: all checks passed\n");
    else std::printf("binding_test: %d failure(s)\n", failures);
    return failures ? 1 : 0;
}
