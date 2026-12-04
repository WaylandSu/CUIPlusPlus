/*
 * CUI++ example - binary SVG display lists
 * ----------------------------------------
 * Assets are compiled ahead of time by tools/svg_compile.cpp into .cuivg.
 * The runtime header has no XML/path/style string parser at all; it only
 * reads fixed records and rasterizes them at whatever size is requested.
 * Raising rasterSize() demonstrates high-DPI / 4K re-rasterization.
 */
#include <cui++/cui++.hpp>
#include <cui++/svg_binary.hpp>

#include <memory>
#include <string>

#ifndef CUIXX_ICON_DIR
#define CUIXX_ICON_DIR "."
#endif

using namespace cuiplus;

static std::string icon(const char* name) {
    return std::string(CUIXX_ICON_DIR) + "/" + name + ".cuivg";
}

int main(void) {
    App app(AppConfig()
                .title("CUI++ binary SVG")
                .size(420, 320)
                .theme(Theme::Light)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(24).gap(14).width(Size::fill()).bg(Color::surfaceMuted()));

    root.add<Heading>("Binary SVG", 1);
    root.add<MutedText>("No XML parser, no path parser: only a rasterizer.");

    /* 96 logical px, rasterized at 384px for high-DPI screens. */
    std::unique_ptr<BinSvg> badge(new BinSvg(
        icon("gradient-card"),
        BinSvgOptions().rasterSize(384, 384)
                       .width(Size::px(96)).height(Size::px(96)).radius(20)));
    root.adopt(std::move(badge));

    /* Small stroke icon, rasterized at 3x its logical size. */
    std::unique_ptr<BinSvg> check(new BinSvg(
        icon("check"),
        BinSvgOptions().rasterSize(72, 72).width(Size::px(24)).height(Size::px(24))));
    root.adopt(std::move(check));

    root.add<SecondaryText>("Same asset, re-rasterized on demand for 4K displays.");
    return app.run();
}
