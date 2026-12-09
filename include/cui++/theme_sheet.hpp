/*
 * CUI++ - lightweight theme stylesheet and serialization
 * ------------------------------------------------------
 * Opt-in header. No external dependency. The format is deliberately small:
 * INI-style `key = value` lines, optionally wrapped in a flat JSON object.
 * Colors use #RRGGBB or #RRGGBBAA. Values are applied to an existing
 * cui_theme through ThemeStyle, so CUI remains the source of truth.
 *
 *   #include <cui++/theme_sheet.hpp>
 *   ThemeSheet sheet;
 *   sheet.set("metrics.radius_control", 6)
 *        .set("color.accent", "#7C5CFF");
 *   sheet.apply(style);
 */
#ifndef CUIPLUS_THEME_SHEET_HPP
#define CUIPLUS_THEME_SHEET_HPP

#include "types.hpp"
#include "frame.hpp"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <string>

namespace cuiplus {

namespace detail {
inline std::string sheetTrim(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

inline std::string sheetUnquote(std::string s) {
    s = sheetTrim(s);
    if (s.size() >= 2 && ((s[0] == '"' && s[s.size() - 1] == '"') ||
                         (s[0] == '\'' && s[s.size() - 1] == '\'')))
        return s.substr(1, s.size() - 2);
    return s;
}

inline bool sheetFloat(const std::string& s, float& out) {
    if (s.empty()) return false;
    char* end = nullptr;
    float v = std::strtof(s.c_str(), &end);
    if (!end || *end != '\0') return false;
    out = v;
    return true;
}

inline bool sheetColor(const std::string& s, Color& out) {
    std::string v = sheetTrim(s);
    if (v.size() < 7 || v[0] != '#') return false;
    unsigned long hex = std::strtoul(v.c_str() + 1, nullptr, 16);
    if (v.size() == 7) { out = Color::rgb(static_cast<unsigned>(hex)); return true; }
    if (v.size() == 9) { out = Color::rgba(static_cast<unsigned>(hex)); return true; }
    return false;
}

inline std::string sheetNum(float v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.5g", v);
    return std::string(buf);
}

inline std::string sheetCanonicalKey(const std::string& raw) {
    if (raw == "metrics.radius_control") return "metrics.radius.control";
    if (raw == "metrics.radius_panel") return "metrics.radius.panel";
    if (raw == "metrics.radius_surface") return "metrics.radius.surface";
    if (raw == "metrics.radius_dialog") return "metrics.radius.dialog";
    if (raw == "metrics.control_sm") return "metrics.control.sm";
    if (raw == "metrics.control_md") return "metrics.control.md";
    if (raw == "metrics.control_lg") return "metrics.control.lg";
    if (raw == "metrics.field_pad") return "metrics.field.pad";
    if (raw == "metrics.field_pad_icon") return "metrics.field.pad_icon";
    if (raw == "metrics.inspector_row") return "metrics.inspector.row";
    if (raw == "metrics.inspector_stack_width") return "metrics.inspector.stack_width";
    if (raw == "metrics.inspector_gap") return "metrics.inspector.gap";
    if (raw == "font_scale") return "font.scale";
    return raw;
}

inline int sheetTokenIndex(const std::string& key) {
    if (key == "background") return CUI_TOKEN_BACKGROUND;
    if (key == "surface") return CUI_TOKEN_SURFACE;
    if (key == "surface_raised") return CUI_TOKEN_SURFACE_RAISED;
    if (key == "surface_muted") return CUI_TOKEN_SURFACE_MUTED;
    if (key == "foreground") return CUI_TOKEN_FOREGROUND;
    if (key == "text_secondary") return CUI_TOKEN_TEXT_SECONDARY;
    if (key == "text_muted") return CUI_TOKEN_TEXT_MUTED;
    if (key == "border") return CUI_TOKEN_BORDER;
    if (key == "border_subtle") return CUI_TOKEN_BORDER_SUBTLE;
    if (key == "border_strong") return CUI_TOKEN_BORDER_STRONG;
    if (key == "accent") return CUI_TOKEN_ACCENT;
    if (key == "accent_strong") return CUI_TOKEN_ACCENT_STRONG;
    if (key == "accent_subtle") return CUI_TOKEN_ACCENT_SUBTLE;
    if (key == "accent_foreground") return CUI_TOKEN_ACCENT_FOREGROUND;
    if (key == "success") return CUI_TOKEN_SUCCESS;
    if (key == "warning") return CUI_TOKEN_WARNING;
    if (key == "danger") return CUI_TOKEN_DANGER;
    if (key == "info") return CUI_TOKEN_INFO;
    char* end = nullptr;
    long n = std::strtol(key.c_str(), &end, 10);
    if (end && *end == '\0' && n > CUI_TOKEN_NONE && n < CUI_TOKEN_COUNT)
        return static_cast<int>(n);
    return CUI_TOKEN_NONE;
}
} // namespace detail

class ThemeSheet {
public:
    typedef std::map<std::string, std::string> Values;

    ThemeSheet() {}

    /* ---------- build / inspect ---------- */
    ThemeSheet& set(const std::string& key, const std::string& value) {
        values_[key] = value;
        return *this;
    }
    ThemeSheet& set(const std::string& key, float value) {
        return set(key, detail::sheetNum(value));
    }
    ThemeSheet& set(const std::string& key, int value) {
        return set(key, detail::sheetNum(static_cast<float>(value)));
    }
    bool has(const std::string& key) const { return values_.find(key) != values_.end(); }
    std::string get(const std::string& key, const std::string& fallback = std::string()) const {
        Values::const_iterator it = values_.find(key);
        return it == values_.end() ? fallback : it->second;
    }
    void erase(const std::string& key) { values_.erase(key); }
    void clear() { values_.clear(); }
    std::size_t size() const { return values_.size(); }
    const Values& values() const { return values_; }

    /* Snapshot the numeric/color knobs of a live theme. */
    static ThemeSheet capture(const ThemeStyle& style) {
        ThemeSheet out;
        const cui_theme* t = style.native();
        if (!t) return out;
        out.set("metrics.radius.control", t->radius_control);
        out.set("metrics.radius.panel", t->radius_panel);
        out.set("metrics.radius.surface", t->radius_surface);
        out.set("metrics.radius.dialog", t->radius_dialog);
        out.set("metrics.control.sm", t->control_sm);
        out.set("metrics.control.md", t->control_md);
        out.set("metrics.control.lg", t->control_lg);
        out.set("metrics.field.pad", t->field_pad);
        out.set("metrics.field.pad_icon", t->field_pad_icon);
        out.set("metrics.inspector.row", t->insp_row);
        out.set("metrics.inspector.stack_width", t->insp_stack_width);
        out.set("metrics.inspector.gap", t->insp_gap);
        out.set("text.xs", t->text_xs);
        out.set("text.sm", t->text_sm);
        out.set("text.body", t->text_body);
        out.set("text.lg", t->text_lg);
        for (int i = 0; i < 4; ++i)
            out.set("text.heading." + std::to_string(i), t->heading[i]);
        out.set("motion", t->motion);
        out.set("font.scale", t->font_scale);
        return out;
    }

    /* ---------- parse / serialize ---------- */
    bool parse(const std::string& input) {
        values_.clear();
        /* Accept INI lines and a flat JSON object on one line. */
        std::string text;
        for (std::size_t i = 0; i < input.size(); ++i) {
            char c = input[i];
            text += (c == '{' || c == '}' || c == ',') ? '\n' : c;
        }
        std::string section;
        std::size_t pos = 0;
        while (pos <= text.size()) {
            std::size_t nl = text.find('\n', pos);
            std::string line = text.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
            pos = nl == std::string::npos ? text.size() + 1 : nl + 1;
            line = detail::sheetTrim(line);
            if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '{' || line[0] == '}')
                continue;
            if (line[0] == '[' && line[line.size() - 1] == ']') {
                section = detail::sheetTrim(line.substr(1, line.size() - 2));
                continue;
            }
            if (!line.empty() && line[line.size() - 1] == ',') line.erase(line.size() - 1);
            std::size_t eq = line.find('=');
            if (eq == std::string::npos) eq = line.find(':');
            if (eq == std::string::npos) continue;
            std::string key = detail::sheetUnquote(line.substr(0, eq));
            std::string value = detail::sheetUnquote(line.substr(eq + 1));
            if (!section.empty() && key.find('.') == std::string::npos)
                key = section + "." + key;
            if (!key.empty()) values_[key] = value;
        }
        return !values_.empty();
    }

    std::string serialize() const {
        std::string out = "[theme]\n";
        for (Values::const_iterator it = values_.begin(); it != values_.end(); ++it)
            out += it->first + " = " + it->second + "\n";
        return out;
    }

    bool loadFile(const std::string& path) {
        std::ifstream in(path.c_str());
        if (!in) return false;
        std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        return parse(text);
    }

    bool saveFile(const std::string& path) const {
        std::ofstream out(path.c_str());
        if (!out) return false;
        out << serialize();
        return out.good();
    }

    /* ---------- apply ---------- */
    void apply(ThemeStyle& style) const {
        cui_theme* t = style.native();
        if (!t) return;
        for (Values::const_iterator it = values_.begin(); it != values_.end(); ++it) {
            const std::string key = detail::sheetCanonicalKey(it->first);
            const std::string& value = it->second;
            float f = 0.0f;
            bool numeric = detail::sheetFloat(value, f);
            if (numeric) {
                if (key == "metrics.radius.control") t->radius_control = f;
                else if (key == "metrics.radius.panel") t->radius_panel = f;
                else if (key == "metrics.radius.surface") t->radius_surface = f;
                else if (key == "metrics.radius.dialog") t->radius_dialog = f;
                else if (key == "metrics.control.sm") t->control_sm = f;
                else if (key == "metrics.control.md") t->control_md = f;
                else if (key == "metrics.control.lg") t->control_lg = f;
                else if (key == "metrics.field.pad") t->field_pad = f;
                else if (key == "metrics.field.pad_icon") t->field_pad_icon = f;
                else if (key == "metrics.inspector.row") t->insp_row = f;
                else if (key == "metrics.inspector.stack_width") t->insp_stack_width = f;
                else if (key == "metrics.inspector.gap") t->insp_gap = f;
                else if (key == "text.xs") t->text_xs = f;
                else if (key == "text.sm") t->text_sm = f;
                else if (key == "text.body") t->text_body = f;
                else if (key == "text.lg") t->text_lg = f;
                else if (key.size() > 13 && key.substr(0, 13) == "text.heading.") {
                    int i = std::atoi(key.c_str() + 13);
                    if (i >= 0 && i < 4) t->heading[i] = f;
                }
                else if (key == "motion") t->motion = f;
                else if (key == "font.scale") t->font_scale = f;
            }
            Color c;
            if (!detail::sheetColor(value, c)) continue;
            if (key == "tone.sky") t->tone_sky = c.native();
            else if (key == "tone.teal") t->tone_teal = c.native();
            else if (key == "tone.green") t->tone_green = c.native();
            else if (key == "tone.amber") t->tone_amber = c.native();
            else if (key == "tone.rose") t->tone_rose = c.native();
            else if (key == "tone.orchid") t->tone_orchid = c.native();
            else if (key == "tone.violet") t->tone_violet = c.native();
            else if (key.size() > 6 && key.substr(0, 6) == "color.") {
                int token = detail::sheetTokenIndex(key.substr(6));
                if (token > CUI_TOKEN_NONE && token < CUI_TOKEN_COUNT)
                    t->colors[token] = c.native();
            }
        }
    }

private:
    Values values_;
};

/* Convenience for app.onPreFrame([&](Frame& f){ applyThemeSheet(f, sheet); }); */
inline void applyThemeSheet(Frame& frame, const ThemeSheet& sheet) {
    ThemeStyle style = frame.theme();
    sheet.apply(style);
}

} // namespace cuiplus

#endif // CUIPLUS_THEME_SHEET_HPP
