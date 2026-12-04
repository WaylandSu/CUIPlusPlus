/*
 * CUI++ - binary SVG display-list renderer
 * ----------------------------------------
 * Opt-in header for .cuivg assets produced by the build-time compiler
 * (tools/svg_compile.cpp). It deliberately shares NO code with svg.hpp:
 * there is no XML parser, no path-string parser, no transform parser and no
 * colour/style string parsing here. Only the scanline rasterizer and a
 * compact binary reader remain, so the linked footprint is roughly half of
 * the full text-SVG path.
 *
 * Format: CUIVG2 (little endian, fixed-width records)
 *   magic[8] = "CUIVG2\0\0"
 *   f32 width, height
 *   f32 vx, vy, vw, vh ; u8 hasViewBox ; u8 aspect (0 meet, 1 slice, 2 none)
 *   u8 coordScale ; u8 reserved
 *   u16 gradientCount, u16 shapeCount
 *   gradients: u8 userSpace; i16 x1,y1,x2,y2; u8 stopCount;
 *              per stop: f32 offset; u8 r,g,b,a
 *   shapes: u8 kind (1 fill, 2 stroke); u8 paintKind (0 solid, 1 gradient);
 *           u8 r,g,b,a; u16 gradIndex; f32 opacity; u8 evenOdd;
 *           f32 strokeWidth, scale; u8 roundCap, roundJoin;
 *           u16 subpathCount;
 *           per subpath: u16 pointCount; u8 closed; i16 x,y per point
 *
 * All user-space coordinates are signed 16-bit fixed point: value =
 * raw / 2^coordScale. The compiler chooses coordScale per asset so that
 * the largest coordinate just fits, giving uniform absolute precision with
 * no fp16 exponent/subnormal handling at runtime. CUIVG1 assets are not
 * accepted; recompile them with the current svg_compile tool.
 *
 * Coordinates are stored in user space with node transforms already applied.
 * The viewBox transform is applied at rasterization time, so one asset can be
 * rendered at any resolution (needed for high-DPI / 4K targets).
 */
#ifndef CUIPLUS_SVG_BINARY_HPP
#define CUIPLUS_SVG_BINARY_HPP

#include "widget.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace cuiplus {
namespace svgbin_detail {

/* --------------------------------------------------------------------- */
/* Geometry (kept independent of svg.hpp)                                 */
/* --------------------------------------------------------------------- */
struct Pt {
    float x, y;
    Pt() : x(0), y(0) {}
    Pt(float x_, float y_) : x(x_), y(y_) {}
};
struct RGBA {
    float r, g, b, a;
    RGBA() : r(0), g(0), b(0), a(0) {}
    RGBA(float r_, float g_, float b_, float a_ = 1.0f) : r(r_), g(g_), b(b_), a(a_) {}
};
/* SVG matrix(a,b,c,d,e,f): x' = a*x + c*y + e, y' = b*x + d*y + f. */
struct Mat {
    float a, b, c, d, e, f;
    Mat() : a(1), b(0), c(0), d(1), e(0), f(0) {}
    Mat(float a_, float b_, float c_, float d_, float e_, float f_)
        : a(a_), b(b_), c(c_), d(d_), e(e_), f(f_) {}
};
inline Pt apply(const Mat& m, Pt p) {
    return Pt(m.a * p.x + m.c * p.y + m.e, m.b * p.x + m.d * p.y + m.f);
}
inline float matScale(const Mat& m) {
    return std::sqrt(std::fabs(m.a * m.d - m.b * m.c));
}
struct BBox {
    float x0, y0, x1, y1;
    BBox() : x0(1e30f), y0(1e30f), x1(-1e30f), y1(-1e30f) {}
    void add(Pt p) {
        if (p.x < x0) x0 = p.x;
        if (p.y < y0) y0 = p.y;
        if (p.x > x1) x1 = p.x;
        if (p.y > y1) y1 = p.y;
    }
    bool empty() const { return x0 > x1 || y0 > y1; }
    float w() const { return x1 - x0; }
    float h() const { return y1 - y0; }
};
struct Subpath { std::vector<Pt> pts; bool closed; };

/* --------------------------------------------------------------------- */
/* Runtime document                                                      */
/* --------------------------------------------------------------------- */
struct Stop { float offset; RGBA color; };
struct Gradient {
    bool userSpace;
    float x1, y1, x2, y2;
    std::vector<Stop> stops;
};
struct Shape {
    unsigned char kind;       /* 1 = fill, 2 = stroke */
    unsigned char paintKind;  /* 0 = solid, 1 = gradient */
    RGBA color;
    unsigned short gradIndex;
    float opacity;
    bool evenOdd;
    float strokeWidth, scale;
    bool roundCap, roundJoin;
    std::vector<Subpath> subs;
};
struct Document {
    float width, height;
    float vx, vy, vw, vh;
    bool hasViewBox;
    unsigned char aspect;
    std::vector<Gradient> gradients;
    std::vector<Shape> shapes;
    Document() : width(0), height(0), vx(0), vy(0), vw(0), vh(0),
                 hasViewBox(false), aspect(0) {}
};

/* --------------------------------------------------------------------- */
/* Binary reader                                                         */
/* --------------------------------------------------------------------- */
class Reader {
public:
    Reader(const void* data, std::size_t len)
        : p_(static_cast<const unsigned char*>(data)), len_(len), pos_(0), ok_(true) {}

    bool ok() const { return ok_; }
    bool u8(unsigned char& v) {
        if (pos_ + 1 > len_) { ok_ = false; return false; }
        v = p_[pos_++];
        return true;
    }
    bool u16(unsigned short& v) {
        if (pos_ + 2 > len_) { ok_ = false; return false; }
        v = static_cast<unsigned short>(p_[pos_] | (p_[pos_ + 1] << 8));
        pos_ += 2;
        return true;
    }
    bool i16(short& v) {
        if (pos_ + 2 > len_) { ok_ = false; return false; }
        unsigned short u = static_cast<unsigned short>(
            static_cast<unsigned>(p_[pos_]) | (static_cast<unsigned>(p_[pos_ + 1]) << 8));
        std::memcpy(&v, &u, 2);
        pos_ += 2;
        return true;
    }
    bool f32(float& v) {
        if (pos_ + 4 > len_) { ok_ = false; return false; }
        std::memcpy(&v, p_ + pos_, 4);
        pos_ += 4;
        return true;
    }
    bool rgba(RGBA& c) {
        unsigned char r, g, b, a;
        if (!u8(r) || !u8(g) || !u8(b) || !u8(a)) return false;
        c = RGBA(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
        return true;
    }
    bool magic(const char* s) {
        for (int i = 0; i < 8; ++i) {
            unsigned char v;
            if (!u8(v) || v != static_cast<unsigned char>(s[i])) { ok_ = false; return false; }
        }
        return true;
    }

private:
    const unsigned char* p_;
    std::size_t len_, pos_;
    bool ok_;
};

inline bool readCoord(Reader& r, float& v, float inv) {
    short q = 0;
    if (!r.i16(q)) return false;
    v = static_cast<float>(q) * inv;
    return true;
}

inline bool parse(const void* data, std::size_t len, Document& doc, std::string* error) {
    if (!data || len < 40) {
        if (error) *error = "binary too small";
        return false;
    }
    Reader r(data, len);
    if (!r.magic("CUIVG2\0\0")) {
        if (error) *error = "bad magic";
        return false;
    }
    if (!r.f32(doc.width) || !r.f32(doc.height) ||
        !r.f32(doc.vx) || !r.f32(doc.vy) || !r.f32(doc.vw) || !r.f32(doc.vh)) {
        if (error) *error = "truncated header";
        return false;
    }
    unsigned char hasVB = 0, coordScale = 0, reserved = 0;
    if (!r.u8(hasVB) || !r.u8(doc.aspect) || !r.u8(coordScale) || !r.u8(reserved)) {
        if (error) *error = "truncated header";
        return false;
    }
    if (coordScale > 15) { if (error) *error = "invalid coordinate scale"; return false; }
    doc.hasViewBox = hasVB != 0;
    const float coordInv = 1.0f / static_cast<float>(1u << coordScale);
    unsigned short ng = 0, ns = 0;
    if (!r.u16(ng) || !r.u16(ns)) { if (error) *error = "truncated header"; return false; }

    doc.gradients.resize(ng);
    for (unsigned i = 0; i < ng; ++i) {
        Gradient& g = doc.gradients[i];
        unsigned char flag = 0, nstops = 0;
        if (!r.u8(flag) || !readCoord(r, g.x1, coordInv) || !readCoord(r, g.y1, coordInv) ||
            !readCoord(r, g.x2, coordInv) || !readCoord(r, g.y2, coordInv) ||
            !r.u8(nstops)) { if (error) *error = "truncated gradient"; return false; }
        g.userSpace = flag != 0;
        g.stops.resize(nstops);
        for (unsigned k = 0; k < nstops; ++k) {
            if (!r.f32(g.stops[k].offset) || !r.rgba(g.stops[k].color)) {
                if (error) *error = "truncated gradient stop";
                return false;
            }
        }
    }

    doc.shapes.resize(ns);
    for (unsigned i = 0; i < ns; ++i) {
        Shape& s = doc.shapes[i];
        unsigned char evenOdd = 0, cap = 0, join = 0;
        if (!r.u8(s.kind) || !r.u8(s.paintKind) || !r.rgba(s.color) ||
            !r.u16(s.gradIndex) || !r.f32(s.opacity) || !r.u8(evenOdd) ||
            !r.f32(s.strokeWidth) || !r.f32(s.scale) || !r.u8(cap) || !r.u8(join)) {
            if (error) *error = "truncated shape";
            return false;
        }
        s.evenOdd = evenOdd != 0;
        s.roundCap = cap != 0;
        s.roundJoin = join != 0;
        unsigned short nsub = 0;
        if (!r.u16(nsub)) { if (error) *error = "truncated shape"; return false; }
        s.subs.resize(nsub);
        for (unsigned k = 0; k < nsub; ++k) {
            Subpath& sp = s.subs[k];
            unsigned short npts = 0;
            unsigned char closed = 0;
            if (!r.u16(npts) || !r.u8(closed)) { if (error) *error = "truncated subpath"; return false; }
            sp.closed = closed != 0;
            sp.pts.resize(npts);
            for (unsigned j = 0; j < npts; ++j) {
                if (!readCoord(r, sp.pts[j].x, coordInv) ||
                    !readCoord(r, sp.pts[j].y, coordInv)) {
                    if (error) *error = "truncated point";
                    return false;
                }
            }
        }
    }
    if (!r.ok()) { if (error) *error = "truncated stream"; return false; }
    return true;
}

/* --------------------------------------------------------------------- */
/* Rasterizer (the irreducible core, shared conceptually with svg.hpp)   */
/* --------------------------------------------------------------------- */
inline RGBA evalGradient(const Gradient& g, Pt p, const BBox& bb, const Mat& view) {
    float x1 = g.x1, y1 = g.y1, x2 = g.x2, y2 = g.y2;
    if (g.userSpace) {
        Pt a = apply(view, Pt(x1, y1));
        Pt b = apply(view, Pt(x2, y2));
        x1 = a.x; y1 = a.y; x2 = b.x; y2 = b.y;
    } else {
        x1 = bb.x0 + x1 * bb.w(); y1 = bb.y0 + y1 * bb.h();
        x2 = bb.x0 + x2 * bb.w(); y2 = bb.y0 + y2 * bb.h();
    }
    float dx = x2 - x1, dy = y2 - y1;
    float den = dx * dx + dy * dy;
    float t = den > 1e-6f ? ((p.x - x1) * dx + (p.y - y1) * dy) / den : 0.0f;
    t = std::max(0.0f, std::min(1.0f, t));
    const Stop* a = &g.stops[0];
    const Stop* b = &g.stops[g.stops.size() - 1];
    for (std::size_t i = 0; i + 1 < g.stops.size(); ++i) {
        if (t >= g.stops[i].offset && t <= g.stops[i + 1].offset) {
            a = &g.stops[i]; b = &g.stops[i + 1]; break;
        }
    }
    float span = b->offset - a->offset;
    float k = span > 1e-6f ? (t - a->offset) / span : 0.0f;
    return RGBA(a->color.r + (b->color.r - a->color.r) * k,
                a->color.g + (b->color.g - a->color.g) * k,
                a->color.b + (b->color.b - a->color.b) * k,
                a->color.a + (b->color.a - a->color.a) * k);
}

struct Edge { float x0, y0, y1, dir, slope; };

struct Raster {
    int w, h;
    std::vector<unsigned char> px;
    std::vector<float> cov;
    std::vector<std::size_t> dirty;
    std::vector<Edge> edges;

    Raster(int w_, int h_)
        : w(w_), h(h_), px(static_cast<std::size_t>(w_ * h_ * 4), 0),
          cov(static_cast<std::size_t>(w_ * h_), 0) {}

    struct Cross { float x; int dir; };
    static bool lessCross(const Cross& a, const Cross& b) { return a.x < b.x; }

    void addSpan(int y, float x0, float x1) {
        if (x1 <= x0) return;
        int i0 = std::max(0, static_cast<int>(std::floor(x0)));
        int i1 = std::min(w - 1, static_cast<int>(std::ceil(x1)) - 1);
        float* row = &cov[static_cast<std::size_t>(y) * static_cast<std::size_t>(w)];
        for (int i = i0; i <= i1; ++i) {
            float l = std::max(x0, static_cast<float>(i));
            float rr = std::min(x1, static_cast<float>(i + 1));
            if (rr > l) {
                if (row[i] <= 0.0f) dirty.push_back(static_cast<std::size_t>(y) * w + i);
                row[i] += (rr - l) * 0.25f;
            }
        }
    }

    void fillEdges(bool evenOdd) {
        if (edges.empty()) return;
        float minY = edges[0].y0, maxY = edges[0].y1;
        for (std::size_t k = 1; k < edges.size(); ++k) {
            minY = std::min(minY, edges[k].y0);
            maxY = std::max(maxY, edges[k].y1);
        }
        int y0 = std::max(0, static_cast<int>(std::floor(minY)));
        int y1 = std::min(h - 1, static_cast<int>(std::ceil(maxY)));
        if (y0 > y1) { edges.clear(); return; }
        std::fill(cov.begin() + static_cast<std::size_t>(y0) * w,
                  cov.begin() + static_cast<std::size_t>(y1 + 1) * w, 0.0f);
        const int rows = (y1 - y0 + 1) * 4;
        std::vector<std::vector<Cross> > buckets(static_cast<std::size_t>(rows));
        for (std::size_t k = 0; k < edges.size(); ++k) {
            const Edge& e = edges[k];
            int lo = std::max(y0, static_cast<int>(std::floor(std::min(e.y0, e.y1))));
            int hi = std::min(y1, static_cast<int>(std::ceil(std::max(e.y0, e.y1))));
            for (int y = lo; y <= hi; ++y) {
                for (int sub = 0; sub < 4; ++sub) {
                    float ys = y + (sub + 0.5f) * 0.25f;
                    if ((e.y0 <= ys && e.y1 > ys) || (e.y1 <= ys && e.y0 > ys)) {
                        Cross c;
                        c.x = edgeX(k, ys);
                        c.dir = e.dir > 0 ? 1 : -1;
                        buckets[static_cast<std::size_t>((y - y0) * 4 + sub)].push_back(c);
                    }
                }
            }
        }
        for (int y = y0; y <= y1; ++y) {
            for (int sub = 0; sub < 4; ++sub) {
                std::vector<Cross>& crosses = buckets[static_cast<std::size_t>((y - y0) * 4 + sub)];
                if (crosses.size() < 2) continue;
                std::sort(crosses.begin(), crosses.end(), lessCross);
                if (evenOdd) {
                    for (std::size_t k = 0; k + 1 < crosses.size(); k += 2)
                        addSpan(y, crosses[k].x, crosses[k + 1].x);
                } else {
                    int wind = 0;
                    float prev = crosses[0].x;
                    for (std::size_t k = 0; k < crosses.size(); ++k) {
                        if (wind != 0) addSpan(y, prev, crosses[k].x);
                        wind += crosses[k].dir;
                        prev = crosses[k].x;
                    }
                }
            }
        }
        edges.clear();
    }

    float edgeX(std::size_t index, float ys) const {
        const Edge& e = edges[index];
        if (std::fabs(e.y1 - e.y0) < 1e-9f) return e.x0;
        return e.x0 + (ys - e.y0) * e.slope;
    }

    void blend(int x, int y, float coverage, RGBA color) {
        float sa = std::max(0.0f, std::min(1.0f, coverage * color.a));
        if (sa <= 0.0f) return;
        std::size_t idx = (static_cast<std::size_t>(y) * w + x) * 4;
        float da = px[idx + 3] / 255.0f;
        float oa = sa + da * (1.0f - sa);
        if (oa <= 0.0f) return;
        float dr = px[idx] / 255.0f, dg = px[idx + 1] / 255.0f, db = px[idx + 2] / 255.0f;
        float or_ = (color.r * sa + dr * da * (1.0f - sa)) / oa;
        float og = (color.g * sa + dg * da * (1.0f - sa)) / oa;
        float ob = (color.b * sa + db * da * (1.0f - sa)) / oa;
        px[idx] = static_cast<unsigned char>(std::max(0.0f, std::min(1.0f, or_)) * 255.0f + 0.5f);
        px[idx + 1] = static_cast<unsigned char>(std::max(0.0f, std::min(1.0f, og)) * 255.0f + 0.5f);
        px[idx + 2] = static_cast<unsigned char>(std::max(0.0f, std::min(1.0f, ob)) * 255.0f + 0.5f);
        px[idx + 3] = static_cast<unsigned char>(std::max(0.0f, std::min(1.0f, oa)) * 255.0f + 0.5f);
    }

    void commit(const RGBA& solid, const Gradient* grad, const BBox& bb,
                const Mat& view, float opacity) {
        for (std::size_t k = 0; k < dirty.size(); ++k) {
            std::size_t i = dirty[k];
            float coverage = cov[i];
            cov[i] = 0.0f;
            if (coverage <= 0.0f) continue;
            int x = static_cast<int>(i % static_cast<std::size_t>(w));
            int y = static_cast<int>(i / static_cast<std::size_t>(w));
            RGBA c = solid;
            if (grad && !grad->stops.empty()) c = evalGradient(*grad, Pt(x + 0.5f, y + 0.5f), bb, view);
            c.a *= opacity;
            blend(x, y, coverage, c);
        }
        dirty.clear();
    }
};

inline void addEdge(std::vector<Edge>& edges, Pt a, Pt b) {
    if (std::fabs(b.y - a.y) < 1e-6f) return;
    Edge e;
    e.x0 = a.x; e.y0 = a.y; e.y1 = b.y;
    e.dir = b.y > a.y ? 1 : -1;
    e.slope = (b.x - a.x) / (b.y - a.y);
    edges.push_back(e);
}
inline void addPolygonEdges(std::vector<Edge>& edges, const std::vector<Pt>& pts) {
    if (pts.size() < 3) return;
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) addEdge(edges, pts[i], pts[i + 1]);
    addEdge(edges, pts.back(), pts.front());
}
inline void fillSubpaths(Raster& r, const std::vector<Subpath>& subs, bool evenOdd,
                         const RGBA& solid, const Gradient* grad,
                         const BBox& bb, const Mat& view, float opacity) {
    r.edges.clear();
    for (std::size_t s = 0; s < subs.size(); ++s) {
        const std::vector<Pt>& pts = subs[s].pts;
        for (std::size_t i = 0; i + 1 < pts.size(); ++i) addEdge(r.edges, pts[i], pts[i + 1]);
    }
    r.fillEdges(evenOdd);
    r.commit(solid, grad, bb, view, opacity);
}
inline void strokeSubpaths(Raster& r, const std::vector<Subpath>& subs, RGBA color,
                           float width, float scale, float opacity, bool roundCap,
                           bool roundJoin, const BBox& bb, const Mat& view) {
    float hw = width * scale * 0.5f;
    if (hw <= 0.01f) return;
    color.a *= opacity;
    r.edges.clear();
    for (std::size_t s = 0; s < subs.size(); ++s) {
        const std::vector<Pt>& pts = subs[s].pts;
        for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
            Pt a = pts[i], b = pts[i + 1];
            float dx = b.x - a.x, dy = b.y - a.y;
            float len = std::sqrt(dx * dx + dy * dy);
            if (len < 1e-5f) continue;
            Pt n(-dy / len * hw, dx / len * hw);
            std::vector<Pt> quad;
            quad.push_back(Pt(a.x + n.x, a.y + n.y));
            quad.push_back(Pt(b.x + n.x, b.y + n.y));
            quad.push_back(Pt(b.x - n.x, b.y - n.y));
            quad.push_back(Pt(a.x - n.x, a.y - n.y));
            addPolygonEdges(r.edges, quad);
        }
        if (hw < 0.7f) continue;
        for (std::size_t i = 0; i < pts.size(); ++i) {
            bool endpoint = (i == 0 || i + 1 == pts.size());
            if (endpoint) {
                if (!roundCap) continue;
            } else if (!roundJoin) {
                Pt v = pts[i];
                std::vector<Pt> patch;
                patch.push_back(Pt(v.x - hw, v.y - hw));
                patch.push_back(Pt(v.x + hw, v.y - hw));
                patch.push_back(Pt(v.x + hw, v.y + hw));
                patch.push_back(Pt(v.x - hw, v.y + hw));
                addPolygonEdges(r.edges, patch);
                continue;
            }
            std::vector<Pt> circle;
            for (int k = 0; k < 12; ++k) {
                float a = 6.28318531f * k / 12.0f;
                circle.push_back(Pt(pts[i].x + std::cos(a) * hw,
                                    pts[i].y + std::sin(a) * hw));
            }
            addPolygonEdges(r.edges, circle);
        }
    }
    r.fillEdges(false);
    r.commit(color, 0, bb, view, 1.0f);
}

/* --------------------------------------------------------------------- */
/* Rasterize a parsed document at an arbitrary pixel size                 */
/* --------------------------------------------------------------------- */
inline Mat viewMatrix(const Document& doc, int w, int h) {
    if (!doc.hasViewBox || doc.vw <= 0 || doc.vh <= 0) return Mat();
    float sx = static_cast<float>(w) / doc.vw;
    float sy = static_cast<float>(h) / doc.vh;
    if (doc.aspect == 2) return Mat(sx, 0, 0, sy, -doc.vx * sx, -doc.vy * sy);
    bool slice = doc.aspect == 1;
    float s = slice ? std::max(sx, sy) : std::min(sx, sy);
    float tx = (static_cast<float>(w) - doc.vw * s) * 0.5f - doc.vx * s;
    float ty = (static_cast<float>(h) - doc.vh * s) * 0.5f - doc.vy * s;
    return Mat(s, 0, 0, s, tx, ty);
}

inline bool rasterize(const Document& doc, int w, int h, std::vector<unsigned char>& out) {
    if (w < 1 || h < 1) return false;
    Mat view = viewMatrix(doc, w, h);
    Raster r(w, h);
    for (std::size_t si = 0; si < doc.shapes.size(); ++si) {
        const Shape& s = doc.shapes[si];
        std::vector<Subpath> dev;
        dev.reserve(s.subs.size());
        BBox bb;
        for (std::size_t k = 0; k < s.subs.size(); ++k) {
            Subpath d;
            d.closed = s.subs[k].closed;
            d.pts.reserve(s.subs[k].pts.size());
            for (std::size_t j = 0; j < s.subs[k].pts.size(); ++j) {
                Pt p = apply(view, s.subs[k].pts[j]);
                d.pts.push_back(p);
                bb.add(p);
            }
            dev.push_back(d);
        }
        if (bb.empty()) continue;
        if (s.kind == 1) {
            const Gradient* grad = 0;
            if (s.paintKind == 1 && s.gradIndex < doc.gradients.size())
                grad = &doc.gradients[s.gradIndex];
            fillSubpaths(r, dev, s.evenOdd, s.color, grad, bb, view, s.opacity);
        } else if (s.kind == 2) {
            strokeSubpaths(r, dev, s.color, s.strokeWidth,
                           s.scale * matScale(view), s.opacity,
                           s.roundCap, s.roundJoin, bb, view);
        }
    }
    out = r.px;
    return true;
}

inline bool rasterize(const void* data, std::size_t len, int w, int h,
                      std::vector<unsigned char>& out, std::string* error) {
    Document doc;
    if (!parse(data, len, doc, error)) return false;
    if (!rasterize(doc, w, h, out)) {
        if (error) *error = "rasterization failed";
        return false;
    }
    return true;
}

} // namespace svgbin_detail

/* --------------------------------------------------------------------- */
/* BinSvgOptions / BinSvg - same shape as Svg, binary input only          */
/* --------------------------------------------------------------------- */
class BinSvgOptions {
public:
    BinSvgOptions& width(Size v) { width_ = v; hasWidth_ = true; return *this; }
    BinSvgOptions& height(Size v) { height_ = v; hasHeight_ = true; return *this; }
    BinSvgOptions& radius(float v) { radius_ = v; return *this; }
    BinSvgOptions& tint(Color v) { tint_ = v; hasTint_ = true; return *this; }
    BinSvgOptions& rasterSize(int w, int h) { rasterW_ = w; rasterH_ = h; return *this; }
    BinSvgOptions& maxRasterSize(int n) { maxRaster_ = std::max(16, n); return *this; }
private:
    friend class BinSvg;
    Size width_, height_;
    Color tint_;
    bool hasWidth_ = false, hasHeight_ = false, hasTint_ = false;
    int rasterW_ = 0, rasterH_ = 0, maxRaster_ = 2048;
    float radius_ = 0.0f;
};

class BinSvg : public Widget {
public:
    explicit BinSvg(const std::string& path, BinSvgOptions opts = BinSvgOptions())
        : Widget(), path_(path), opts_(opts), loaded_(false), valid_(false),
          cacheW_(0), cacheH_(0), rasterFailed_(false) {}

    static std::unique_ptr<BinSvg> fromMemory(const void* data, std::size_t len,
                                               BinSvgOptions opts = BinSvgOptions()) {
        std::unique_ptr<BinSvg> w(new BinSvg(std::string(), opts));
        w->source_.assign(static_cast<const unsigned char*>(data),
                          static_cast<const unsigned char*>(data) + len);
        return w;
    }

    static bool rasterize(const void* data, std::size_t len, int w, int h,
                          std::vector<unsigned char>& rgba, std::string* error = 0) {
        return svgbin_detail::rasterize(data, len, w, h, rgba, error);
    }

    void paint(Frame& f) override {
        ensureLoaded();
        if (!valid_) return;
        int w = opts_.rasterW_ > 0 ? opts_.rasterW_ : static_cast<int>(std::ceil(doc_.width));
        int h = opts_.rasterH_ > 0 ? opts_.rasterH_ : static_cast<int>(std::ceil(doc_.height));
        w = std::max(1, std::min(opts_.maxRaster_, w));
        h = std::max(1, std::min(opts_.maxRaster_, h));
        if (tex_.valid() && w == cacheW_ && h == cacheH_) { draw(f, w, h); return; }
        if (rasterFailed_ && w == cacheW_ && h == cacheH_) return;
        std::vector<unsigned char> rgba;
        rasterFailed_ = !svgbin_detail::rasterize(doc_, w, h, rgba);
        if (rasterFailed_) { error_ = "rasterization failed"; return; }
        error_.clear();
        Texture old = tex_;
        tex_ = f.imageCreate(w, h, &rgba[0]);
        if (old.valid()) f.imageDestroy(old.native());
        cacheW_ = w;
        cacheH_ = h;
        draw(f, w, h);
    }

    bool valid() const { ensureLoaded(); return valid_; }
    const std::string& error() const { ensureLoaded(); return error_; }
    int intrinsicWidth() const { ensureLoaded(); return static_cast<int>(std::ceil(doc_.width)); }
    int intrinsicHeight() const { ensureLoaded(); return static_cast<int>(std::ceil(doc_.height)); }

    void reload() {
        loaded_ = false; valid_ = false; rasterFailed_ = false;
        tex_.reset(); cacheW_ = cacheH_ = 0;
        source_.clear(); doc_ = svgbin_detail::Document();
    }
    void clearCache() { rasterFailed_ = false; tex_.reset(); cacheW_ = cacheH_ = 0; }

private:
    void draw(Frame& f, int w, int h) {
        if (!tex_.valid()) return;
        ImageOptions io;
        io.width(opts_.hasWidth_ ? opts_.width_ : Size::px(static_cast<float>(w)))
          .height(opts_.hasHeight_ ? opts_.height_ : Size::px(static_cast<float>(h)))
          .radius(opts_.radius_);
        if (opts_.hasTint_) io.tint(opts_.tint_);
        f.image(tex_.native(), io);
    }
    void ensureLoaded() const {
        if (loaded_) return;
        loaded_ = true;
        if (source_.empty() && !path_.empty()) {
            std::FILE* fp = std::fopen(path_.c_str(), "rb");
            if (!fp) { error_ = "cannot open .cuivg file"; return; }
            std::fseek(fp, 0, SEEK_END);
            long n = std::ftell(fp);
            std::fseek(fp, 0, SEEK_SET);
            if (n > 0 && n < 16 * 1024 * 1024) {
                source_.resize(static_cast<std::size_t>(n));
                std::size_t got = std::fread(&source_[0], 1, source_.size(), fp);
                source_.resize(got);
            }
            std::fclose(fp);
        }
        valid_ = svgbin_detail::parse(&source_[0], source_.size(), doc_, &error_);
    }

    mutable std::string path_;
    mutable std::vector<unsigned char> source_;
    mutable std::string error_;
    BinSvgOptions opts_;
    mutable svgbin_detail::Document doc_;
    Texture tex_;
    mutable bool loaded_, valid_, rasterFailed_;
    int cacheW_, cacheH_;
};

} // namespace cuiplus

#endif // CUIPLUS_SVG_BINARY_HPP
