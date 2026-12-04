/*
 * CUI++ example - observables, data binding and form model
 * --------------------------------------------------------
 * Widgets do not own the application state here. Properties do. Bindings copy
 * values both ways, and FormModel layers validation / dirty tracking / submit
 * over the same properties.
 *
 * Demonstrates:
 *   - Property<T> change notification and derived properties
 *   - one-way binding (model -> label) and two-way binding (input <-> model)
 *   - two widgets sharing one property (Select + Segmented)
 *   - custom accessor binding for widgets without a built-in adapter
 *     (PropFloat with an event, Progress as a read-only view)
 *   - FormModel validators, error propagation, reset and submit
 */
#include <cui++/cui++.hpp>
#include <cui++/binding.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cuiplus;

/* Keep a derived "dirty" label in sync with the form's initial-value snapshot. */
template <class T>
static void watchDirty(Property<T>& property, FormModel& form, Property<std::string>& out) {
    property.onChange([&form, &out](const T&, const T&) {
        out.set(form.isDirty() ? "Unsaved changes" : "No changes");
    });
}

int main() {
    /* ---------------- view model ---------------- */
    Property<std::string> name("Ada");
    Property<std::string> mail("ada@example.com");
    Property<double> budget(2500.0);
    Property<int> plan(1);
    Property<bool> newsletter(true);
    Property<float> completion(0.35f);

    Property<std::string> nameError, mailError, budgetError;
    Property<std::string> status("Fill in the form and press Save");
    Property<std::string> receipt("Nothing submitted yet");
    Property<std::string> summary("Editing: Ada");
    Property<std::string> dirty("No changes");
    Property<std::string> planText("Plan: Pro");

    FormModel form;
    form.add("name", name, required(), minLength(2, "At least 2 characters"), maxLength(24));
    form.add("email", mail, required(), email());
    form.add("budget", budget, inRange(100.0, 10000.0));
    form.add("plan", plan);
    form.add("newsletter", newsletter);

    form.onValidationChanged([&](FormModel&, const std::string& field, const std::string& message) {
        if (field == "name") nameError.set(message);
        else if (field == "email") mailError.set(message);
        else if (field == "budget") budgetError.set(message);
    });
    form.onSubmit([&](FormModel& model) {
        char buffer[256];
        std::snprintf(buffer, sizeof buffer, "Saved %s | %s | $%.0f/mo | plan %d",
                      model.value<std::string>("name").c_str(),
                      model.value<std::string>("email").c_str(),
                      model.value<double>("budget"), model.value<int>("plan"));
        receipt.set(buffer);
        status.set("Submitted successfully");
    });
    form.validate();

    /* Derived properties: plain observers, no binding machinery needed. */
    name.onChange([&](const std::string& value) { summary.set("Editing: " + value); });
    plan.onChange([&](int index) {
        static const char* names[] = {"Starter", "Pro", "Team"};
        planText.set(std::string("Plan: ") +
                     (index >= 0 && index < 3 ? names[index] : "unknown"));
    });
    watchDirty(name, form, dirty);
    watchDirty(mail, form, dirty);
    watchDirty(budget, form, dirty);
    watchDirty(plan, form, dirty);
    watchDirty(newsletter, form, dirty);

    /* ---------------- UI ---------------- */
    App app(AppConfig()
                .title("CUI++ - Binding showcase")
                .size(760, 780)
                .theme(Theme::Light)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(24).gap(10).width(Size::fill()).scrollY(true));

    root.add<Heading>("Binding & form model", 1);
    root.add<MutedText>("Every control below reads/writes a Property; validation flows back through properties.");

    root.add<Label>("Name");
    TextInput& nameInput = root.add<TextInput>("Your name");
    MutedText& nameHint = root.add<MutedText>("");

    root.add<Label>("Email");
    TextInput& mailInput = root.add<TextInput>("you@example.com");
    MutedText& mailHint = root.add<MutedText>("");

    root.add<Label>("Monthly budget");
    NumberInput& budgetInput = root.add<NumberInput>(2500.0, 0.0, 20000.0);
    MutedText& budgetHint = root.add<MutedText>("");

    root.add<Label>("Plan (two widgets, one property)");
    std::vector<std::string> plans{"Starter", "Pro", "Team"};
    Select& planSelect = root.add<Select>(plans, 1);
    Segmented& planSegment = root.add<Segmented>(plans, 1);
    Label& planLabel = root.add<Label>("");

    Toggle& newsToggle = root.add<Toggle>("Email me product news", true);

    root.add<Label>("Completion (custom bindings)");
    PropFloat& completionEditor = root.add<PropFloat>("Completion", 0.35f);
    Progress& completionBar = root.add<Progress>(0.35f);

    Label& statusLabel = root.add<Label>("Fill in the form and press Save");
    Label& receiptLabel = root.add<Label>("Nothing submitted yet");
    Label& summaryLabel = root.add<Label>("Editing: Ada");
    Label& dirtyLabel = root.add<Label>("No changes");

    Row& actions = root.add<Row>(BoxStyle().gap(8));
    actions.add<Button>("Save", ButtonStyle::Primary).onClick([&](Button&) {
        if (!form.submit()) status.set("Fix the validation errors before saving");
    });
    actions.add<Button>("Reset", ButtonStyle::Outline).onClick([&](Button&) {
        form.reset();
        status.set("Restored the original values");
    });
    actions.add<Button>("Load preset", ButtonStyle::Outline).onClick([&](Button&) {
        name.set("Grace");              // widgets update from the model
        mail.set("grace@example.com");
        budget.set(3200.0);
        plan.set(2);
        status.set("Preset loaded into the properties");
    });

    /* ---------------- wiring ---------------- */
    BindingGroup bindings;
    bindings.bindText(name, nameInput);
    bindings.bindText(nameError, nameHint);
    bindings.bindText(mail, mailInput);
    bindings.bindText(mailError, mailHint);
    bindings.bindText(budgetError, budgetHint);
    bindings.bindValue(budget, budgetInput);
    bindings.bindValue(newsletter, newsToggle);
    bindings.bindIndex(plan, planSelect);
    bindings.bindIndex(plan, planSegment);
    bindings.bindText(status, statusLabel);
    bindings.bindText(receipt, receiptLabel);
    bindings.bindText(summary, summaryLabel);
    bindings.bindText(dirty, dirtyLabel);
    bindings.bindText(planText, planLabel);

    /* Custom two-way adapter: PropFloat has value()/setValue() and onChange()
     * but no built-in trait. Binding::watch installs the widget -> model side
     * through a weak state, so teardown is safe. */
    Binding<float>& completionBinding = bindings.add(
        completion,
        [&]() { return completionEditor.value(); },
        [&](const float& value) { completionEditor.setValue(value); });
    completionBinding.watch([&](Binding<float>::SourceCallback push) {
        completionEditor.onChange([push](PropFloat&, float) { push(); });
    });

    /* Custom one-way adapter: Progress is a display-only value view. */
    bindings.add(completion,
                 [&]() { return completionBar.value(); },
                 [&](const float& value) { completionBar.setValue(value); });

    return app.run();
}
