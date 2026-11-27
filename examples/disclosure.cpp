/*
 * CUI++ example - Disclosure & presentation containers
 * -----------------------------------------------------
 * Resizable split panes, a carousel, a flickable card stack, a spotlight
 * card, hover cards, expandable text/cards, a reorderable list, swipe
 * actions, a table of contents and a confirm popover.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

/* A tiny widget that marks a section heading for the table of contents. */
class TocAnchor : public Widget {
public:
    explicit TocAnchor(std::string name) : name_(std::move(name)) {}
    void paint(Frame& f) override { f.tocAnchor(name_.c_str()); }
private:
    std::string name_;
};

/* Fill a pane with a heading and a line of secondary text. */
static void fill(Container& pane, const char* title, const char* body) {
    pane.add<Heading>(title, 4);
    pane.add<SecondaryText>(body);
}

int main() {
    App app(AppConfig()
                .title("CUI++ - Disclosure")
                .size(980, 1120)
                .accent(Accent::Violet));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(12).width(Size::fill()).scrollY(true));

    root.add<Heading>("Disclosure & presentation", 1);
    Label& status = root.add<Label>("Interact with the widgets below");

    /* ---- Split --------------------------------------------------------- */
    root.add<Heading>("Resizable split", 3);
    Split& split = root.add<Split>("split",
                                   SplitOptions().height(Size::px(150)), 0.4f);
    fill(split.first(), "Left pane", "Drag the divider to resize");
    fill(split.second(), "Right pane", "Two independent child containers");

    /* ---- Carousel ------------------------------------------------------ */
    root.add<Heading>("Carousel", 3);
    Carousel& carousel = root.add<Carousel>(
        "carousel", CarouselOptions().height(150).loop());
    for (int i = 0; i < 3; ++i) {
        char t[40];
        std::snprintf(t, sizeof t, "Slide %d", i + 1);
        fill(carousel.addSlide(), t, "Use the arrows or dots to navigate");
    }
    carousel.onChange([&](Carousel&, int index) {
        char buf[60];
        std::snprintf(buf, sizeof buf, "Slide %d shown", index + 1);
        status.setText(buf);
    });

    /* ---- Card stack ---------------------------------------------------- */
    root.add<Heading>("Card stack", 3);
    CardStack& stack = root.add<CardStack>(
        "deck", CardStackOptions().width(Size::fill()).height(150).visible(3));
    for (int i = 0; i < 3; ++i) {
        char t[40];
        std::snprintf(t, sizeof t, "Card %d", i + 1);
        fill(stack.addCard(), t, "Flick the top card left or right");
    }
    stack.onFlick([&](CardStack&, int dir) {
        status.setText(dir < 0 ? "Flicked left" : "Flicked right");
    });

    /* ---- Spotlight ----------------------------------------------------- */
    root.add<Heading>("Spotlight", 3);
    Spotlight& spot = root.add<Spotlight>(
        SpotlightOptions().width(Size::fill()).height(Size::px(90)).beam());
    spot.add<Heading>("Move the pointer here", 4);
    spot.add<SecondaryText>("A soft light follows the pointer across the card");

    /* ---- Expandable text / card ---------------------------------------- */
    root.add<Heading>("Expandable", 3);
    ExpandableText& more = root.add<ExpandableText>(
        "bio",
        "CUI++ wraps the CUI immediate-mode library with plain C++11 objects. "
        "Every control keeps its own state and exposes lambda callbacks, so no "
        "global variables are needed. This text is clamped to a few lines until "
        "you press Show more.",
        ExpandableTextOptions().lines(2));
    more.onChange([&](ExpandableText&, bool open) {
        status.setText(open ? "Text expanded" : "Text collapsed");
    });

    ExpandableCard& card = root.add<ExpandableCard>(
        "Details", ExpandableCardOptions()
                       .description("Click the header")
                       .icon("info")
                       .badge("new")
                       .badgeTone(Tone::Info));
    card.add<Label>("Hidden body revealed with a height spring");
    card.onToggle([&](ExpandableCard& c) {
        status.setText(c.isOpen() ? "Card opened" : "Card closed");
    });

    /* ---- Hover card (anchored to the previous component) --------------- */
    root.add<Heading>("Hover card", 3);
    root.add<Label>("Hover over the badge below");
    HoverCard& hover = root.add<HoverCard>(
        "profile", HoverCardOptions().placement(Placement::BottomStart).width(220));
    hover.add<Heading>("Ada Lovelace", 5);
    hover.add<SecondaryText>("Engineer");

    /* ---- Reorderable list ---------------------------------------------- */
    root.add<Heading>("Reorderable list", 3);
    Reorder& reorder = root.add<Reorder>("order");
    const char* items[] = {"Alpha", "Beta", "Gamma"};
    for (int i = 0; i < 3; ++i) {
        reorder.addRow().add<Label>(items[i]);
    }
    reorder.onChange([&](Reorder&) { status.setText("Order changed"); });

    /* ---- Swipe actions ------------------------------------------------- */
    root.add<Heading>("Swipe row", 3);
    SwipeItem& swipe = root.add<SwipeItem>(
        "mail", std::vector<SwipeAction>(),
        std::vector<SwipeAction>{SwipeAction("trash", "Delete", Tone::Danger)});
    swipe.add<Label>("Swipe me to the left");
    swipe.onAction([&](SwipeItem&, int) { status.setText("Swipe action chosen"); });

    /* ---- Table of contents --------------------------------------------- */
    root.add<Heading>("Table of contents", 3);
    Toc& toc = root.add<Toc>(
        "doc", std::vector<TocItem>{
                   TocItem("Introduction", "intro", 0),
                   TocItem("Usage", "usage", 1)});
    toc.onChange([&](Toc&, int idx) {
        char buf[60];
        std::snprintf(buf, sizeof buf, "TOC section %d active", idx);
        status.setText(buf);
    });
    ScrollView& doc = root.add<ScrollView>(BoxStyle().height(Size::px(120)));
    doc.add<TocAnchor>("intro");
    doc.add<Heading>("Introduction", 4);
    doc.add<SecondaryText>("First section of the scroll area");
    doc.add<TocAnchor>("usage");
    doc.add<Heading>("Usage", 4);
    doc.add<SecondaryText>("Second section of the scroll area");

    /* ---- Confirm popover ----------------------------------------------- */
    root.add<Heading>("Confirm popover", 3);
    Button& delBtn = root.add<Button>("Delete file", ButtonStyle::Danger);
    /* The confirm popover anchors to the component painted right before it. */
    ConfirmPopover& confirm = root.add<ConfirmPopover>(
        "del", ConfirmPopoverOptions()
                   .title("Delete this file?")
                   .description("This cannot be undone")
                   .confirmLabel("Delete")
                   .danger());
    confirm.onConfirm([&](ConfirmPopover&) { status.setText("Confirmed"); });
    delBtn.onClick([&](Button&) { confirm.toggle(); });

    return app.run();
}
