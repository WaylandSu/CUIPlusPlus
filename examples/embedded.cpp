/*
 * CUI++ example - Embedded context (batch 31)
 * --------------------------------------------
 * Drive CUI without App: create a headless Context, pump frames yourself
 * (as you would from a Qt paint event or a game loop), then rasterize the
 * draw data with the built-in software renderer into a PNG.
 *
 * This is the escape hatch for embedding CUI++ into an existing windowing
 * system or custom main loop. Build with cuixx_embedded.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cuiplus;

int main() {
    /* Software renderer: no GPU, no window, produces pixels we can save. */
    SoftwareRenderer sw;
    if (!sw.valid()) {
        std::printf("FAIL: software renderer unavailable\n");
        return 1;
    }
    sw.setThreads(1);

    const int W = 640, H = 480;
    ContextDesc desc;
    desc.theme(Theme::Dark)
        .accent(Accent::Violet)
        .renderer(sw.iface());

    Context ctx(desc);
    if (!ctx.valid()) {
        std::printf("FAIL: context creation failed\n");
        return 1;
    }
    ctx.setViewport(static_cast<float>(W), static_cast<float>(H), 1.0f);

    /* A normal retained widget tree - identical to the App-based examples. */
    Window win("Embedded");
    Column& root = win.add<Column>(
        BoxStyle().pad(24).gap(12).width(Size::fill()));
    root.add<Heading>("Embedded context", 1);
    root.add<Label>("No App, no event loop - frames pumped manually.");

    Button& btn = root.add<Button>("Click me");
    int clicks = 0;
    btn.onClick([&](Button&) { ++clicks; });
    root.add<Slider>("Volume", 40.0f, 0.0f, 100.0f);
    root.add<Toggle>("Embedded toggle", true);

    std::vector<unsigned char> pixels(static_cast<std::size_t>(W * H * 4), 0);

    /* Pump a few frames, rasterizing each one. Inject a click on frame 2. */
    bool saved = false;
    for (int i = 0; i < 4; ++i) {
        if (i == 1) {
            Frame f = ctx.frame();
            f.injectMouseMove(60.0f, 90.0f);
            f.injectMouseButton(MouseButton::Left, true);
        }
        ctx.paint(win, 1.0f / 60.0f);

        const cui_draw_data* dd = ctx.drawData();
        if (dd) {
            sw.render(dd, &pixels[0], W, H, W * 4, SwFormat::Rgba);
            if (!saved) {
                saved = writePng("embedded.png", &pixels[0], W, H, W * 4);
            }
        }
    }

    std::printf("embedded: frames=4 clicks=%d png=%s draw=%s\n",
                clicks, saved ? "ok" : "skip",
                ctx.drawData() ? "ok" : "none");
    return saved ? 0 : 2;
}
