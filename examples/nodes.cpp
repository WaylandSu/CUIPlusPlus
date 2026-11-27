/*
 * CUI++ example - Node editor
 * ---------------------------
 * A retained graph: NodeEditor owns its view, wires and event callbacks;
 * each Node owns its position and children (pins + ordinary widgets).
 * Drag cards to move them, drag from a pin to a compatible pin to wire them,
 * click a wire and press Delete to remove it.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <string>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Node editor")
                .size(980, 760)
                .accent(Accent::Violet));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(10).width(Size::fill()).scrollY(true));

    root.add<Heading>("Node editor", 1);
    root.add<SecondaryText>(
        "Pan with the middle button, zoom with the wheel, drag pins to connect. "
        "Click a card or wire and press Delete.");
    Label& status = root.add<Label>("Ready");

    NodeEditor& graph = root.add<NodeEditor>(
        "material",
        NodeEditorOptions().height(Size::px(480)).minimap(true).zoomRange(0.5f, 2.0f));
    graph.view().set(0.0f, 0.0f);

    /* ---- nodes --------------------------------------------------------- */
    Node& texture = graph.add<Node>(1, "Texture", 30.0f, 30.0f,
                                    NodeOptions().width(150.0f).icon("image"));
    texture.add<NodePin>(11, "Color", PinDirection::Output, PinOptions().type(1))
        .onLinkChange([&](NodePin&, bool linked) {
            status.setText(linked ? "Texture output linked" : "Texture output free");
        });

    Node& tint = graph.add<Node>(2, "Tint", 240.0f, 30.0f,
                                 NodeOptions().width(170.0f));
    tint.add<NodePin>(21, "Color", PinDirection::Input, PinOptions().type(1));
    tint.add<NodePin>(22, "Result", PinDirection::Output, PinOptions().type(1));
    tint.add<NodeContent>().add<Slider>("Strength", 0.6f, 0.0f, 1.0f);

    Node& output = graph.add<Node>(3, "Material output", 460.0f, 30.0f,
                                   NodeOptions().width(180.0f));
    output.add<NodePin>(31, "Base color", PinDirection::Input, PinOptions().type(1));
    output.add<NodePin>(32, "Roughness", PinDirection::Input, PinOptions().type(2));
    output.add<NodeContent>().add<Slider>("Roughness", 0.4f, 0.0f, 1.0f);

    /* The application owns the wires; ids are assigned by addLink(). */
    graph.addLink(11, 21);

    graph.onLinkCreated([&](NodeEditor&, int linkId, int from, int to) {
        char msg[128];
        std::snprintf(msg, sizeof msg, "Created wire %d: pin %d -> pin %d", linkId, from, to);
        status.setText(msg);
    });
    graph.onLinkRemoved([&](NodeEditor&, int linkId) {
        char msg[64];
        std::snprintf(msg, sizeof msg, "Removed wire %d", linkId);
        status.setText(msg);
    });
    graph.onNodeDeleted([&](NodeEditor&, int nodeId) {
        char msg[64];
        std::snprintf(msg, sizeof msg, "Deleted node %d", nodeId);
        status.setText(msg);
    });

    /* ---- programmatic controls (also show the trigger() escape hatch) --- */
    Row& actions = root.add<Row>(BoxStyle().gap(8));
    actions.add<Button>("Reset view", ButtonStyle::Outline).onClick([&](Button&) {
        graph.view().set(0.0f, 0.0f);
        graph.view().setZoom(1.0f);
        status.setText("View reset");
    });
    actions.add<Button>("Add sample wire", ButtonStyle::Outline).onClick([&](Button&) {
        graph.triggerLinkCreated(22, 31);
    });
    actions.add<Button>("Drop last wire", ButtonStyle::Outline).onClick([&](Button&) {
        const std::vector<NodeLink>& wires = graph.links();
        if (!wires.empty()) graph.triggerLinkRemoved(wires.back().id());
    });

    bool announced = false;
    app.onFrame([&](Frame&) {
        if (!announced) {
            announced = true;
            char msg[96];
            std::snprintf(msg, sizeof msg, "Graph ready: %d nodes, %d wire(s)",
                          static_cast<int>(graph.childCount()),
                          static_cast<int>(graph.links().size()));
            status.setText(msg);
        }
    });

    return app.run();
}
