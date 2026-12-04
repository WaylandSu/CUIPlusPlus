/* Build-time: compile assets/icons/*.svg with tools/svg_compile.cpp into
 * build/*.cuivg, then pass those paths with -DCUIXX_CUIVG_DIR=... */
#include <cui++/cui++.hpp>
#include <cui++/svg.hpp>
#include <cui++/svg_binary.hpp>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#ifndef CUIXX_CUIVG_DIR
#define CUIXX_CUIVG_DIR "."
#endif

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL line %d: %s\n", __LINE__, #cond); ++failures; } } while (0)

static std::vector<unsigned char> readFile(const std::string& path) {
    std::ifstream f(path.c_str(), std::ios::binary);
    std::vector<unsigned char> data((std::istreambuf_iterator<char>(f)),
                                    std::istreambuf_iterator<char>());
    return data;
}

static const char* kGradientSvg =
    "<svg xmlns='http://www.w3.org/2000/svg' width='96' height='96' viewBox='0 0 96 96'>"
    "<defs><linearGradient id='g' x1='0%' y1='0%' x2='100%' y2='100%'>"
    "<stop offset='0%' stop-color='#4f8cff'/><stop offset='100%' stop-color='#a94bff'/>"
    "</linearGradient></defs>"
    "<rect x='6' y='6' width='84' height='84' rx='20' fill='url(#g)'/>"
    "<path d='M 24 60 C 34 34, 62 34, 72 60' fill='none' stroke='white' stroke-width='6' stroke-linecap='round'/>"
    "<circle cx='48' cy='40' r='5' fill='#ffd166'/></svg>";

int main() {
    /* 1. Reject malformed streams. */
    {
        std::string err;
        std::vector<unsigned char> px;
        CHECK(!cuiplus::BinSvg::rasterize("not binary", 10, 10, 10, px, &err));
        CHECK(!err.empty());
    }

    /* 1b. Reject the obsolete CUIVG1 layout and out-of-range scale. */
    {
        std::vector<unsigned char> old(40, 0);
        const char magic1[8] = {'C','U','I','V','G','1','\0','\0'};
        for (int i = 0; i < 8; ++i) old[i] = static_cast<unsigned char>(magic1[i]);
        std::string err;
        cuiplus::svgbin_detail::Document doc;
        CHECK(!cuiplus::svgbin_detail::parse(&old[0], old.size(), doc, &err));
        CHECK(err == "bad magic");
        old[34] = 16;
        old[0] = 'C'; old[1] = 'U'; old[2] = 'I'; old[3] = 'V';
        old[4] = 'G'; old[5] = '2'; old[6] = '\0'; old[7] = '\0';
        err.clear();
        CHECK(!cuiplus::svgbin_detail::parse(&old[0], old.size(), doc, &err));
        CHECK(err == "invalid coordinate scale");
    }

    /* 2. Load and rasterize the compiled gradient card at multiple sizes. */
    {
        std::vector<unsigned char> data = readFile(std::string(CUIXX_CUIVG_DIR) + "/gradient-card.cuivg");
        CHECK(data.size() > 100);
        std::string err;
        cuiplus::svgbin_detail::Document doc;
        CHECK(cuiplus::svgbin_detail::parse(&data[0], data.size(), doc, &err));
        CHECK(doc.gradients.size() == 1);
        CHECK(doc.shapes.size() == 3);
        CHECK(!doc.hasViewBox == false);
        CHECK(doc.width == 96);
        for (int size = 96; size <= 384; size *= 4) {
            std::vector<unsigned char> px;
            CHECK(cuiplus::BinSvg::rasterize(&data[0], data.size(), size, size, px, &err));
            CHECK(px.size() == static_cast<std::size_t>(size * size * 4));
            bool nonEmpty = false;
            for (std::size_t i = 3; i < px.size(); i += 4) if (px[i]) { nonEmpty = true; break; }
            CHECK(nonEmpty);
        }
    }

    /* 3. Compare binary raster with the text SVG raster (tolerance for tessellation). */
    {
        std::vector<unsigned char> data = readFile(std::string(CUIXX_CUIVG_DIR) + "/gradient-card.cuivg");
        std::vector<unsigned char> a, b;
        CHECK(cuiplus::Svg::rasterize(kGradientSvg, 96, 96, a));
        CHECK(cuiplus::BinSvg::rasterize(&data[0], data.size(), 96, 96, b));
        CHECK(a.size() == b.size());
        int differing = 0;
        for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) {
            int d = static_cast<int>(a[i]) - static_cast<int>(b[i]);
            if (d > 12 || d < -12) ++differing;
        }
        std::printf("gradient comparison: %d / %zu channels differ >12\n",
                    differing, a.size());
        CHECK(differing < static_cast<int>(a.size() / 20));
    }

    /* 4. Small stroke icon. */
    {
        std::vector<unsigned char> data = readFile(std::string(CUIXX_CUIVG_DIR) + "/check.cuivg");
        std::vector<unsigned char> px;
        std::string err;
        CHECK(cuiplus::BinSvg::rasterize(&data[0], data.size(), 48, 48, px, &err));
        bool nonEmpty = false;
        for (std::size_t i = 3; i < px.size(); i += 4) if (px[i]) { nonEmpty = true; break; }
        CHECK(nonEmpty);
    }

    std::printf("svg_binary_test: %s (%d failures)\n", failures ? "FAILED" : "PASS", failures);
    return failures ? 1 : 0;
}
