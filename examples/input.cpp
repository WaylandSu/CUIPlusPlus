/*
 * CUI++ example - Text input widgets
 * ----------------------------------
 * Demonstrates the complete text-input family: TextInput / TextArea /
 * SearchInput / NumberInput / TagInput / OtpInput / MoneyInput, with fluent
 * options and onChange / onSubmit callbacks.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Text input widgets")
                .size(760, 860)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(28).gap(12).width(Size::fill()).scrollY(true));

    root.add<Heading>("Text input", 1);
    Label& status = root.add<Label>("Nothing submitted yet");

    /* ---- Single-line input ------------------------------------------ */
    TextInput& name = root.add<TextInput>("Type your name", "Ada");
    name.options().label("Name").hint("This is shown on your profile");
    name.onChange([&](TextInput&, const std::string& v) {
        char buf[128]; std::snprintf(buf, sizeof buf, "Name changed: %s", v.c_str());
        status.setText(buf);
    });
    name.onSubmit([&](TextInput&, const std::string& v) {
        char buf[128]; std::snprintf(buf, sizeof buf, "Submitted: %s", v.c_str());
        status.setText(buf);
    });

    TextInput& password = root.add<TextInput>("Password", "");
    password.options().label("Password").password(true).clearable(true);
    password.onChange([&](TextInput&, const std::string& v) {
        char buf[64]; std::snprintf(buf, sizeof buf, "Password length = %d", (int)v.size());
        status.setText(buf);
    });

    TextInput& url = root.add<TextInput>("example.com", "");
    url.options().label("Website").prefix("https://").width(Size::px(320));

    /* ---- Multi-line text area --------------------------------------- */
    TextArea& notes = root.add<TextArea>("Write a few lines...");
    notes.options().label("Notes").height(120.0f).hint("Word wrap enabled");
    notes.onChange([&](TextArea&, const std::string& v) {
        char buf[80]; std::snprintf(buf, sizeof buf, "Notes: %d chars", (int)v.size());
        status.setText(buf);
    });

    /* ---- Search ------------------------------------------------------ */
    SearchInput& search = root.add<SearchInput>("Search files...");
    search.options().label("Search").clearable(true);
    search.onSubmit([&](SearchInput&, const std::string& v) {
        char buf[128]; std::snprintf(buf, sizeof buf, "Search: %s", v.c_str());
        status.setText(buf);
    });

    /* ---- Number ------------------------------------------------------ */
    NumberInput& qty = root.add<NumberInput>(1.0, 0.0, 99.0);
    qty.options().label("Quantity").step(1.0).decimals(0).suffix("pcs");
    qty.onChange([&](NumberInput&, double v) {
        char buf[64]; std::snprintf(buf, sizeof buf, "Quantity = %.0f", v);
        status.setText(buf);
    });

    /* ---- Tags / OTP / Money ------------------------------------------ */
    TagInput& tags = root.add<TagInput>("C++, CUI");
    tags.options().label("Topics").placeholder("Add a topic").maxTags(5);
    tags.onChange([&](TagInput&, const std::string& v) {
        char buf[160]; std::snprintf(buf, sizeof buf, "Tags: %s", v.c_str());
        status.setText(buf);
    });

    OtpInput& otp = root.add<OtpInput>(6);
    otp.onChange([&](OtpInput&, const std::string& v) {
        char buf[80]; std::snprintf(buf, sizeof buf, "OTP: %s", v.c_str());
        status.setText(buf);
    });
    root.add<MutedText>("Fill all 6 boxes to fire the OTP callback");

    MoneyInput& price = root.add<MoneyInput>(19.99);
    price.options().label("Price").symbol("$").code("USD").decimals(2).hint("Tax included");
    price.onChange([&](MoneyInput&, double v) {
        char buf[64]; std::snprintf(buf, sizeof buf, "Price = $%.2f", v);
        status.setText(buf);
    });

    root.add<MutedText>("Press Q to quit");
    app.onFrame([&](Frame& f) {
        if (f.shortcut(0, CUI_KEY_Q)) app.quit();
    });
    return app.run();
}
