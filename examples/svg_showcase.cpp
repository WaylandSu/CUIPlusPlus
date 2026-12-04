/*
 * CUI++ example - SVG showcase: text SVG and compiled binary SVG
 * --------------------------------------------------------------
 * Two opt-in headers, two ways to ship the same artwork:
 *
 *   svg.hpp        parses text SVG at runtime. Good for inline/dynamic art.
 *   svg_binary.hpp reads precompiled .cuivg records. No XML/path/style parser
 *                  in the executable; rasterization happens at any requested
 *                  resolution (useful for 4K / high-DPI displays).
 *
 * Build-time wiring (see CMakeLists.txt):
 *   - tools/svg_compile.cpp compiles assets/icons/*.svg -> build/*.cuivg
 *   - CUIXX_SVG_SRC_DIR points at the source SVG assets
 *   - CUIXX_ICON_DIR points at the generated .cuivg files
 */
#include <cui++/cui++.hpp>
#include <cui++/svg.hpp>
#include <cui++/svg_binary.hpp>

#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#ifndef CUIXX_SVG_SRC_DIR
#define CUIXX_SVG_SRC_DIR "."
#endif
#ifndef CUIXX_ICON_DIR
#define CUIXX_ICON_DIR "."
#endif

using namespace cuiplus;

static std::string sourceAsset(const char* name) {
    return std::string(CUIXX_SVG_SRC_DIR) + "/" + name + ".svg";
}
static std::string binaryAsset(const char* name) {
    return std::string(CUIXX_ICON_DIR) + "/" + name + ".cuivg";
}
static std::vector<unsigned char> readFile(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::binary);
    return std::vector<unsigned char>((std::istreambuf_iterator<char>(file)),
                                      std::istreambuf_iterator<char>());
}

/* Inline SVG: gradient fill, rounded rect, cubic stroke and even-odd hole. */
static const char* kBadgeSvg =
    "<svg xmlns='http://www.w3.org/2000/svg' width='96' height='96' viewBox='0 0 96 96'>"
    "  <defs><linearGradient id='g' x1='0%' y1='0%' x2='100%' y2='100%'>"
    "    <stop offset='0%' stop-color='#4f8cff'/>"
    "    <stop offset='100%' stop-color='#a94bff'/>"
    "  </linearGradient></defs>"
    "  <rect x='6' y='6' width='84' height='84' rx='20' fill='url(#g)'/>"
    "  <path d='M24 60 C34 34, 62 34, 72 60' fill='none' stroke='white'"
    "        stroke-width='6' stroke-linecap='round'/>"
    "</svg>";

int main() {
    App app(AppConfig()
                .title("CUI++ - SVG showcase")
                .size(760, 620)
                .theme(Theme::Light)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(24).gap(12).width(Size::fill()).scrollY(true));

    root.add<Heading>("SVG support", 1);
    root.add<MutedText>("Both headers are opt-in; each icon is parsed/loaded once and cached as a texture.");

    Row& columns = root.add<Row>(BoxStyle().gap(14).width(Size::fill()));

    /* ---------------- text SVG (svg.hpp) ---------------- */
    Card& textSide = columns.add<Card>(18.0f);
    textSide.add<Heading>("Text SVG", 3);
    textSide.add<SecondaryText>("Inline string + SVG loaded from a file");

    /* Displayed at 96px but rasterized at 192px: crisp on HiDPI screens. */
    std::unique_ptr<Svg> badge = Svg::fromMemory(kBadgeSvg,
        SvgOptions().rasterSize(192, 192)
                    .width(Size::px(96)).height(Size::px(96)).radius(20));
    textSide.adopt(std::move(badge));

    /* File source + tint: the gear is monochrome in assets/icons/gear.svg. */
    std::unique_ptr<Svg> gear(new Svg(sourceAsset("gear"),
        SvgOptions().rasterSize(128, 128)
                    .width(Size::px(40)).height(Size::px(40))
                    .tint(Color::accent())));
    textSide.adopt(std::move(gear));

    /* ---------------- binary SVG (svg_binary.hpp) ---------------- */
    Card& binarySide = columns.add<Card>(18.0f);
    binarySide.add<Heading>("Binary .cuivg", 3);
    binarySide.add<SecondaryText>("Build-time compiled, runtime parser-free");

    /* Same logical 128px display, rasterized at 384px for 4K displays. */
    std::unique_ptr<BinSvg> card = std::unique_ptr<BinSvg>(new BinSvg(
        binaryAsset("gradient-card"),
        BinSvgOptions().rasterSize(384, 384)
                       .width(Size::px(128)).height(Size::px(128)).radius(20)));
    binarySide.adopt(std::move(card));

    std::unique_ptr<BinSvg> checkIcon = std::unique_ptr<BinSvg>(new BinSvg(
        binaryAsset("check"),
        BinSvgOptions().rasterSize(96, 96)
                       .width(Size::px(32)).height(Size::px(32))
                       .tint(Color::accent())));
    binarySide.adopt(std::move(checkIcon));

    /* ---------------- offline rasterize APIs ---------------- */
    Label& result = root.add<Label>("Press the button to rasterize without a window context");
    root.add<Button>("Rasterize both at 64x64", ButtonStyle::Outline)
        .onClick([&](Button&) {
            std::vector<unsigned char> textPixels, binaryPixels;
            std::string error;
            bool okText = Svg::rasterize(kBadgeSvg, 64, 64, textPixels, &error);
            std::vector<unsigned char> bytes = readFile(binaryAsset("gradient-card"));
            bool okBinary = bytes.empty() ? false
                : BinSvg::rasterize(&bytes[0], bytes.size(), 64, 64, binaryPixels, &error);
            char message[192];
            std::snprintf(message, sizeof message,
                          "Svg::rasterize: %s (%zu RGBA pixels) | BinSvg::rasterize: %s (%zu RGBA pixels)",
                          okText ? "ok" : "failed", textPixels.size() / 4,
                          okBinary ? "ok" : "failed", binaryPixels.size() / 4);
            result.setText(message);
        });

    root.add<SecondaryText>("Text SVG costs a runtime parser; .cuivg trades that for a build step.");
    return app.run();
}
