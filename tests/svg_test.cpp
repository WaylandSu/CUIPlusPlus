/*
 * SVG smoke test - no window required.
 * Checks parsing, rasterization coverage, caching lifecycle and widget paint.
 */
#include <cui++/cui++.hpp>
#include <cui++/svg.hpp>

#include <cstdio>
#include <memory>
#include <vector>

using namespace cuiplus;

static const char* kValidSvg =
    "<svg xmlns='http://www.w3.org/2000/svg' width='64' height='64' viewBox='0 0 64 64'>"
    "  <defs>"
    "    <linearGradient id='g' x1='0%' y1='0%' x2='100%' y2='0%'>"
    "      <stop offset='0%' stop-color='#ff0000'/>"
    "      <stop offset='100%' stop-color='#0000ff'/>"
    "    </linearGradient>"
    "  </defs>"
    "  <rect x='4' y='4' width='56' height='56' rx='12' fill='url(#g)'/>"
    "  <path d='M10 54 C20 20 44 20 54 54' fill='none' stroke='white' stroke-width='4'/>"
    "  <circle cx='32' cy='32' r='6' fill='#ffcc00'/>"
    "</svg>";

static bool hasOpaquePixels(const std::vector<unsigned char>& px) {
    for (std::size_t i = 3; i < px.size(); i += 4) if (px[i] > 0) return true;
    return false;
}

int main(void) {
    bool ok = true;

    std::vector<unsigned char> px;
    std::string error;
    if (!Svg::rasterize(kValidSvg, 96, 96, px, &error) || !hasOpaquePixels(px)) {
        std::printf("FAIL: SVG rasterization produced no pixels (%s)\n", error.c_str());
        ok = false;
    }
    /* Linear gradient must actually vary across the shape. */
    {
        std::vector<unsigned char> gpx;
        if (!Svg::rasterize(kValidSvg, 96, 96, gpx, &error)) {
            std::printf("FAIL: gradient SVG rasterization failed (%s)\n", error.c_str());
            ok = false;
        } else {
            std::size_t left = (48 * 96 + 10) * 4;
            std::size_t right = (48 * 96 + 86) * 4;
            if (gpx[left] <= gpx[left + 2] || gpx[right + 2] <= gpx[right]) {
                std::printf("FAIL: linear gradient stops were not resolved\n");
                ok = false;
            }
        }
    }
    px.clear();
    if (Svg::rasterize("not svg at all", 16, 16, px, &error)) {
        std::printf("FAIL: invalid SVG was accepted\n");
        ok = false;
    }

    std::unique_ptr<Svg> svg = Svg::fromMemory(kValidSvg,
        SvgOptions().rasterSize(64, 64).width(Size::px(48)));
    if (!svg || svg->intrinsicWidth() != 64 || svg->intrinsicHeight() != 64) {
        std::printf("FAIL: intrinsic SVG size mismatch\n");
        ok = false;
    }
    svg->reload();
    svg->clearCache();

    /* Exercise the Texture path in a headless context (may have no renderer). */
    {
        Context ctx;
        if (ctx.valid()) {
            ctx.setViewport(160.0f, 160.0f, 1.0f);
            Window root("svg");
            root.add<Svg>(kValidSvg, SvgOptions().rasterSize(48, 48));
            ctx.paint(root, 1.0f / 60.0f);
            if (!svg->valid()) { std::printf("FAIL: SVG widget not valid\n"); ok = false; }
        }
    }

    /* Even-odd hole must leave the centre transparent. */
    const char* hole =
        "<svg xmlns='http://www.w3.org/2000/svg' width='40' height='40' viewBox='0 0 40 40'>"
        "  <path d='M2 2 H38 V38 H2 Z M12 12 V28 H28 V12 Z' fill='#000' fill-rule='evenodd'/>"
        "</svg>";
    if (Svg::rasterize(hole, 40, 40, px, &error) && hasOpaquePixels(px)) {
        std::size_t center = (20 * 40 + 20) * 4 + 3;
        if (px[center] != 0) {
            std::printf("FAIL: even-odd hole is filled (alpha=%d)\n", px[center]);
            ok = false;
        }
    } else {
        std::printf("FAIL: even-odd hole failed to rasterize (%s)\n", error.c_str());
        ok = false;
    }

    std::printf("%s: SVG parse/raster/cache widget test\n", ok ? "SVG PASS" : "SVG FAIL");
    return ok ? 0 : 1;
}
