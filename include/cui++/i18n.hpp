/*
 * CUI++ - lightweight internationalization: catalogs, plurals, locale format
 * -------------------------------------------------------------------------
 * Opt-in header, pure C++11, no ICU / no <locale> machinery. Included only
 * when you add #include <cui++/i18n.hpp>. Nothing changes in cui++.hpp.
 *
 *   #include <cui++/i18n.hpp>
 *   I18n i18n("zh_CN");
 *   i18n.add("zh_CN", "welcome", "欢迎, {0}");
 *   i18n.add("zh_CN", "item.one", "{n} 个项目");
 *   i18n.add("zh_CN", "item.other", "{n} 个项目");
 *   std::string s = i18n.trf("welcome", "Ada");
 *   app.setStrings(i18n.strings());
 *
 * Catalog format is INI-like (or a flat JSON object):
 *   [messages]
 *   welcome = Welcome, {0}
 *   item.one = {n} item
 *   item.other = {n} items
 * Locale fallback chain: zh_CN -> zh -> the registered fallback catalog.
 */
#ifndef CUIPLUS_I18N_HPP
#define CUIPLUS_I18N_HPP

#include "types.hpp"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace cuiplus {

/* ---------- plural categories (CLDR names) ---------- */
enum class PluralCategory { Zero, One, Two, Few, Many, Other };

inline const char* pluralName(PluralCategory c) {
    switch (c) {
    case PluralCategory::Zero:  return "zero";
    case PluralCategory::One:   return "one";
    case PluralCategory::Two:   return "two";
    case PluralCategory::Few:   return "few";
    case PluralCategory::Many:  return "many";
    default:                    return "other";
    }
}

namespace detail {
inline std::string i18nTrim(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

inline std::string i18nUnquote(std::string s) {
    s = i18nTrim(s);
    if (s.size() >= 2 && ((s[0] == '"' && s[s.size() - 1] == '"') ||
                          (s[0] == '\'' && s[s.size() - 1] == '\'')))
        s = s.substr(1, s.size() - 2);
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            ++i;
            out += s[i] == 'n' ? '\n' : (s[i] == 't' ? '\t' : s[i]);
        } else out += s[i];
    }
    return out;
}

inline std::string i18nLower(std::string s) {
    for (std::size_t i = 0; i < s.size(); ++i)
        s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
    return s;
}

inline bool inRange(long n, long lo, long hi) { return n >= lo && n <= hi; }
} // namespace detail

/* Locale descriptor. Parses "zh_CN", "pt-BR", "en" into language/country.
 * The formatting knobs are deliberately plain fields so applications can
 * override them without pushing a full CLDR database into the binary. */
struct Locale {
    std::string name;
    std::string language;
    std::string country;
    bool rtl;
    char decimalPoint;
    char thousandsSep;
    std::string datePattern;   // yyyy-MM-dd | MMM d, yyyy | dd/MM/yyyy

    Locale()
        : name("en_US"), language("en"), country("US"), rtl(false),
          decimalPoint('.'), thousandsSep(','), datePattern("yyyy-MM-dd") {}

    static Locale parse(const std::string& raw) {
        Locale out;
        out.name = detail::i18nTrim(raw);
        std::size_t sep = out.name.find_first_of("_-");
        if (sep == std::string::npos) {
            out.language = detail::i18nLower(out.name);
        } else {
            out.language = detail::i18nLower(out.name.substr(0, sep));
            out.country = out.name.substr(sep + 1);
            for (std::size_t i = 0; i < out.country.size(); ++i)
                out.country[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(out.country[i])));
        }
        out.rtl = (out.language == "ar" || out.language == "he" ||
                   out.language == "fa" || out.language == "ur" ||
                   out.language == "ps" || out.language == "yi");
        if (out.language == "de" || out.language == "fr" || out.language == "es" ||
            out.language == "it" || out.language == "nl" || out.language == "pt" ||
            out.language == "ru" || out.language == "uk" || out.language == "pl") {
            out.decimalPoint = ',';
            out.thousandsSep = '.';
        }
        if (out.language == "en" && out.country == "GB") out.datePattern = "dd/MM/yyyy";
        else if (out.language == "en")                  out.datePattern = "MMM d, yyyy";
        else if (out.language == "de" || out.language == "fr" ||
                 out.language == "es" || out.language == "it" ||
                 out.language == "pt" || out.language == "ru" ||
                 out.language == "uk" || out.language == "pl") out.datePattern = "dd/MM/yyyy";
        else if (out.language == "ja" || out.language == "ko" ||
                 out.language == "zh")                   out.datePattern = "yyyy-MM-dd";
        return out;
    }
};

/* Plural selection for the languages most likely to be used with CUI++.
 * Unknown languages fall back to the simple 1 / other rule. */
inline PluralCategory pluralOf(const std::string& locale, long n) {
    const std::string lang = detail::i18nLower(Locale::parse(locale).language);
    long n10 = n % 10;
    if (n10 < 0) n10 = -n10;
    long n100 = n % 100;
    if (n100 < 0) n100 = -n100;

    if (lang == "zh" || lang == "ja" || lang == "ko" || lang == "th" ||
        lang == "vi" || lang == "id" || lang == "ms" || lang == "lo" ||
        lang == "my" || lang == "km" || lang == "tr" || lang == "ka")
        return PluralCategory::Other;

    if (lang == "ar") {
        if (n == 0) return PluralCategory::Zero;
        if (n == 1) return PluralCategory::One;
        if (n == 2) return PluralCategory::Two;
        if (detail::inRange(n100, 3, 10))   return PluralCategory::Few;
        if (detail::inRange(n100, 11, 99))  return PluralCategory::Many;
        return PluralCategory::Other;
    }
    if (lang == "ru" || lang == "uk" || lang == "be" || lang == "sr" ||
        lang == "hr" || lang == "bs") {
        if (n10 == 1 && n100 != 11) return PluralCategory::One;
        if (detail::inRange(n10, 2, 4) && !detail::inRange(n100, 12, 14))
            return PluralCategory::Few;
        return PluralCategory::Many;
    }
    if (lang == "pl") {
        if (n == 1) return PluralCategory::One;
        if (detail::inRange(n10, 2, 4) && !detail::inRange(n100, 12, 14))
            return PluralCategory::Few;
        return PluralCategory::Many;
    }
    if (lang == "cs" || lang == "sk") {
        if (n == 1) return PluralCategory::One;
        if (detail::inRange(n10, 2, 4) && !detail::inRange(n100, 12, 14))
            return PluralCategory::Few;
        return PluralCategory::Other;
    }
    if (lang == "ro" || lang == "mo") {
        if (n == 1) return PluralCategory::One;
        if (n == 0 || detail::inRange(n100, 1, 19)) return PluralCategory::Few;
        return PluralCategory::Other;
    }
    if (lang == "fr") return (n == 0 || n == 1) ? PluralCategory::One : PluralCategory::Other;
    return n == 1 ? PluralCategory::One : PluralCategory::Other;
}

/* ---------- catalog ---------- */
class Catalog {
public:
    typedef std::map<std::string, std::string> Entries;

    Catalog& set(const std::string& key, const std::string& value) {
        if (!key.empty()) entries_[key] = value;
        return *this;
    }
    Catalog& setPlural(const std::string& key, PluralCategory cat, const std::string& value) {
        return set(key + "." + pluralName(cat), value);
    }
    bool has(const std::string& key) const { return entries_.find(key) != entries_.end(); }
    std::string get(const std::string& key, const std::string& fallback = std::string()) const {
        Entries::const_iterator it = entries_.find(key);
        return it == entries_.end() ? fallback : it->second;
    }
    bool get(const std::string& key, std::string* out) const {
        Entries::const_iterator it = entries_.find(key);
        if (it == entries_.end()) return false;
        if (out) *out = it->second;
        return true;
    }
    void erase(const std::string& key) { entries_.erase(key); }
    void clear() { entries_.clear(); }
    std::size_t size() const { return entries_.size(); }
    const Entries& entries() const { return entries_; }

    /* INI lines (with optional [section] prefix) or a flat JSON object. */
    bool parse(const std::string& input) {
        entries_.clear();
        /* Only a real JSON object gets its separators normalized. INI values
         * may legitimately contain {0} placeholders and commas. */
        bool json = false;
        for (std::size_t i = 0; i < input.size(); ++i) {
            if (std::isspace(static_cast<unsigned char>(input[i]))) continue;
            json = input[i] == '{';
            break;
        }
        std::string text;
        bool quoted = false;
        for (std::size_t i = 0; i < input.size(); ++i) {
            char c = input[i];
            if (c == '"' && (i == 0 || input[i - 1] != '\\')) quoted = !quoted;
            text += (json && !quoted && (c == '{' || c == '}' || c == ',')) ? '\n' : c;
        }
        std::string section;
        std::size_t pos = 0;
        while (pos <= text.size()) {
            std::size_t nl = text.find('\n', pos);
            std::string line = text.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
            pos = nl == std::string::npos ? text.size() + 1 : nl + 1;
            line = detail::i18nTrim(line);
            if (line.empty() || line[0] == '#' || line[0] == ';' ||
                line[0] == '{' || line[0] == '}') continue;
            if (line[0] == '[' && line[line.size() - 1] == ']') {
                section = detail::i18nTrim(line.substr(1, line.size() - 2));
                if (section == "messages" || section == "strings") section.clear();
                continue;
            }
            std::size_t eq = line.find('=');
            if (eq == std::string::npos) eq = line.find(':');
            if (eq == std::string::npos) continue;
            std::string key = detail::i18nUnquote(line.substr(0, eq));
            std::string value = detail::i18nUnquote(line.substr(eq + 1));
            if (!section.empty() && key.find('.') == std::string::npos)
                key = section + "." + key;
            if (!key.empty()) entries_[key] = value;
        }
        return !entries_.empty();
    }

    std::string serialize() const {
        std::string out = "[messages]\n";
        for (Entries::const_iterator it = entries_.begin(); it != entries_.end(); ++it)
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

private:
    Entries entries_;
};

/* ---------- I18n service ---------- */
class I18n {
public:
    typedef std::function<void(const Locale&)> DirectionCallback;

    explicit I18n(const std::string& localeName = "en_US")
        : locale_(Locale::parse(localeName)), strings_() {
        syncStrings();
    }

    I18n& setLocale(const std::string& name) {
        Locale next = Locale::parse(name);
        bool directionChanged = next.rtl != locale_.rtl;
        locale_ = next;
        syncStrings();
        if (directionChanged && directionCallback_) directionCallback_(locale_);
        return *this;
    }
    const Locale& locale() const { return locale_; }
    bool isRtl() const { return locale_.rtl; }
    I18n& onDirectionChanged(DirectionCallback cb) { directionCallback_ = std::move(cb); return *this; }

    /* RTL hooks: apply these to alignment/text direction at layout time. */
    Align mirror(Align a) const {
        if (a == Align::Start) return Align::End;
        if (a == Align::End)   return Align::Start;
        return a;
    }
    Justify mirror(Justify j) const {
        if (j == Justify::Start) return Justify::End;
        if (j == Justify::End)   return Justify::Start;
        return j;
    }
    TextAlign mirror(TextAlign a) const {
        if (a == TextAlign::Start)  return TextAlign::End;
        if (a == TextAlign::End)    return TextAlign::Start;
        if (a == TextAlign::Left)   return TextAlign::Right;
        if (a == TextAlign::Right)  return TextAlign::Left;
        return a;
    }
    TextDirection textDirection() const {
        return locale_.rtl ? TextDirection::Rtl : TextDirection::Ltr;
    }

    Catalog& catalog(const std::string& localeName) { return catalogs_[localeName]; }
    const Catalog* catalogFor(const std::string& localeName) const {
        std::map<std::string, Catalog>::const_iterator it = catalogs_.find(localeName);
        return it == catalogs_.end() ? nullptr : &it->second;
    }
    I18n& setFallback(const Catalog& c) { fallback_ = c; syncStrings(); return *this; }
    I18n& add(const std::string& localeName, const std::string& key, const std::string& value) {
        catalogs_[localeName].set(key, value);
        if (localeName == locale_.name) syncStrings();
        return *this;
    }
    I18n& load(const std::string& localeName, const std::string& path) {
        if (!catalogs_[localeName].loadFile(path)) return *this;
        if (localeName == locale_.name) syncStrings();
        return *this;
    }

    /* Exact translation, with zh_CN -> zh -> fallback chain. */
    std::string tr(const std::string& key) const {
        std::string value;
        if (lookup(locale_.name, key, value)) return value;
        if (lookup(locale_.language, key, value)) return value;
        if (fallback_.get(key, &value)) return value;
        return key;
    }

    /* Plural translation. Looks for key.<category>, then key.other, then key,
     * and substitutes {n} / %n with a locale-formatted number. */
    std::string trn(const std::string& key, long n) const {
        std::string value;
        std::string cat = pluralName(pluralOf(locale_.name, n));
        if (!lookup(locale_.name, key + "." + cat, value) &&
            !lookup(locale_.name, key + ".other", value) &&
            !lookup(locale_.language, key + "." + cat, value) &&
            !lookup(locale_.language, key + ".other", value)) {
            if (fallback_.get(key + "." + cat, &value) ||
                fallback_.get(key + ".other", &value) ||
                fallback_.get(key, &value)) {
                /* found in fallback */
            } else value = tr(key);
        }
        std::vector<std::string> args;
        args.push_back(formatNumber(static_cast<double>(n), 0));
        return format(value, args);
    }

    /* Replace {0}, {1}, ... with args. */
    static std::string format(const std::string& fmt, const std::vector<std::string>& args) {
        std::string out;
        for (std::size_t i = 0; i < fmt.size(); ++i) {
            if (fmt[i] == '{' && i + 2 < fmt.size() &&
                std::isdigit(static_cast<unsigned char>(fmt[i + 1])) && fmt[i + 2] == '}') {
                std::size_t idx = static_cast<std::size_t>(fmt[i + 1] - '0');
                out += idx < args.size() ? args[idx] : std::string();
                i += 2;
            } else if ((fmt[i] == '%' || fmt[i] == '{') && i + 1 < fmt.size() &&
                       (fmt[i + 1] == 'n' || fmt[i + 1] == 'N') &&
                       (fmt[i] == '%' || (i + 2 < fmt.size() && fmt[i + 2] == '}'))) {
                out += args.empty() ? std::string() : args[0];
                i += (fmt[i] == '%') ? 1 : 2;
            } else out += fmt[i];
        }
        return out;
    }

    template <class... Args>
    std::string trf(const std::string& key, Args... args) const {
        std::vector<std::string> values;
        collect(values, args...);
        return format(tr(key), values);
    }

    /* Locale-aware number formatting without <locale>: predictable and small. */
    std::string formatNumber(double value, int decimals = 2) const {
        char buf[64];
        std::snprintf(buf, sizeof buf, "%.*f", decimals, value);
        std::string s(buf);
        std::size_t dot = s.find('.');
        std::string whole = dot == std::string::npos ? s : s.substr(0, dot);
        std::string frac = dot == std::string::npos ? std::string() : s.substr(dot);
        bool neg = !whole.empty() && whole[0] == '-';
        if (neg) whole.erase(whole.begin());
        std::string grouped;
        for (std::size_t i = 0; i < whole.size(); ++i) {
            if (i && (whole.size() - i) % 3 == 0) grouped += locale_.thousandsSep;
            grouped += whole[i];
        }
        if (neg) grouped.insert(grouped.begin(), '-');
        if (frac.size() > 1 && locale_.decimalPoint != '.') frac[0] = locale_.decimalPoint;
        return grouped + frac;
    }

    /* Locale-aware date. Months/days come from the catalog keys month.1..12
     * and weekday.1..7 when present; the strings are also fed to the CUI
     * date picker through strings(). */
    std::string formatDate(int year, int month, int day) const {
        char buf[32];
        std::string y = std::to_string(year);
        std::string yy = y.size() >= 2 ? y.substr(y.size() - 2) : y;
        std::snprintf(buf, sizeof buf, "%02d", month); std::string mm(buf);
        std::snprintf(buf, sizeof buf, "%02d", day);   std::string dd(buf);
        std::snprintf(buf, sizeof buf, "%d", day);     std::string d(buf);
        std::string mmm = monthName(month, false);
        std::string mmmm = monthName(month, true);

        std::string out;
        const std::string& p = locale_.datePattern;
        for (std::size_t i = 0; i < p.size();) {
            if (p.compare(i, 4, "yyyy") == 0) { out += y; i += 4; }
            else if (p.compare(i, 2, "yy") == 0) { out += yy; i += 2; }
            else if (p.compare(i, 4, "MMMM") == 0) { out += mmmm; i += 4; }
            else if (p.compare(i, 3, "MMM") == 0) { out += mmm; i += 3; }
            else if (p.compare(i, 2, "MM") == 0) { out += mm; i += 2; }
            else if (p[i] == 'M') { out += std::to_string(month); ++i; }
            else if (p.compare(i, 2, "dd") == 0) { out += dd; i += 2; }
            else if (p[i] == 'd') { out += d; ++i; }
            else out += p[i++];
        }
        return out;
    }

    /* Ready to hand to App::setStrings(). */
    const Strings& strings() const { return strings_; }

private:
    bool lookup(const std::string& localeName, const std::string& key, std::string& out) const {
        const Catalog* c = catalogFor(localeName);
        if (!c) return false;
        std::string value = c->get(key);
        if (value.empty() && !c->has(key)) return false;
        out = value;
        return true;
    }
    void collect(std::vector<std::string>&) const {}
    template <class T, class... Rest>
    void collect(std::vector<std::string>& out, T first, Rest... rest) const {
        out.push_back(toString(first));
        collect(out, rest...);
    }
    static std::string toString(const std::string& s) { return s; }
    static std::string toString(const char* s) { return s ? std::string(s) : std::string(); }
    template <class T> static std::string toString(T v) { return std::to_string(v); }

    std::string monthName(int month, bool full) const {
        if (month < 1 || month > 12) return std::string();
        char key[24];
        std::snprintf(key, sizeof key, "month.%d.%s", month, full ? "long" : "short");
        std::string value;
        if (lookup(locale_.name, key, value) || lookup(locale_.language, key, value))
            return value;
        std::string numeric;
        std::snprintf(key, sizeof key, "month.%d", month);
        if (lookup(locale_.name, key, numeric) || lookup(locale_.language, key, numeric))
            return numeric;
        char buf[8];
        std::snprintf(buf, sizeof buf, "%02d", month);
        return std::string(buf);
    }
    void syncStrings() {
        std::vector<std::string> months(12), shortMonths(12);
        std::vector<std::string> weekdays(7), shortDays(7), minDays(7);
        char key[32];
        for (int i = 1; i <= 12; ++i) {
            std::snprintf(key, sizeof key, "month.%d", i);
            months[i - 1] = tr(key);
            std::snprintf(key, sizeof key, "month.%d.short", i);
            shortMonths[i - 1] = tr(key);
        }
        for (int i = 1; i <= 7; ++i) {
            std::snprintf(key, sizeof key, "weekday.%d", i);
            weekdays[i - 1] = tr(key);
            std::snprintf(key, sizeof key, "weekday.%d.short", i);
            shortDays[i - 1] = tr(key);
            std::snprintf(key, sizeof key, "weekday.%d.min", i);
            minDays[i - 1] = tr(key);
        }
        /* Do not overwrite names with the raw key; keep CUI's defaults. */
        for (int i = 0; i < 12; ++i)
            if (months[i] == std::string("month.") + std::to_string(i + 1)) months[i].clear();
        for (int i = 0; i < 12; ++i)
            if (shortMonths[i] == std::string("month.") + std::to_string(i + 1) + ".short") shortMonths[i].clear();
        for (int i = 0; i < 7; ++i) {
            if (weekdays[i] == std::string("weekday.") + std::to_string(i + 1)) weekdays[i].clear();
            if (shortDays[i] == std::string("weekday.") + std::to_string(i + 1) + ".short") shortDays[i].clear();
            if (minDays[i] == std::string("weekday.") + std::to_string(i + 1) + ".min") minDays[i].clear();
        }
        strings_.months(months).monthsShort(shortMonths)
                .weekdays(weekdays).weekdaysShort(shortDays).weekdaysMin(minDays);
        std::string today = tr("today");
        if (today != "today") strings_.today(today);
    }

    Locale locale_;
    Catalog fallback_;
    std::map<std::string, Catalog> catalogs_;
    Strings strings_;
    DirectionCallback directionCallback_;
};

} // namespace cuiplus

#endif // CUIPLUS_I18N_HPP
