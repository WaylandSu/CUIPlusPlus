/*
 * CUI++ SVG -> .cuivg compiler (build-time tool only)
 * ---------------------------------------------------
 * Reuses svg.hpp's text parser and curve flattener, then emits a compact
 * display list for svg_binary.hpp. This binary deliberately contains no
 * strings, no XML and no path data: styles are resolved and curves are
 * flattened here, so the runtime never needs a parser.
 *
 * Usage: svg_compile <input.svg> <output.cuivg> [--quality N]
 *   --quality N  tessellation quality factor for high-DPI rendering (default 3)
 */
#include <cui++/svg.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace sd = cuiplus::svg_detail;

class Writer {
public:
    void u8(unsigned v) { out_.push_back(static_cast<unsigned char>(v)); }
    void u16(unsigned v) {
        out_.push_back(static_cast<unsigned char>(v & 0xFF));
        out_.push_back(static_cast<unsigned char>((v >> 8) & 0xFF));
    }
    void f32(float v) {
        unsigned char b[4];
        std::memcpy(b, &v, 4);
        out_.push_back(b[0]); out_.push_back(b[1]);
        out_.push_back(b[2]); out_.push_back(b[3]);
    }
    /* Signed 16-bit fixed point: value = raw / 2^scale. */
    void quant(float v, int scale) {
        float k = v * static_cast<float>(1u << scale);
        if (k > 32767.0f) k = 32767.0f;
        if (k < -32768.0f) k = -32768.0f;
        short q = static_cast<short>(k >= 0.0f ? k + 0.5f : k - 0.5f);
        u16(static_cast<unsigned>(static_cast<unsigned short>(q)));
    }
    void rgba(const sd::RGBA& c) {
        u8(static_cast<unsigned>(std::max(0.0f, std::min(1.0f, c.r)) * 255.0f + 0.5f));
        u8(static_cast<unsigned>(std::max(0.0f, std::min(1.0f, c.g)) * 255.0f + 0.5f));
        u8(static_cast<unsigned>(std::max(0.0f, std::min(1.0f, c.b)) * 255.0f + 0.5f));
        u8(static_cast<unsigned>(std::max(0.0f, std::min(1.0f, c.a)) * 255.0f + 0.5f));
    }
    void magic(const char* s) { for (int i = 0; i < 8; ++i) u8(static_cast<unsigned char>(s[i])); }
    bool save(const char* path) const {
        std::FILE* fp = std::fopen(path, "wb");
        if (!fp) return false;
        std::size_t n = std::fwrite(&out_[0], 1, out_.size(), fp);
        std::fclose(fp);
        return n == out_.size();
    }
    std::size_t size() const { return out_.size(); }
    void patch16(std::size_t offset, unsigned v) {
        if (offset + 2 > out_.size()) return;
        out_[offset] = static_cast<unsigned char>(v & 0xFF);
        out_[offset + 1] = static_cast<unsigned char>((v >> 8) & 0xFF);
    }

private:
    std::vector<unsigned char> out_;
};

struct Stats {
    int shapes = 0;
    int points = 0;
    int fills = 0;
    int strokes = 0;
};

/* Emit one resolved shape record. */
static void writeShape(Writer& w, const std::vector<sd::Subpath>& subs,
                       unsigned char kind, unsigned char paintKind,
                       const sd::RGBA& color, unsigned short gradIndex,
                       float opacity, bool evenOdd,
                       float strokeWidth, float scale,
                       bool roundCap, bool roundJoin, int coordScale, Stats& st) {
    w.u8(kind);
    w.u8(paintKind);
    w.rgba(color);
    w.u16(gradIndex);
    w.f32(opacity);
    w.u8(evenOdd ? 1 : 0);
    w.f32(strokeWidth);
    w.f32(scale);
    w.u8(roundCap ? 1 : 0);
    w.u8(roundJoin ? 1 : 0);
    w.u16(static_cast<unsigned>(subs.size()));
    for (std::size_t k = 0; k < subs.size(); ++k) {
        const sd::Subpath& sp = subs[k];
        w.u16(static_cast<unsigned>(sp.pts.size()));
        w.u8(sp.closed ? 1 : 0);
        for (std::size_t j = 0; j < sp.pts.size(); ++j) {
            w.quant(sp.pts[j].x, coordScale);
            w.quant(sp.pts[j].y, coordScale);
        }
        st.points += static_cast<int>(sp.pts.size());
    }
    if (kind == 1) ++st.fills; else ++st.strokes;
    ++st.shapes;
}

/* Walk the XML tree exactly like drawNode, but write records instead of rasterizing.
 * Pass 1 uses w == 0 only to find the largest coordinate, so the file-level
 * fixed-point scale can be chosen before any bytes are emitted. */
static void compileNode(const sd::XmlNode& n, const sd::Style& parent,
                        const sd::Document& doc, const std::map<std::string, unsigned>& gradIndex,
                        Writer* w, float tol, float vpW, Stats& st, int coordScale,
                        float& maxAbs) {
    if (n.tag == "defs" || n.tag == "linearGradient" || n.tag == "stop" ||
        n.tag == "style" || n.tag == "title" || n.tag == "desc") return;

    sd::Style s = parent;
    sd::applyStyleAttrs(n, s, vpW, vpW);

    bool container = (n.tag == "svg" || n.tag == "g" || n.tag == "a" ||
                      n.tag == "symbol" || n.tag == "switch");
    if (!container) {
        std::vector<sd::Subpath> subs = sd::shapeSubpaths(n, s.mat, tol, vpW);
        if (!subs.empty()) {
            sd::BBox bb;
            for (std::size_t k = 0; k < subs.size(); ++k) {
                for (std::size_t j = 0; j < subs[k].pts.size(); ++j) {
                    const sd::Pt& p = subs[k].pts[j];
                    bb.add(p);
                    maxAbs = std::max(maxAbs, std::fabs(p.x));
                    maxAbs = std::max(maxAbs, std::fabs(p.y));
                }
            }
            if (!bb.empty() && w) {
                if (s.hasFill) {
                    unsigned char paint = 0;
                    unsigned short gi = 0;
                    if (!s.fillRef.empty()) {
                        std::map<std::string, unsigned>::const_iterator it = gradIndex.find(s.fillRef);
                        if (it != gradIndex.end()) { paint = 1; gi = static_cast<unsigned short>(it->second); }
                    }
                    writeShape(*w, subs, 1, paint, s.fill, gi, s.opacity, s.evenOdd,
                               0, 1.0f, false, false, coordScale, st);
                }
                if (s.hasStroke) {
                    writeShape(*w, subs, 2, 0, s.stroke, 0, s.opacity, false,
                               s.strokeWidth, sd::matScale(s.mat),
                               s.linecap == "round", s.linejoin == "round", coordScale, st);
                }
            }
        }
    }
    for (std::size_t i = 0; i < n.children.size(); ++i)
        compileNode(*n.children[i], s, doc, gradIndex, w, tol, vpW, st, coordScale, maxAbs);
}

int main(int argc, char** argv) {
    if (argc < 3 || argc > 5) {
        std::fprintf(stderr, "usage: %s <input.svg> <output.cuivg> [--quality N]\n", argv[0]);
        return 2;
    }
    int quality = 3;
    if (argc == 5) {
        if (std::strcmp(argv[3], "--quality") != 0) {
            std::fprintf(stderr, "unknown option: %s\n", argv[3]);
            return 2;
        }
        quality = std::atoi(argv[4]);
        if (quality < 1) quality = 1;
        if (quality > 16) quality = 16;
    }

    std::FILE* fp = std::fopen(argv[1], "rb");
    if (!fp) { std::fprintf(stderr, "cannot open %s\n", argv[1]); return 1; }
    std::string src;
    char buf[4096];
    std::size_t got;
    while ((got = std::fread(buf, 1, sizeof buf, fp)) > 0) src.append(buf, got);
    std::fclose(fp);

    sd::Document doc = sd::parseDocument(src);
    if (!doc.valid()) {
        std::fprintf(stderr, "parse failed: %s\n", doc.error.c_str());
        return 1;
    }

    std::map<std::string, unsigned> gradIndex;
    for (std::map<std::string, sd::Gradient>::const_iterator it = doc.gradients.begin();
         it != doc.gradients.end(); ++it) {
        gradIndex[it->first] = static_cast<unsigned>(gradIndex.size());
    }

    /* Pick a per-asset fixed-point scale: the largest coordinate must fit
     * in signed 16 bits after multiplying by 2^scale. */
    float maxAbs = 1.0f;
    for (std::map<std::string, sd::Gradient>::const_iterator it = doc.gradients.begin();
         it != doc.gradients.end(); ++it) {
        const sd::Gradient& g = it->second;
        maxAbs = std::max(maxAbs, std::fabs(g.x1));
        maxAbs = std::max(maxAbs, std::fabs(g.y1));
        maxAbs = std::max(maxAbs, std::fabs(g.x2));
        maxAbs = std::max(maxAbs, std::fabs(g.y2));
    }
    sd::Style init;
    float vpW = doc.width > 0 ? doc.width : 100.0f;
    float tol = 0.5f * (doc.hasViewBox ? doc.vw : doc.width) /
                std::max(1.0f, vpW * static_cast<float>(quality));
    Stats probe;
    compileNode(*doc.root, init, doc, gradIndex, 0, tol, vpW, probe, 0, maxAbs);
    int coordScale = 0;
    while (coordScale < 15 && maxAbs * static_cast<float>(1u << (coordScale + 1)) <= 32767.0f)
        ++coordScale;

    /* Header */
    Writer w;
    w.magic("CUIVG2\0\0");
    w.f32(doc.width);
    w.f32(doc.height);
    w.f32(doc.vx); w.f32(doc.vy); w.f32(doc.vw); w.f32(doc.vh);
    w.u8(doc.hasViewBox ? 1 : 0);
    unsigned char aspect = 0;
    if (doc.aspect.find("none") != std::string::npos) aspect = 2;
    else if (doc.aspect.find("slice") != std::string::npos) aspect = 1;
    w.u8(aspect);
    w.u8(static_cast<unsigned>(coordScale));
    w.u8(0); /* reserved */
    w.u16(static_cast<unsigned>(doc.gradients.size()));
    w.u16(0); /* shape count patched later */

    /* Gradient table */
    for (std::map<std::string, sd::Gradient>::const_iterator it = doc.gradients.begin();
         it != doc.gradients.end(); ++it) {
        const sd::Gradient& g = it->second;
        w.u8(g.userSpace ? 1 : 0);
        w.quant(g.x1, coordScale); w.quant(g.y1, coordScale);
        w.quant(g.x2, coordScale); w.quant(g.y2, coordScale);
        unsigned nstops = static_cast<unsigned>(g.stops.size());
        if (nstops > 255) nstops = 255;
        w.u8(nstops);
        for (unsigned k = 0; k < nstops; ++k) {
            w.f32(g.stops[k].offset);
            w.rgba(g.stops[k].color);
        }
    }

    /* Shape table */
    Stats st;
    compileNode(*doc.root, init, doc, gradIndex, &w, tol, vpW, st, coordScale, maxAbs);

    /* Patch shape count at byte offset 38..39 */
    unsigned count = static_cast<unsigned>(st.shapes);
    w.patch16(38, count);

    if (!w.save(argv[2])) {
        std::fprintf(stderr, "cannot write %s\n", argv[2]);
        return 1;
    }
    std::printf("compiled %s -> %s: %u shapes (%d fill, %d stroke), %d points, "
                "scale=%d (step %.6f), %zu bytes\n",
                argv[1], argv[2], count, st.fills, st.strokes, st.points,
                coordScale, 1.0 / (double)(1u << coordScale), w.size());
    return 0;
}
