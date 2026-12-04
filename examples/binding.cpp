/*
 * CUI++ example - observable properties, data binding and a form model
 * ---------------------------------------------------------------------
 * The form owns no widget pointers: widgets are bound to Property<T> objects,
 * and FormModel adds validation / dirty tracking / submit on top. Editing a
 * field updates its model immediately; validation errors flow back into labels
 * through ordinary observable properties.
 */
#include <cui++/cui++.hpp>
#include <cui++/binding.hpp>

#include <cstdio>
#include <string>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Binding & form model")
                .size(760, 700)
                .accent(Accent::Blue));

    /* ---- view model ---- */
    Property<std::string> name("Ada");
    Property<std::string> mail("ada@example.com");
    Property<double> age(28.0);
    Property<bool> notifications(true);
    Property<int> theme(0);

    Property<std::string> nameError, emailError, ageError, status("Fill in the form");
    Property<std::string> summary;

    FormModel form;
    form.add("name", name, required(), minLength(2), maxLength(24));
    form.add("email", mail, required(), email());
    form.add("age", age, inRange(18.0, 120.0));
    form.add("notifications", notifications);
    form.add("theme", theme);

    form.onValidationChanged([&](FormModel&, const std::string& field,
                                 const std::string& message) {
        if (field == "name") nameError.set(message);
        else if (field == "email") emailError.set(message);
        else if (field == "age") ageError.set(message);
    });
    form.onSubmit([&](FormModel& model) {
        char buffer[256];
        std::snprintf(buffer, sizeof buffer,
                      "Saved: %s, %s, age %.0f, theme %s",
                      model.value<std::string>("name").c_str(),
                      model.value<std::string>("email").c_str(),
                      model.value<double>("age"),
                      theme.get() == 0 ? "light" : "dark");
        status.set(buffer);
    });
    form.validate();
    theme.onChange([&](int index) {
        summary.set(index == 0 ? "Light theme" : "Dark theme");
    });
    summary.set("Light theme");

    /* ---- UI ---- */
    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(24).gap(10).width(Size::fill()).scrollY(true));

    root.add<Heading>("Profile", 1);
    root.add<SecondaryText>("Fields are two-way bound to observable properties");

    root.add<Label>("Name");
    TextInput& nameInput = root.add<TextInput>("Your name");
    MutedText& nameHint = root.add<MutedText>("");

    root.add<Label>("Email");
    TextInput& emailInput = root.add<TextInput>("you@example.com");
    MutedText& emailHint = root.add<MutedText>("");

    root.add<Label>("Age");
    NumberInput& ageInput = root.add<NumberInput>(28.0, 0.0, 150.0);
    MutedText& ageHint = root.add<MutedText>("");

    Toggle& notifyToggle = root.add<Toggle>("Email notifications", true);
    root.add<Label>("Theme");
    Select& themeSelect = root.add<Select>(std::vector<std::string>{"Light", "Dark"}, 0);
    Label& themeLabel = root.add<Label>("");

    Label& statusLabel = root.add<Label>("Fill in the form");
    Label& summaryLabel = root.add<Label>("");

    Row& actions = root.add<Row>(BoxStyle().gap(8));
    actions.add<Button>("Save", ButtonStyle::Primary).onClick([&](Button&) {
        if (!form.submit()) status.set("Fix the errors before saving");
    });
    actions.add<Button>("Reset", ButtonStyle::Outline).onClick([&](Button&) {
        form.reset();
        status.set("Restored the original values");
    });

    /* ---- wiring ---- */
    BindingGroup bindings;
    bindings.bindText(name, nameInput);
    bindings.bindText(nameError, nameHint);
    bindings.bindText(mail, emailInput);
    bindings.bindText(emailError, emailHint);
    bindings.bindText(ageError, ageHint);
    bindings.bindValue(age, ageInput);
    bindings.bindValue(notifications, notifyToggle);
    bindings.bindIndex(theme, themeSelect);
    bindings.bindText(status, statusLabel);
    bindings.bindText(summary, summaryLabel);

    return app.run();
}
