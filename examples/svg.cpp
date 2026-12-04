/*
 * CUI++ example - SVG image drawing
 * ---------------------------------
 * The SVG header is opt-in: include it explicitly, then use Svg like Image.
 * Each SVG is parsed once and rasterized once per size into a cached Texture.
 */
#include <cui++/cui++.hpp>
#include <cui++/svg.hpp>

#include <memory>

using namespace cuiplus;

static const char* kGradientIcon =
    "<svg xmlns='http://www.w3.org/2000/svg' width='96' height='96' viewBox='0 0 96 96'>"
    "  <defs>"
    "    <linearGradient id='g' x1='0%' y1='0%' x2='100%' y2='100%'>"
    "      <stop offset='0%' stop-color='#4f8cff'/>"
    "      <stop offset='100%' stop-color='#a94bff'/>"
    "    </linearGradient>"
    "  </defs>"
    "  <rect x='6' y='6' width='84' height='84' rx='20' fill='url(#g)'/>"
    "  <path d='M 24 60 C 34 34, 62 34, 72 60' fill='none' stroke='white'"
    "        stroke-width='6' stroke-linecap='round'/>"
    "</svg>";

static const char* kPathIcon =
    "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 64'>"
    "  <g transform='translate(32 32) rotate(45) translate(-32 -32)'>"
    "    <path d='M12 12 L52 12 L52 52 L12 52 Z M22 22 L42 22 L42 42 L22 42 Z'"
    "          fill='#ff6b6b' fill-rule='evenodd'/>"
    "  </g>"
    "  <circle cx='32' cy='32' r='6' fill='#ffd166'/>"
    "</svg>";

int main(void) {
    App app(AppConfig()
                .title("CUI++ SVG")
                .size(420, 300)
                .theme(Theme::Light)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(24).gap(14).width(Size::fill()).bg(Color::surfaceMuted()));

    root.add<Heading>("SVG images", 1);
    root.add<MutedText>("Parsed once, rasterized once, cached as a texture.");

    /* Inline SVG data: no files needed. */
    std::unique_ptr<Svg> badge = Svg::fromMemory(kGradientIcon,
        SvgOptions().rasterSize(192, 192).width(Size::px(96)).height(Size::px(96)).radius(20));
    root.adopt(std::move(badge));

    /* Nonzero/even-odd holes + rotate transform, rasterized at 64px. */
    std::unique_ptr<Svg> ring = Svg::fromMemory(kPathIcon,
        SvgOptions().rasterSize(128, 128).width(Size::px(64)).height(Size::px(64)));
    root.adopt(std::move(ring));

    root.add<SecondaryText>("Gradient, rounded rect, bezier stroke, fill-rule and transform.");
    return app.run();
}
