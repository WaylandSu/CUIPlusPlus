/*
 * CUI++ - lightweight SVG image drawing
 * -------------------------------------
 * Opt-in header: include <cui++/svg.hpp> when you need SVG images. It is not
 * pulled in by cui++.hpp on purpose, so applications that do not use SVG do
 * not pay the extra compile time.
 *
 * Design
 *   - Pure C++11, no third-party code, no new link dependency.
 *   - Parses a pragmatic SVG subset: path (all commands), rect/circle/ellipse/
 *     line/polyline/polygon, groups, fill/stroke/opacity/fill-rule, transforms,
 *     viewBox and linear gradients.
 *   - Rasterizes once per (document, pixel size) into straight RGBA and hands
 *     the result to CUI as a Texture. Every following frame only submits the
 *     same textured quad as an ordinary Image widget.
 *
 * Not supported (by design): animation, scripts, filters, text, patterns,
 * masks, clipPath, radial gradients, external resources.
 */
#ifndef CUIPLUS_SVG_HPP
#define CUIPLUS_SVG_HPP

#include "widget.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace cuiplus {
namespace svg_detail {

/* --------------------------------------------------------------------- */
/* Basic geometry                                                         */
/* --------------------------------------------------------------------- */
struct Pt {
    float x, y;
    Pt() : x(0), y(0) {}
    Pt(float x_, float y_) : x(x_), y(y_) {}
};
inline Pt mid(Pt a, Pt b) { return Pt((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f); }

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
inline Mat mul(const Mat& m, const Mat& n) {
    return Mat(m.a*n.a + m.c*n.b, m.b*n.a + m.d*n.b,
               m.a*n.c + m.c*n.d, m.b*n.c + m.d*n.d,
               m.a*n.e + m.c*n.f + m.e, m.b*n.e + m.d*n.f + m.f);
}
inline Pt apply(const Mat& m, Pt p) {
    return Pt(m.a*p.x + m.c*p.y + m.e, m.b*p.x + m.d*p.y + m.f);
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

/* --------------------------------------------------------------------- */
/* String / number helpers                                               */
/* --------------------------------------------------------------------- */
inline std::string trim(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\n' || s[b] == '\r')) ++b;
    while (e > b && (s[e-1] == ' ' || s[e-1] == '\t' || s[e-1] == '\n' || s[e-1] == '\r')) --e;
    return s.substr(b, e - b);
}
inline bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
inline bool isDigit(char c) { return c >= '0' && c <= '9'; }

inline float number(const std::string& s, float def = 0.0f) {
    if (s.empty()) return def;
    char* end = 0;
    float v = std::strtof(s.c_str(), &end);
    if (end == s.c_str()) return def;
    return v;
}

/* SVG length: unitless / px / pt / % are interpreted; other units ignored. */
inline float lengthValue(const std::string& s, float total, float def) {
    std::string t = trim(s);
    if (t.empty()) return def;
    char* end = 0;
    float v = std::strtof(t.c_str(), &end);
    if (end == t.c_str()) return def;
    std::string unit = trim(t.substr(static_cast<std::size_t>(end - t.c_str())));
    if (unit == "%") return v * 0.01f * total;
    if (unit == "pt") return v * (96.0f / 72.0f);
    if (unit == "pc") return v * 16.0f;
    if (unit == "in") return v * 96.0f;
    if (unit == "cm") return v * 96.0f / 2.54f;
    if (unit == "mm") return v * 96.0f / 25.4f;
    return v;
}

inline int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

inline RGBA parseColor(const std::string& in, bool* ok = 0) {
    if (ok) *ok = false;
    std::string s = trim(in);
    if (s.empty() || s == "none" || s == "transparent") return RGBA(0, 0, 0, 0);

    if (s[0] == '#') {
        std::string h = s.substr(1);
        int vals[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        std::size_t n = h.size() < 8 ? h.size() : 8;
        for (std::size_t i = 0; i < n; ++i) {
            int d = hexDigit(h[i]);
            if (d < 0) return RGBA(0, 0, 0, 1);
            vals[i] = d;
        }
        if (n == 3 || n == 4) {
            RGBA c(vals[0] * 17 / 255.0f, vals[1] * 17 / 255.0f,
                   vals[2] * 17 / 255.0f, n == 4 ? vals[3] * 17 / 255.0f : 1.0f);
            if (ok) *ok = true;
            return c;
        }
        if (n >= 6) {
            RGBA c((vals[0] * 16 + vals[1]) / 255.0f,
                   (vals[2] * 16 + vals[3]) / 255.0f,
                   (vals[4] * 16 + vals[5]) / 255.0f,
                   n >= 8 ? (vals[6] * 16 + vals[7]) / 255.0f : 1.0f);
            if (ok) *ok = true;
            return c;
        }
        return RGBA(0, 0, 0, 1);
    }

    if (s.compare(0, 4, "rgb(") == 0 || s.compare(0, 5, "rgba(") == 0) {
        std::size_t open = s.find('(');
        std::size_t close = s.find_last_of(')');
        if (close == std::string::npos) return RGBA(0, 0, 0, 1);
        std::string body = s.substr(open + 1, close - open - 1);
        std::vector<std::string> parts;
        std::size_t pos = 0;
        while (pos < body.size()) {
            std::size_t comma = body.find(',', pos);
            if (comma == std::string::npos) { parts.push_back(body.substr(pos)); break; }
            parts.push_back(body.substr(pos, comma - pos));
            pos = comma + 1;
        }
        if (parts.size() >= 3) {
            float r = lengthValue(parts[0], 255.0f, 0.0f);
            float g = lengthValue(parts[1], 255.0f, 0.0f);
            float b = lengthValue(parts[2], 255.0f, 0.0f);
            float a = parts.size() > 3 ? number(parts[3], 1.0f) : 1.0f;
            if (ok) *ok = true;
            return RGBA(r / 255.0f, g / 255.0f, b / 255.0f, a);
        }
    }

    static const char* names[] = {
        "black", "white", "red", "green", "blue", "yellow", "orange", "purple",
        "gray", "grey", "cyan", "magenta", "silver", "teal", "navy", "lime",
        "maroon", "aqua", "fuchsia", "olive"
    };
    static const unsigned codes[] = {
        0x000000, 0xffffff, 0xff0000, 0x008000, 0x0000ff, 0xffff00, 0xffa500, 0x800080,
        0x808080, 0x808080, 0x00ffff, 0xff00ff, 0xc0c0c0, 0x008080, 0x000080, 0x00ff00,
        0x800000, 0x00ffff, 0xff00ff, 0x808000
    };
    for (std::size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        if (s == names[i]) {
            if (ok) *ok = true;
            return RGBA(((codes[i] >> 16) & 255) / 255.0f,
                        ((codes[i] >> 8) & 255) / 255.0f,
                        (codes[i] & 255) / 255.0f, 1.0f);
        }
    }
    return RGBA(0, 0, 0, 1);
}

/* --------------------------------------------------------------------- */
/* Tiny XML tree                                                         */
/* --------------------------------------------------------------------- */
inline std::string decodeEntities(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '&') { out.push_back(s[i]); continue; }
        std::size_t end = s.find(';', i + 1);
        if (end == std::string::npos || end - i > 12) { out.push_back(s[i]); continue; }
        std::string e = s.substr(i + 1, end - i - 1);
        if (e == "amp") out.push_back('&');
        else if (e == "lt") out.push_back('<');
        else if (e == "gt") out.push_back('>');
        else if (e == "quot") out.push_back('"');
        else if (e == "apos") out.push_back('\'');
        else if (!e.empty() && e[0] == '#') {
            int base = 10;
            std::string digits = e.substr(1);
            if (!digits.empty() && (digits[0] == 'x' || digits[0] == 'X')) {
                base = 16; digits = digits.substr(1);
            }
            long cp = std::strtol(digits.c_str(), 0, base);
            if (cp >= 0 && cp <= 0x10ffff) {
                if (cp < 0x80) out.push_back(static_cast<char>(cp));
                else if (cp < 0x800) {
                    out.push_back(static_cast<char>(0xc0 | (cp >> 6)));
                    out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
                } else if (cp < 0x10000) {
                    out.push_back(static_cast<char>(0xe0 | (cp >> 12)));
                    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
                    out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
                } else {
                    out.push_back(static_cast<char>(0xf0 | (cp >> 18)));
                    out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3f)));
                    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
                    out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
                }
            }
        } else { out.push_back('&'); out.append(e); out.push_back(';'); }
        i = end;
    }
    return out;
}

struct XmlNode {
    std::string tag;
    std::map<std::string, std::string> attrs;
    std::vector<std::unique_ptr<XmlNode> > children;

    std::string attr(const char* name, const std::string& def = std::string()) const {
        std::map<std::string, std::string>::const_iterator it = attrs.find(name);
        return it == attrs.end() ? def : it->second;
    }
    std::string id() const { return attr("id"); }
};

inline std::unique_ptr<XmlNode> parseXml(const std::string& text) {
    std::unique_ptr<XmlNode> root;
    std::vector<XmlNode*> stack;
    std::size_t i = 0;
    while (i < text.size()) {
        std::size_t lt = text.find('<', i);
        if (lt == std::string::npos) break;
        i = lt + 1;
        if (i >= text.size()) break;

        if (text[i] == '?' || text[i] == '!') {
            std::size_t close;
            if (text.compare(i, 3, "--") == 0) close = text.find("-->", i + 3);
            else close = text.find('>', i + 1);
            if (close == std::string::npos) break;
            i = close + (text.compare(i, 3, "--") == 0 ? 3 : 1);
            continue;
        }
        if (text[i] == '/') {
            std::size_t close = text.find('>', i + 1);
            if (close == std::string::npos) break;
            if (!stack.empty()) stack.pop_back();
            i = close + 1;
            continue;
        }

        std::unique_ptr<XmlNode> node(new XmlNode());
        while (i < text.size() && !isSpace(text[i]) && text[i] != '/' && text[i] != '>') {
            node->tag.push_back(text[i++]);
        }
        if (node->tag.empty()) { ++i; continue; }

        bool selfClose = false;
        while (i < text.size()) {
            while (i < text.size() && isSpace(text[i])) ++i;
            if (i >= text.size()) break;
            if (text[i] == '>') { ++i; break; }
            if (text[i] == '/') { selfClose = true; ++i; if (i < text.size() && text[i] == '>') ++i; break; }
            std::string name;
            while (i < text.size() && !isSpace(text[i]) && text[i] != '=' && text[i] != '>' && text[i] != '/') {
                name.push_back(text[i++]);
            }
            while (i < text.size() && isSpace(text[i])) ++i;
            if (i >= text.size() || text[i] != '=') continue;
            ++i;
            while (i < text.size() && isSpace(text[i])) ++i;
            std::string value;
            if (i < text.size() && (text[i] == '"' || text[i] == '\'')) {
                char q = text[i++];
                while (i < text.size() && text[i] != q) value.push_back(text[i++]);
                if (i < text.size()) ++i;
            } else {
                while (i < text.size() && !isSpace(text[i]) && text[i] != '>') value.push_back(text[i++]);
            }
            if (!name.empty()) node->attrs[name] = decodeEntities(value);
        }
        XmlNode* raw = node.get();
        if (!root) { root = std::move(node); stack.push_back(raw); }
        else if (!stack.empty()) {
            stack.back()->children.push_back(std::move(node));
            if (!selfClose) stack.push_back(raw);
        }
    }
    return root;
}

/* --------------------------------------------------------------------- */
/* Path data                                                             */
/* --------------------------------------------------------------------- */
struct Cubic { Pt p0, c1, c2, p1; };
struct Subpath { std::vector<Pt> pts; bool closed; };

inline void flattenCubic(Pt p0, Pt c1, Pt c2, Pt p1, float tol,
                         std::vector<Pt>& out, int depth) {
    float d1 = (c1.x - p0.x) * (c1.x - p0.x) + (c1.y - p0.y) * (c1.y - p0.y);
    float d2 = (c2.x - p1.x) * (c2.x - p1.x) + (c2.y - p1.y) * (c2.y - p1.y);
    if (d1 <= tol * tol && d2 <= tol * tol || depth >= 12) {
        out.push_back(p1);
        return;
    }
    Pt p01 = mid(p0, c1), p12 = mid(c1, c2), p23 = mid(c2, p1);
    Pt p012 = mid(p01, p12), p123 = mid(p12, p23), pm = mid(p012, p123);
    flattenCubic(p0, p01, p012, pm, tol, out, depth + 1);
    flattenCubic(pm, p123, p23, p1, tol, out, depth + 1);
}

inline void arcToCubics(Pt from, float rx, float ry, float angleDeg, bool large,
                        bool sweep, Pt to, std::vector<Cubic>& out) {
    if (std::fabs(rx) < 1e-6f || std::fabs(ry) < 1e-6f || (from.x == to.x && from.y == to.y)) {
        out.push_back(Cubic{from, from, to, to});
        return;
    }
    float phi = angleDeg * 3.14159265f / 180.0f;
    float cp = std::cos(phi), sp = std::sin(phi);
    float dx = (from.x - to.x) * 0.5f, dy = (from.y - to.y) * 0.5f;
    float x1 = cp * dx + sp * dy;
    float y1 = -sp * dx + cp * dy;
    rx = std::fabs(rx); ry = std::fabs(ry);
    float lambda = x1 * x1 / (rx * rx) + y1 * y1 / (ry * ry);
    if (lambda > 1.0f) {
        float s = std::sqrt(lambda);
        rx *= s; ry *= s;
    }
    float sign = (large == sweep) ? -1.0f : 1.0f;
    float rx2 = rx * rx, ry2 = ry * ry;
    float num = rx2 * ry2 - rx2 * y1 * y1 - ry2 * x1 * x1;
    float den = rx2 * y1 * y1 + ry2 * x1 * x1;
    float coef = sign * std::sqrt(std::max(0.0f, num / std::max(1e-12f, den)));
    float cxp = coef * rx * y1 / ry;
    float cyp = coef * -ry * x1 / rx;
    float cx = cp * cxp - sp * cyp + (from.x + to.x) * 0.5f;
    float cy = sp * cxp + cp * cyp + (from.y + to.y) * 0.5f;

    float t1 = std::atan2((y1 - cyp) / ry, (x1 - cxp) / rx);
    float t2 = std::atan2((-y1 - cyp) / ry, (-x1 - cxp) / rx);
    float delta = t2 - t1;
    if (!sweep && delta > 0) delta -= 6.28318531f;
    if (sweep && delta < 0) delta += 6.28318531f;
    int n = std::max(1, static_cast<int>(std::ceil(std::fabs(delta) / 1.57079633f)));
    float step = delta / n;
    float alpha = 4.0f / 3.0f * std::tan(step * 0.25f);
    float t = t1;
    for (int k = 0; k < n; ++k) {
        float tnext = t + step;
        float ct = std::cos(t), st = std::sin(t);
        float cn = std::cos(tnext), sn = std::sin(tnext);
        Pt p0(cx + rx * ct * cp - ry * st * sp, cy + rx * ct * sp + ry * st * cp);
        Pt p1(cx + rx * cn * cp - ry * sn * sp, cy + rx * cn * sp + ry * sn * cp);
        Pt d0(-rx * st * cp - ry * ct * sp, -rx * st * sp + ry * ct * cp);
        Pt d1(-rx * sn * cp - ry * cn * sp, -rx * sn * sp + ry * cn * cp);
        out.push_back(Cubic{p0,
                            Pt(p0.x + alpha * d0.x, p0.y + alpha * d0.y),
                            Pt(p1.x - alpha * d1.x, p1.y - alpha * d1.y),
                            p1});
        t = tnext;
    }
}

struct PathScanner {
    const std::string& s;
    std::size_t i;
    explicit PathScanner(const std::string& str) : s(str), i(0) {}

    void skipDelims() {
        while (i < s.size() && (isSpace(s[i]) || s[i] == ',')) ++i;
    }
    bool number(float& v) {
        skipDelims();
        if (i >= s.size()) return false;
        std::size_t start = i;
        if (s[i] == '+' || s[i] == '-') ++i;
        bool digit = false;
        while (i < s.size() && isDigit(s[i])) { ++i; digit = true; }
        if (i < s.size() && s[i] == '.') {
            ++i;
            while (i < s.size() && isDigit(s[i])) { ++i; digit = true; }
        }
        if (!digit) { i = start; return false; }
        if (i < s.size() && (s[i] == 'e' || s[i] == 'E')) {
            std::size_t save = i;
            ++i;
            if (i < s.size() && (s[i] == '+' || s[i] == '-')) ++i;
            bool ed = false;
            while (i < s.size() && isDigit(s[i])) { ++i; ed = true; }
            if (!ed) i = save;
        }
        v = std::strtof(s.substr(start, i - start).c_str(), 0);
        return true;
    }
    bool command(char& c) {
        skipDelims();
        if (i >= s.size()) return false;
        char ch = s[i];
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')) {
            c = ch; ++i; return true;
        }
        return false;
    }
};

/* Parse SVG path data, apply the element transform and flatten to polygons. */
inline std::vector<Subpath> parsePath(const std::string& d, const Mat& mat, float tol) {
    std::vector<Subpath> result;
    Subpath cur;
    PathScanner sc(d);
    Pt p(0, 0), start(0, 0), lastC2(0, 0), lastQ(0, 0);
    char cmd = 0, prev = 0;
    bool haveCmd = false;

    while (true) {
        char nextCmd = 0;
        bool isNew = sc.command(nextCmd);
        if (isNew) { cmd = nextCmd; haveCmd = true; }
        if (!haveCmd) break;
        char lower = static_cast<char>(cmd >= 'A' && cmd <= 'Z' ? cmd - 'A' + 'a' : cmd);
        /* SVG: lowercase commands are relative, uppercase are absolute. */
        bool rel = cmd == lower;
        if (lower == 'z') {
            if (!cur.pts.empty()) {
                cur.pts.push_back(start);
                cur.closed = true;
                result.push_back(cur);
                cur = Subpath();
            }
            p = start;
            prev = lower;
            if (!isNew) break;
            continue;
        }

        bool consumed = false;
        if (lower == 'm' || lower == 'l' || lower == 't') {
            float x, y;
            while (sc.number(x) && sc.number(y)) {
                consumed = true;
                if (lower == 'm' && cur.pts.empty() == false) {
                    cur.pts.push_back(start);
                    result.push_back(cur);
                    cur = Subpath();
                }
                Pt q = rel ? Pt(p.x + x, p.y + y) : Pt(x, y);
                if (lower == 'm') {
                    start = q;
                    cur.pts.push_back(apply(mat, q));
                } else if (lower == 'l') {
                    cur.pts.push_back(apply(mat, q));
                } else {
                    Pt ctrl = (prev == 'q' || prev == 't') ? Pt(2*p.x - lastQ.x, 2*p.y - lastQ.y) : p;
                    Cubic c = Cubic{apply(mat, p), apply(mat, ctrl), apply(mat, q), apply(mat, q)};
                    flattenCubic(c.p0, c.c1, c.c2, c.p1, tol, cur.pts, 0);
                    lastQ = ctrl;
                }
                p = q;
                if (lower == 'm') { cmd = rel ? 'l' : 'L'; prev = lower; break; }
                prev = lower;
            }
        } else if (lower == 'h' || lower == 'v') {
            float v;
            while (sc.number(v)) {
                consumed = true;
                Pt q = p;
                if (lower == 'h') q.x = rel ? p.x + v : v;
                else q.y = rel ? p.y + v : v;
                cur.pts.push_back(apply(mat, q));
                p = q;
                prev = lower;
            }
        } else if (lower == 'c' || lower == 's') {
            float x1, y1, x2, y2, x, y;
            while (true) {
                if (lower == 'c') {
                    if (!sc.number(x1) || !sc.number(y1) || !sc.number(x2) ||
                        !sc.number(y2) || !sc.number(x) || !sc.number(y)) break;
                } else {
                    if (!sc.number(x2) || !sc.number(y2) || !sc.number(x) || !sc.number(y)) break;
                    x1 = (prev == 'c' || prev == 's') ? 2*p.x - lastC2.x : p.x;
                    y1 = (prev == 'c' || prev == 's') ? 2*p.y - lastC2.y : p.y;
                }
                consumed = true;
                Pt c1 = rel ? Pt(p.x + x1, p.y + y1) : Pt(x1, y1);
                Pt c2 = rel ? Pt(p.x + x2, p.y + y2) : Pt(x2, y2);
                Pt end = rel ? Pt(p.x + x, p.y + y) : Pt(x, y);
                Cubic c = Cubic{apply(mat, p), apply(mat, c1), apply(mat, c2), apply(mat, end)};
                flattenCubic(c.p0, c.c1, c.c2, c.p1, tol, cur.pts, 0);
                lastC2 = c2;
                p = end;
                prev = lower;
            }
        } else if (lower == 'q' || lower == 't') {
            float qx, qy, x, y;
            while (true) {
                if (lower == 'q') {
                    if (!sc.number(qx) || !sc.number(qy) || !sc.number(x) || !sc.number(y)) break;
                } else {
                    if (!sc.number(x) || !sc.number(y)) break;
                    qx = (prev == 'q' || prev == 't') ? 2*p.x - lastQ.x : p.x;
                    qy = (prev == 'q' || prev == 't') ? 2*p.y - lastQ.y : p.y;
                }
                consumed = true;
                Pt c = rel ? Pt(p.x + qx, p.y + qy) : Pt(qx, qy);
                Pt end = rel ? Pt(p.x + x, p.y + y) : Pt(x, y);
                Pt c1(p.x + (c.x - p.x) * 2.0f / 3.0f, p.y + (c.y - p.y) * 2.0f / 3.0f);
                Pt c2(end.x + (c.x - end.x) * 2.0f / 3.0f,
                      end.y + (c.y - end.y) * 2.0f / 3.0f);
                Cubic cubic = Cubic{apply(mat, p), apply(mat, c1), apply(mat, c2), apply(mat, end)};
                flattenCubic(cubic.p0, cubic.c1, cubic.c2, cubic.p1, tol, cur.pts, 0);
                lastQ = c;
                p = end;
                prev = lower;
            }
        } else if (lower == 'a') {
            float rx, ry, angle, large, sweep, x, y;
            while (sc.number(rx) && sc.number(ry) && sc.number(angle) &&
                   sc.number(large) && sc.number(sweep) && sc.number(x) && sc.number(y)) {
                consumed = true;
                Pt end = rel ? Pt(p.x + x, p.y + y) : Pt(x, y);
                std::vector<Cubic> arcs;
                arcToCubics(p, rx, ry, angle, large != 0.0f, sweep != 0.0f, end, arcs);
                for (std::size_t k = 0; k < arcs.size(); ++k) {
                    Cubic c = Cubic{apply(mat, arcs[k].p0), apply(mat, arcs[k].c1),
                                    apply(mat, arcs[k].c2), apply(mat, arcs[k].p1)};
                    flattenCubic(c.p0, c.c1, c.c2, c.p1, tol, cur.pts, 0);
                }
                p = end;
                prev = lower;
            }
        } else {
            ++sc.i;
        }

        if (!consumed) {
            if (isNew) continue;
            break;
        }
        if (!isNew) {
            /* Re-read the next token; explicit commands are consumed above. */
            if (sc.i >= sc.s.size()) break;
        }
    }
    if (!cur.pts.empty()) result.push_back(cur);
    return result;
}

/* --------------------------------------------------------------------- */
/* Styles and gradients                                                  */
/* --------------------------------------------------------------------- */
inline Mat parseTransform(const std::string& value);

struct Stop { float offset; RGBA color; };
struct Gradient {
    bool userSpace;
    float x1, y1, x2, y2;
    std::vector<Stop> stops;
    Gradient() : userSpace(false), x1(0), y1(0), x2(1), y2(0) {}
};
struct Style {
    RGBA fill;
    RGBA stroke;
    float strokeWidth;
    float opacity;
    bool hasFill, hasStroke, evenOdd;
    std::string fillRef, strokeRef;
    std::string linecap, linejoin;
    Mat mat;
    Style() : fill(0, 0, 0, 1), stroke(0, 0, 0, 1), strokeWidth(1), opacity(1),
              hasFill(true), hasStroke(false), evenOdd(false), mat() {}
};

inline void applyStyleAttrs(const XmlNode& n, Style& s, float viewportW, float viewportH) {
    if (n.attrs.find("fill") != n.attrs.end()) {
        std::string v = n.attr("fill");
        if (v.compare(0, 5, "url(#") == 0 && v.size() > 6) {
            s.fillRef = v.substr(5, v.size() - 6);
            s.hasFill = true;
        } else {
            bool ok = false;
            RGBA c = parseColor(v, &ok);
            s.hasFill = ok && c.a > 0.0f;
            s.fill = c;
            s.fillRef.clear();
        }
    }
    if (n.attrs.find("stroke") != n.attrs.end()) {
        std::string v = n.attr("stroke");
        if (v.compare(0, 5, "url(#") == 0 && v.size() > 6) {
            s.strokeRef = v.substr(5, v.size() - 6);
            s.hasStroke = true;
        } else {
            bool ok = false;
            RGBA c = parseColor(v, &ok);
            s.hasStroke = ok && c.a > 0.0f;
            s.stroke = c;
            s.strokeRef.clear();
        }
    }
    if (n.attrs.find("stroke-width") != n.attrs.end())
        s.strokeWidth = std::max(0.0f, lengthValue(n.attr("stroke-width"), viewportW, 1.0f));
    if (n.attrs.find("opacity") != n.attrs.end())
        s.opacity *= std::max(0.0f, std::min(1.0f, number(n.attr("opacity"), 1.0f)));
    if (n.attrs.find("fill-opacity") != n.attrs.end())
        s.fill.a *= std::max(0.0f, std::min(1.0f, number(n.attr("fill-opacity"), 1.0f)));
    if (n.attrs.find("stroke-opacity") != n.attrs.end())
        s.stroke.a *= std::max(0.0f, std::min(1.0f, number(n.attr("stroke-opacity"), 1.0f)));
    if (n.attr("fill-rule") == "evenodd") s.evenOdd = true;
    if (n.attrs.find("stroke-linecap") != n.attrs.end()) s.linecap = n.attr("stroke-linecap");
    if (n.attrs.find("stroke-linejoin") != n.attrs.end()) s.linejoin = n.attr("stroke-linejoin");
    if (n.attrs.find("transform") != n.attrs.end()) s.mat = mul(s.mat, parseTransform(n.attr("transform")));
}

inline Mat parseTransform(const std::string& value) {
    Mat m;
    std::size_t i = 0;
    while (i < value.size()) {
        std::size_t p = value.find_first_not_of(" ,\t\r\n", i);
        if (p == std::string::npos) break;
        std::size_t open = value.find('(', p);
        if (open == std::string::npos) break;
        std::size_t close = value.find(')', open + 1);
        if (close == std::string::npos) break;
        std::string name = trim(value.substr(p, open - p));
        std::string args = value.substr(open + 1, close - open - 1);
        std::vector<float> v;
        PathScanner sc(args);
        float f;
        while (sc.number(f)) v.push_back(f);
        Mat n;
        if (name == "matrix" && v.size() >= 6)
            n = Mat(v[0], v[1], v[2], v[3], v[4], v[5]);
        else if (name == "translate")
            n = Mat(1, 0, 0, 1, v.empty() ? 0 : v[0], v.size() > 1 ? v[1] : 0);
        else if (name == "scale")
            n = Mat(v.empty() ? 1 : v[0], 0, 0, v.size() > 1 ? v[1] : (v.empty() ? 1 : v[0]), 0, 0);
        else if (name == "rotate" && !v.empty()) {
            float a = v[0] * 3.14159265f / 180.0f;
            Mat r(std::cos(a), std::sin(a), -std::sin(a), std::cos(a), 0, 0);
            if (v.size() >= 3) {
                Mat t1(1, 0, 0, 1, -v[1], -v[2]);
                Mat t2(1, 0, 0, 1, v[1], v[2]);
                n = mul(mul(t2, r), t1);
            } else n = r;
        }
        else if (name == "skewX" && !v.empty())
            n = Mat(1, 0, std::tan(v[0] * 3.14159265f / 180.0f), 1, 0, 0);
        else if (name == "skewY" && !v.empty())
            n = Mat(1, std::tan(v[0] * 3.14159265f / 180.0f), 0, 1, 0, 0);
        m = mul(m, n);
        i = close + 1;
    }
    return m;
}

/* --------------------------------------------------------------------- */
/* Document                                                              */
/* --------------------------------------------------------------------- */
struct Document {
    std::unique_ptr<XmlNode> root;
    std::map<std::string, Gradient> gradients;
    float width, height;
    float vx, vy, vw, vh;
    bool hasViewBox;
    std::string aspect;
    std::string error;

    Document() : width(0), height(0), vx(0), vy(0), vw(0), vh(0), hasViewBox(false) {}
    bool valid() const { return error.empty() && root.get() != 0; }
};

inline Document parseDocument(const std::string& source) {
    Document doc;
    doc.root = parseXml(source);
    if (!doc.root || doc.root->tag != "svg") {
        doc.error = "missing <svg> root";
        return doc;
    }
    const XmlNode& svg = *doc.root;
    doc.width = lengthValue(svg.attr("width"), 0, 0);
    doc.height = lengthValue(svg.attr("height"), 0, 0);
    std::string vb = svg.attr("viewBox");
    PathScanner sc(vb);
    float vals[4];
    if (sc.number(vals[0]) && sc.number(vals[1]) && sc.number(vals[2]) && sc.number(vals[3]) &&
        vals[2] > 0 && vals[3] > 0) {
        doc.vx = vals[0]; doc.vy = vals[1]; doc.vw = vals[2]; doc.vh = vals[3];
        doc.hasViewBox = true;
        if (doc.width <= 0) doc.width = doc.vw;
        if (doc.height <= 0) doc.height = doc.vh;
    }
    if (doc.width <= 0) doc.width = 100;
    if (doc.height <= 0) doc.height = 100;
    doc.aspect = svg.attr("preserveAspectRatio", "xMidYMid meet");

    std::vector<const XmlNode*> stack;
    stack.push_back(&svg);
    while (!stack.empty()) {
        const XmlNode* n = stack.back();
        stack.pop_back();
        if (n->tag == "linearGradient") {
            Gradient g;
            g.userSpace = n->attr("gradientUnits") == "userSpaceOnUse";
            g.x1 = number(n->attr("x1", g.userSpace ? "0" : "0"), 0);
            g.y1 = number(n->attr("y1", "0"), 0);
            g.x2 = number(n->attr("x2", g.userSpace ? "1" : "1"), 1);
            g.y2 = number(n->attr("y2", "0"), 0);
            if (!g.userSpace) {
                g.x1 = lengthValue(n->attr("x1", "0%"), 1, 0);
                g.y1 = lengthValue(n->attr("y1", "0%"), 1, 0);
                g.x2 = lengthValue(n->attr("x2", "100%"), 1, 1);
                g.y2 = lengthValue(n->attr("y2", "0%"), 1, 0);
            }
            for (std::size_t i = 0; i < n->children.size(); ++i) {
                const XmlNode& c = *n->children[i];
                if (c.tag != "stop") continue;
                Stop stop;
                stop.offset = std::max(0.0f, std::min(1.0f,
                    lengthValue(c.attr("offset", "0%"), 1, 0)));
                std::string sc2 = c.attr("stop-color", "black");
                bool ok = false;
                stop.color = parseColor(sc2, &ok);
                if (!ok) stop.color = RGBA(0, 0, 0, 1);
                if (c.attrs.find("stop-opacity") != c.attrs.end())
                    stop.color.a *= std::max(0.0f, std::min(1.0f, number(c.attr("stop-opacity"), 1.0f)));
                g.stops.push_back(stop);
            }
            if (!g.stops.empty()) {
                std::stable_sort(g.stops.begin(), g.stops.end(),
                                 [](const Stop& a, const Stop& b) { return a.offset < b.offset; });
                std::string id = n->id();
                if (!id.empty()) doc.gradients[id] = g;
            }
        }
        for (std::size_t i = 0; i < n->children.size(); ++i) {
            const XmlNode& c = *n->children[i];
            if (c.tag == "stop" || c.tag == "style" ||
                c.tag == "title" || c.tag == "desc") continue;
            stack.push_back(&c);
        }
    }
    return doc;
}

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
        if (t >= g.stops[i].offset && t <= g.stops[i+1].offset) {
            a = &g.stops[i]; b = &g.stops[i+1]; break;
        }
    }
    float span = b->offset - a->offset;
    float k = span > 1e-6f ? (t - a->offset) / span : 0.0f;
    return RGBA(a->color.r + (b->color.r - a->color.r) * k,
                a->color.g + (b->color.g - a->color.g) * k,
                a->color.b + (b->color.b - a->color.b) * k,
                a->color.a + (b->color.a - a->color.a) * k);
}

/* --------------------------------------------------------------------- */
/* Software rasterizer                                                   */
/* --------------------------------------------------------------------- */
struct Edge { float x0, y0, y1, dir, slope; };

struct Raster {
    int w, h;
    std::vector<unsigned char> px;
    std::vector<float> cov;
    std::vector<std::size_t> dirty;
    std::vector<Edge> edges;

    Raster(int w_, int h_) : w(w_), h(h_), px(static_cast<std::size_t>(w_ * h_ * 4), 0),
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
            float r = std::min(x1, static_cast<float>(i + 1));
            if (r > l) {
                if (row[i] <= 0.0f) dirty.push_back(static_cast<std::size_t>(y) * w + i);
                row[i] += (r - l) * 0.25f;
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

        /* Bucket crossings by scanline so each subrow only visits the edges
         * that actually cross it. Without this, large stroke batches turn into
         * O(rows * edges) work. */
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
                        addSpan(y, crosses[k].x, crosses[k+1].x);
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
        px[idx]     = static_cast<unsigned char>(std::max(0.0f, std::min(1.0f, or_)) * 255.0f + 0.5f);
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
            if (grad) c = evalGradient(*grad, Pt(x + 0.5f, y + 0.5f), bb, view);
            c.a *= opacity;
            blend(x, y, coverage, c);
        }
        dirty.clear();
    }
};

/* --------------------------------------------------------------------- */
/* Shape construction and drawing                                        */
/* --------------------------------------------------------------------- */
inline void addEdge(std::vector<Edge>& edges, Pt a, Pt b) {
    if (std::fabs(b.y - a.y) < 1e-6f) return;
    Edge e;
    e.x0 = a.x; e.y0 = a.y; e.y1 = b.y;
    e.dir = b.y > a.y ? 1 : -1;
    e.slope = (b.x - a.x) / (b.y - a.y);
    edges.push_back(e);
}

inline void emitCubic(std::vector<Pt>& out, const Mat& mat,
                      Pt p0, Pt c1, Pt c2, Pt p1, float tol) {
    flattenCubic(apply(mat, p0), apply(mat, c1), apply(mat, c2), apply(mat, p1),
                 tol, out, 0);
}

inline void addPolygonEdges(std::vector<Edge>& edges, const std::vector<Pt>& pts) {
    if (pts.size() < 3) return;
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) addEdge(edges, pts[i], pts[i+1]);
    addEdge(edges, pts.back(), pts.front());
}

inline void fillPolygon(Raster& r, const std::vector<Pt>& pts, bool evenOdd,
                        const RGBA& solid, const Gradient* grad,
                        const BBox& bb, const Mat& view, float opacity) {
    r.edges.clear();
    addPolygonEdges(r.edges, pts);
    r.fillEdges(evenOdd);
    r.commit(solid, grad, bb, view, opacity);
}

inline void fillSubpaths(Raster& r, const std::vector<Subpath>& subs, bool evenOdd,
                         const RGBA& solid, const Gradient* grad,
                         const BBox& bb, const Mat& view, float opacity) {
    r.edges.clear();
    for (std::size_t s = 0; s < subs.size(); ++s) {
        const std::vector<Pt>& pts = subs[s].pts;
        for (std::size_t i = 0; i + 1 < pts.size(); ++i) addEdge(r.edges, pts[i], pts[i+1]);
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
            Pt a = pts[i], b = pts[i+1];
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
                /* Cheap miter substitute: a square patch hides the wedge gap
                 * between two consecutive stroke quads. */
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

inline std::vector<Subpath> shapeSubpaths(const XmlNode& n, const Mat& mat,
                                          float tol, float viewportW) {
    std::vector<Subpath> out;
    const std::string& tag = n.tag;
    if (tag == "path") {
        return parsePath(n.attr("d"), mat, tol);
    }
    if (tag == "line") {
        Subpath s;
        s.closed = false;
        s.pts.push_back(apply(mat, Pt(lengthValue(n.attr("x1"), viewportW, 0),
                                      lengthValue(n.attr("y1"), viewportW, 0))));
        s.pts.push_back(apply(mat, Pt(lengthValue(n.attr("x2"), viewportW, 0),
                                      lengthValue(n.attr("y2"), viewportW, 0))));
        out.push_back(s);
        return out;
    }
    if (tag == "polyline" || tag == "polygon") {
        PathScanner sc(n.attr("points"));
        float x, y;
        Subpath s;
        s.closed = tag == "polygon";
        while (sc.number(x) && sc.number(y)) s.pts.push_back(apply(mat, Pt(x, y)));
        if (s.closed && !s.pts.empty()) s.pts.push_back(s.pts[0]);
        if (!s.pts.empty()) out.push_back(s);
        return out;
    }
    if (tag == "circle" || tag == "ellipse") {
        float cx = lengthValue(n.attr("cx"), viewportW, 0);
        float cy = lengthValue(n.attr("cy"), viewportW, 0);
        float rx = tag == "circle" ? lengthValue(n.attr("r"), viewportW, 0)
                                   : lengthValue(n.attr("rx"), viewportW, 0);
        float ry = tag == "circle" ? rx : lengthValue(n.attr("ry"), viewportW, 0);
        if (rx <= 0 || ry <= 0) return out;
        const float k = 0.5522847498f;
        Subpath s;
        s.closed = true;
        emitCubic(s.pts, mat, Pt(cx + rx, cy), Pt(cx + rx, cy + ry * k),
                  Pt(cx + rx * k, cy + ry), Pt(cx, cy + ry), tol);
        emitCubic(s.pts, mat, Pt(cx, cy + ry), Pt(cx - rx * k, cy + ry),
                  Pt(cx - rx, cy + ry * k), Pt(cx - rx, cy), tol);
        emitCubic(s.pts, mat, Pt(cx - rx, cy), Pt(cx - rx, cy - ry * k),
                  Pt(cx - rx * k, cy - ry), Pt(cx, cy - ry), tol);
        emitCubic(s.pts, mat, Pt(cx, cy - ry), Pt(cx + rx * k, cy - ry),
                  Pt(cx + rx, cy - ry * k), Pt(cx + rx, cy), tol);
        out.push_back(s);
        return out;
    }
    if (tag == "rect") {
        float x = lengthValue(n.attr("x"), viewportW, 0);
        float y = lengthValue(n.attr("y"), viewportW, 0);
        float w = lengthValue(n.attr("width"), viewportW, 0);
        float h = lengthValue(n.attr("height"), viewportW, 0);
        if (w <= 0 || h <= 0) return out;
        Subpath s;
        s.closed = true;
        float rx = lengthValue(n.attr("rx"), w, 0);
        float ry = lengthValue(n.attr("ry"), h, 0);
        if (rx <= 0 && ry <= 0) {
            s.pts.push_back(apply(mat, Pt(x, y)));
            s.pts.push_back(apply(mat, Pt(x + w, y)));
            s.pts.push_back(apply(mat, Pt(x + w, y + h)));
            s.pts.push_back(apply(mat, Pt(x, y + h)));
        } else {
            if (rx <= 0) rx = ry;
            if (ry <= 0) ry = rx;
            rx = std::min(rx, w * 0.5f);
            ry = std::min(ry, h * 0.5f);
            const float k = 0.5522847498f;
            s.pts.push_back(apply(mat, Pt(x + rx, y)));
            s.pts.push_back(apply(mat, Pt(x + w - rx, y)));
            emitCubic(s.pts, mat, Pt(x + w - rx, y), Pt(x + w - rx + rx * k, y),
                      Pt(x + w, y + ry - ry * k), Pt(x + w, y + ry), tol);
            s.pts.push_back(apply(mat, Pt(x + w, y + h - ry)));
            emitCubic(s.pts, mat, Pt(x + w, y + h - ry),
                      Pt(x + w, y + h - ry + ry * k),
                      Pt(x + w - rx + rx * k, y + h), Pt(x + w - rx, y + h), tol);
            s.pts.push_back(apply(mat, Pt(x + rx, y + h)));
            emitCubic(s.pts, mat, Pt(x + rx, y + h), Pt(x + rx - rx * k, y + h),
                      Pt(x, y + h - ry + ry * k), Pt(x, y + h - ry), tol);
            s.pts.push_back(apply(mat, Pt(x, y + ry)));
            emitCubic(s.pts, mat, Pt(x, y + ry), Pt(x, y + ry - ry * k),
                      Pt(x + rx - rx * k, y), Pt(x + rx, y), tol);
        }
        out.push_back(s);
    }
    return out;
}

inline void drawNode(const XmlNode& n, const Style& parent, const Document& doc,
                     Raster& r, const Mat& view, float vpW, float vpH, float tol) {
    if (n.tag == "defs" || n.tag == "linearGradient" || n.tag == "stop" ||
        n.tag == "style" || n.tag == "title" || n.tag == "desc") return;

    Style s = parent;
    applyStyleAttrs(n, s, vpW, vpH);

    bool container = (n.tag == "svg" || n.tag == "g" || n.tag == "a" ||
                      n.tag == "symbol" || n.tag == "switch");
    if (!container) {
        std::vector<Subpath> subs = shapeSubpaths(n, s.mat, tol, vpW);
        if (!subs.empty()) {
            BBox bb;
            for (std::size_t k = 0; k < subs.size(); ++k)
                for (std::size_t j = 0; j < subs[k].pts.size(); ++j) bb.add(subs[k].pts[j]);
            if (!bb.empty()) {
                if (s.hasFill) {
                    const Gradient* grad = 0;
                    if (!s.fillRef.empty()) {
                        std::map<std::string, Gradient>::const_iterator it = doc.gradients.find(s.fillRef);
                        if (it != doc.gradients.end()) grad = &it->second;
                    }
                    fillSubpaths(r, subs, s.evenOdd, s.fill, grad, bb, view, s.opacity);
                }
                if (s.hasStroke) {
                    RGBA stroke = s.stroke;
                    strokeSubpaths(r, subs, stroke, s.strokeWidth, matScale(s.mat),
                                   s.opacity, s.linecap == "round",
                                   s.linejoin == "round", bb, view);
                }
            }
        }
    }
    for (std::size_t i = 0; i < n.children.size(); ++i)
        drawNode(*n.children[i], s, doc, r, view, vpW, vpH, tol);
}

inline bool rasterizeDocument(const Document& doc, int w, int h,
                              std::vector<unsigned char>& out) {
    if (!doc.valid() || w < 1 || h < 1) return false;
    Mat view;
    if (doc.hasViewBox) {
        float sx = static_cast<float>(w) / doc.vw;
        float sy = static_cast<float>(h) / doc.vh;
        bool none = doc.aspect.find("none") != std::string::npos;
        if (none) {
            view = Mat(sx, 0, 0, sy, -doc.vx * sx, -doc.vy * sy);
        } else {
            bool slice = doc.aspect.find("slice") != std::string::npos;
            float s = slice ? std::max(sx, sy) : std::min(sx, sy);
            float tx = (static_cast<float>(w) - doc.vw * s) * 0.5f - doc.vx * s;
            float ty = (static_cast<float>(h) - doc.vh * s) * 0.5f - doc.vy * s;
            view = Mat(s, 0, 0, s, tx, ty);
        }
    }
    Raster r(w, h);
    Style init;
    init.mat = view;
    applyStyleAttrs(*doc.root, init, static_cast<float>(w), static_cast<float>(h));
    float tol = 1.0f / std::max(0.25f, matScale(view));
    for (std::size_t i = 0; i < doc.root->children.size(); ++i)
        drawNode(*doc.root->children[i], init, doc, r, view,
                 static_cast<float>(w), static_cast<float>(h), tol);
    out = r.px;
    return true;
}

} // namespace svg_detail

/* --------------------------------------------------------------------- */
/* SvgOptions - fluent options, same style as ImageOptions                */
/* --------------------------------------------------------------------- */
class SvgOptions {
public:
    SvgOptions& width(Size v)         { width_ = v; hasWidth_ = true; return *this; }
    SvgOptions& height(Size v)        { height_ = v; hasHeight_ = true; return *this; }
    SvgOptions& radius(float v)       { radius_ = v; return *this; }
    SvgOptions& tint(Color v)         { tint_ = v; hasTint_ = true; return *this; }
    /* Resolution used for the cached texture. 0 means the SVG's intrinsic size. */
    SvgOptions& rasterSize(int w, int h) { rasterW_ = w; rasterH_ = h; return *this; }
    SvgOptions& maxRasterSize(int n)  { maxRaster_ = std::max(16, n); return *this; }

private:
    friend class Svg;
    Size width_, height_;
    Color tint_;
    bool hasWidth_ = false, hasHeight_ = false, hasTint_ = false;
    int rasterW_ = 0, rasterH_ = 0, maxRaster_ = 2048;
    float radius_ = 0.0f;
};

/* --------------------------------------------------------------------- */
/* Svg - retained widget, lazily parsed and cached as a Texture           */
/* --------------------------------------------------------------------- */
class Svg : public Widget {
public:
    explicit Svg(const std::string& path, SvgOptions opts = SvgOptions())
        : Widget(), path_(path), opts_(opts), loaded_(false), valid_(false),
          cacheW_(0), cacheH_(0), rasterFailed_(false) {}

    static std::unique_ptr<Svg> fromMemory(const std::string& svg,
                                           SvgOptions opts = SvgOptions()) {
        std::unique_ptr<Svg> w(new Svg(std::string(), opts));
        w->source_ = svg;
        return w;
    }

    /* Bake to straight RGBA without a CUI context. Handy for tests/offline use. */
    static bool rasterize(const std::string& svg, int w, int h,
                          std::vector<unsigned char>& rgba, std::string* error = 0) {
        svg_detail::Document doc = svg_detail::parseDocument(svg);
        if (!doc.valid()) {
            if (error) *error = doc.error;
            return false;
        }
        if (!svg_detail::rasterizeDocument(doc, w, h, rgba)) {
            if (error) *error = "rasterization failed";
            return false;
        }
        return true;
    }

    void paint(Frame& f) override {
        ensureLoaded();
        if (!valid_) return;

        int w = opts_.rasterW_ > 0 ? opts_.rasterW_ : static_cast<int>(std::ceil(doc_.width));
        int h = opts_.rasterH_ > 0 ? opts_.rasterH_ : static_cast<int>(std::ceil(doc_.height));
        w = std::max(1, std::min(opts_.maxRaster_, w));
        h = std::max(1, std::min(opts_.maxRaster_, h));
        if (tex_.valid() && w == cacheW_ && h == cacheH_) {
            draw(f, w, h);
            return;
        }
        if (rasterFailed_ && w == cacheW_ && h == cacheH_) return;

        std::vector<unsigned char> rgba;
        rasterFailed_ = !svg_detail::rasterizeDocument(doc_, w, h, rgba);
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
    int intrinsicWidth() const  { ensureLoaded(); return static_cast<int>(std::ceil(doc_.width)); }
    int intrinsicHeight() const { ensureLoaded(); return static_cast<int>(std::ceil(doc_.height)); }

    void reload() {
        loaded_ = false; valid_ = false; rasterFailed_ = false;
        tex_.reset(); cacheW_ = cacheH_ = 0; doc_ = svg_detail::Document();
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
            if (!fp) { error_ = "cannot open SVG file"; return; }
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
        doc_ = svg_detail::parseDocument(source_);
        valid_ = doc_.valid();
        error_ = doc_.error;
    }

    mutable std::string path_, source_, error_;
    SvgOptions opts_;
    mutable svg_detail::Document doc_;
    Texture tex_;
    mutable bool loaded_, valid_, rasterFailed_;
    int cacheW_, cacheH_;
};

} // namespace cuiplus

#endif // CUIPLUS_SVG_HPP
