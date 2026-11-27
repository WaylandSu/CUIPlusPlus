/*
 * CUI++ example - Navigation widgets
 * ----------------------------------
 * Demonstrates Tabs, NavItem / NavSection (sidebar), Breadcrumb, Pagination,
 * Stepper and the bottom TabBar.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Navigation widgets")
                .size(860, 880)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(28).gap(14).width(Size::fill()).scrollY(true));

    root.add<Heading>("Navigation", 1);
    Label& status = root.add<Label>("Nothing navigated yet");

    /* ---- Tabs (underline + pill) ------------------------------------- */
    Tabs& tabs = root.add<Tabs>(std::vector<std::string>{"Overview", "Activity", "Settings"}, 0);
    tabs.options().variant(TabsVariant::Pill).fullWidth(true);
    tabs.onChange([&](Tabs&, int i) {
        char buf[96]; std::snprintf(buf, sizeof buf, "Tab = %d", i); status.setText(buf);
    });

    Tabs& underline = root.add<Tabs>(std::vector<std::string>{"One", "Two", "Three"}, 0);
    underline.options().variant(TabsVariant::Underline);
    underline.onChange([&](Tabs&, int i) {
        char buf[96]; std::snprintf(buf, sizeof buf, "Underline tab = %d", i); status.setText(buf);
    });

    /* ---- Sidebar: NavSection + NavItem -------------------------------- */
    root.add<NavSection>("Workspace");
    NavItem& inbox = root.add<NavItem>("Inbox", true);
    inbox.options().icon(CUI_ICON_INBOX).badge("12").group("main");
    inbox.onClick([&](NavItem&) { status.setText("Inbox selected"); });
    NavItem& files = root.add<NavItem>("Files", false);
    files.options().icon(CUI_ICON_FOLDER).group("main");
    files.onClick([&](NavItem&) { status.setText("Files selected"); });

    root.add<NavSection>("Account");
    NavItem& settings = root.add<NavItem>("Settings", false);
    settings.options().icon(CUI_ICON_SETTINGS).group("account");
    settings.onClick([&](NavItem&) { status.setText("Settings selected"); });

    /* ---- Breadcrumb --------------------------------------------------- */
    Breadcrumb& crumb = root.add<Breadcrumb>(
        std::vector<std::string>{"Home", "Projects", "CUI++"});
    crumb.onClick([&](Breadcrumb&, int i) {
        char buf[96]; std::snprintf(buf, sizeof buf, "Breadcrumb = %d", i); status.setText(buf);
    });

    /* ---- Pagination --------------------------------------------------- */
    Pagination& pages = root.add<Pagination>(10, 0);
    pages.onChange([&](Pagination&, int p) {
        char buf[96]; std::snprintf(buf, sizeof buf, "Page = %d", p); status.setText(buf);
    });

    /* ---- Stepper ------------------------------------------------------ */
    Stepper& steps = root.add<Stepper>(
        std::vector<std::string>{"Cart", "Shipping", "Payment", "Done"}, 1);
    steps.setCurrent(2);

    /* ---- Bottom tab bar ---------------------------------------------- */
    TabBar& bar = root.add<TabBar>(std::vector<TabBarItem>{
        TabBarItem(CUI_ICON_SEARCH, "Explore", 0),
        TabBarItem(CUI_ICON_INBOX, "Messages", 3),
        TabBarItem(CUI_ICON_CIRCLE_USER, "Profile", 0)
    }, 0);
    bar.options().labelsOnSelectedOnly(true);
    bar.onChange([&](TabBar&, int i) {
        char buf[96]; std::snprintf(buf, sizeof buf, "TabBar = %d", i); status.setText(buf);
    });

    root.add<MutedText>("Press Q to quit");
    app.onFrame([&](Frame& f) {
        if (f.shortcut(0, CUI_KEY_Q)) app.quit();
    });
    return app.run();
}
