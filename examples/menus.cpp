/*
 * CUI++ example - Menus & popovers
 * --------------------------------
 * Demonstrates the menu bar, dropdown menus, context menus, popovers,
 * tooltips and the guided tour overlay.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <memory>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Menus & popovers")
                .size(880, 720)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(BoxStyle().pad(0).gap(0).width(Size::fill()));

    Label& status = root.add<Label>("Nothing selected yet");

    /* ---- Menu bar: File / Help --------------------------------------- */
    MenuBar& bar = root.add<MenuBar>();
    MenuBarMenu& file = bar.add<MenuBarMenu>("File");
    file.add<MenuItem>("Open", MenuItemOptions()
                           .icon(CUI_ICON_FOLDER).shortcut("Ctrl O"))
        .onClick([&](MenuItem&) { status.setText("File > Open"); });
    file.add<MenuItem>("Save", MenuItemOptions()
                           .icon(CUI_ICON_CHECK).shortcut("Ctrl S"))
        .onClick([&](MenuItem&) { status.setText("File > Save"); });
    file.add<MenuSeparator>();
    file.add<MenuItem>("Exit", MenuItemOptions().shortcut("Alt F4"))
        .onClick([&](MenuItem&) { status.setText("File > Exit"); });

    MenuBarMenu& help = bar.add<MenuBarMenu>("Help", MenuBarMenuOptions().mnemonic('H'));
    help.add<MenuItem>("About", MenuItemOptions().icon(CUI_ICON_SETTINGS))
        .onClick([&](MenuItem&) { status.setText("Help > About"); });

    Column& body = root.add<Column>(
        BoxStyle().pad(26).gap(14).width(Size::fill()).scrollY(true));

    body.add<Heading>("Menus & popovers", 1);

    /* ---- Dropdown menu ------------------------------------------------ */
    Menu& actions = body.add<Menu>("Actions",
                                   MenuOptions().placement(Placement::BottomEnd));
    actions.add<MenuLabel>("Export format");
    actions.add<MenuItem>("PDF", MenuItemOptions()
                              .icon(CUI_ICON_FILE_TEXT).shortcut("Ctrl P"))
        .onClick([&](MenuItem&) { status.setText("Exported PDF"); });
    actions.add<MenuItem>("Copy link", MenuItemOptions()
                              .icon(CUI_ICON_COPY).checked())
        .onClick([&](MenuItem&) { status.setText("Link copied"); });
    actions.add<MenuSeparator>();
    actions.add<MenuItem>("Delete", MenuItemOptions()
                              .icon(CUI_ICON_TRASH_2).danger())
        .onClick([&](MenuItem&) { status.setText("Deleted"); });

    /* Icon-only menu: ellipsis button with the label as its tooltip. */
    Menu& more = body.add<Menu>("More options",
                                MenuOptions().iconOnly(true).placement(Placement::BottomEnd));
    more.add<MenuItem>("Rename").onClick([&](MenuItem&) { status.setText("Rename"); });
    more.add<MenuItem>("Duplicate", MenuItemOptions().disabled())
        .onClick([&](MenuItem&) { status.setText("Duplicate"); });

    /* ---- Popover: created early, adopted right after its anchor button - */
    std::unique_ptr<Popover> popupHolder = make<Popover>("Filters");
    Popover* popup = popupHolder.get();
    popup->options().placement(Placement::BottomEnd).width(260).pad(14).gap(10);
    popup->add<CheckBox>("Case sensitive", false);
    popup->add<Slider>("Opacity", 0.8f, 0.0f, 1.0f);

    Button& filterBtn = body.add<Button>("Filters", ButtonStyle::Secondary);
    filterBtn.onClick([popup](Button&) { popup->toggle(); });
    body.adopt(std::move(popupHolder)); // anchored to the button above

    /* ---- Context menu: anchored to the previous component ------------- */
    body.add<Button>("Right-click me", ButtonStyle::Outline);
    ContextMenu& ctx = body.add<ContextMenu>("Row actions");
    ctx.add<MenuItem>("Copy", MenuItemOptions().icon(CUI_ICON_COPY).shortcut("Ctrl C"))
        .onClick([&](MenuItem&) { status.setText("Context > Copy"); });
    ctx.add<MenuItem>("Inspect", MenuItemOptions().icon(CUI_ICON_EYE))
        .onClick([&](MenuItem&) { status.setText("Context > Inspect"); });

    /* ---- Tooltip: describes the component painted before it ----------- */
    body.add<Button>("Save", ButtonStyle::Primary);
    body.add<Tooltip>("Ctrl S - save the document");

    /* ---- Guided tour: immediate style, after the controls it points at */
    Tour tour(std::vector<TourStep>{
        TourStep("Welcome", "This button starts the guided tour."),
        TourStep("Menus", "Open the Actions menu to see menu items.", Placement::Right)
    }, -1);
    tour.options().width(290).nextLabel("Next").backLabel("Back").doneLabel("Done");
    tour.onEvent([&](Tour&, TourEvent e) {
        const char* text = "Tour finished";
        if (e == TourEvent::Next) text = "Tour: next step";
        else if (e == TourEvent::Back) text = "Tour: previous step";
        else if (e == TourEvent::Skipped) text = "Tour skipped";
        status.setText(text);
    });

    bool targetCaptured = false;
    app.onFrame([&](Frame& f) {
        if (f.button("Start guided tour", ButtonStyle::Primary)) {
            tour.start(0);
            targetCaptured = false;
        }
        if (tour.step() == 0 && !targetCaptured) {
            tour.stepAt(0).setTarget(f.lastId()); // capture the button's id
            targetCaptured = true;
        }
        tour.paint(f);
        if (f.shortcut(0, CUI_KEY_Q)) app.quit();
    });

    body.add<MutedText>("Press Q to quit");
    return app.run();
}
