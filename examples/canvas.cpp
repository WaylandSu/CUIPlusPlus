/*
 * CUI++ example - Capture & custom drawing
 * -----------------------------------------
 * A self-painted canvas (rects, gradients, lines, arcs, text, a clip region),
 * geometry/text queries, color helpers, a dot-matrix display and clipboard.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

static Frame* g_frame = nullptr;

int main() {
    App app(AppConfig()
                .title("CUI++ - Custom drawing")
                .size(760, 920)
                .accent(Accent::Violet));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(12).width(Size::fill()).scrollY(true));

    root.add<Heading>("Capture & custom drawing", 1);
    Label& status = root.add<Label>("Click or hover the canvas");

    /* ---- Color helpers ------------------------------------------------- */
    root.add<Heading>("Color helpers", 3);
    Color blend = Frame::mix(Color::accent(), Color::foreground(), 0.4f);
    Color faded = Frame::alpha(blend, 0.7f);
    Color warm = Frame::oklch(0.72f, 0.12f, 35.0f);
    (void)blend; (void)faded; (void)warm;
    root.add<SecondaryText>("mix() / alpha() / oklch() produce plain CUI colors");

    /* ---- Text measurement ---------------------------------------------- */
    root.add<Heading>("Text measurement", 3);
    Label& metrics = root.add<Label>("measuring...");

    /* ---- Canvas -------------------------------------------------------- */
    root.add<Heading>("Canvas", 3);
    Canvas& canvas = root.add<Canvas>(Size::fill(), Size::px(260));
    canvas.onPaint([&](Canvas& self, Frame& f, const Rect& r) {
        f.drawRect(r, Corners::uniform(12), Color::surface());
        f.drawRectBorder(r, Corners::uniform(12), Color::unset(), Color::border(), 1.0f);

        /* a clipped gradient band */
        Rect band(r.x() + 12, r.y() + 12, r.w() - 24, 64);
        {
            ClipScope clip(f.native(), band);
            f.drawRectGradient(band, Corners::uniform(8),
                               Frame::mix(Color::accent(), Color::foreground(), 0.4f), warm);
            f.drawText(FontRole::Medium, 13.0f, Vec2(r.x() + 24, r.y() + 30),
                       Color::foreground(), "clipped gradient band");
        }

        /* circles and an arc */
        f.drawCircle(Vec2(r.x() + 54, r.y() + 150), 32.0f, faded);
        f.drawArc(Vec2(r.x() + 150, r.y() + 150), 34.0f,
                  0.0f, 4.2f, 6.0f, Color::accent());

        /* polygon and polyline */
        std::vector<Vec2> tri;
        tri.push_back(Vec2(r.x() + 220, r.y() + 180));
        tri.push_back(Vec2(r.x() + 270, r.y() + 120));
        tri.push_back(Vec2(r.x() + 320, r.y() + 180));
        f.drawPolygon(tri, warm);
        std::vector<Vec2> line;
        line.push_back(Vec2(r.x() + 340, r.y() + 130));
        line.push_back(Vec2(r.x() + 400, r.y() + 175));
        line.push_back(Vec2(r.x() + 460, r.y() + 130));
        f.drawPolyline(line, 3.0f, Color::accent());

        /* crosshair follows the mouse while hovering */
        if (self.hovered()) {
            Vec2 mp = self.mouse();
            f.drawLine(Vec2(r.x(), r.y() + mp.y()), Vec2(r.x() + r.w(), r.y() + mp.y()),
                       1.0f, Color::border());
            f.drawLine(Vec2(r.x() + mp.x(), r.y()), Vec2(r.x() + mp.x(), r.y() + r.h()),
                       1.0f, Color::border());
        }
    });

    /* ---- Dot-matrix display -------------------------------------------- */
    root.add<Heading>("Dot display", 3);
    DotDisplay& dots = root.add<DotDisplay>(
        "12:34", DotDisplayOptions().pitch(4).accent());
    dots.options().marquee();

    /* ---- Clipboard ----------------------------------------------------- */
    root.add<Heading>("Clipboard", 3);
    root.add<Button>("Copy text", ButtonStyle::Outline)
        .onClick([&](Button&) {
            if (g_frame) g_frame->setClipboard("Hello from CUI++");
            status.setText("Copied to clipboard");
        });
    root.add<Button>("Paste", ButtonStyle::Outline)
        .onClick([&](Button&) {
            status.setText("Clipboard: " + (g_frame ? g_frame->getClipboard() : ""));
        });

    bool measured = false;
    app.onFrame([&](Frame& f) {
        g_frame = &f;
        if (!measured) {
            TextMetrics m = f.measureText(FontRole::Medium, 14.0f, "Measure me");
            char msg[96];
            std::snprintf(msg, sizeof msg, "width=%.1f height=%.1f line=%.1f",
                          m.width(), m.height(), m.lineHeight());
            metrics.setText(msg);
            measured = true;
        }
    });

    return app.run();
}
