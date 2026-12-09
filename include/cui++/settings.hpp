/*
 * CUI++ - scoped application settings with INI / JSON persistence
 * ---------------------------------------------------------------
 * Opt-in header, pure C++11, zero dependencies. Keys are hierarchical
 * ("window.main.x") and can be reached through scoped views. A schema version
 * plus migration hooks let an application rename keys and upgrade stored
 * settings without pulling in a configuration framework.
 *
 *   #include <cui++/settings.hpp>
 *   Settings s;
 *   s.set("window.main.width", 960);
 *   s.scope("window.main").set("height", 640);
 *   s.saveFile("settings.json");     // format inferred from the extension
 *
 *   s.migrate(2, [](Settings& cfg) {
 *       cfg.migrateKey("window.width", "window.main.width");
 *   });
 */
#ifndef CUIPLUS_SETTINGS_HPP
#define CUIPLUS_SETTINGS_HPP

#include <algorithm>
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

class Settings;

/* Lightweight scoped view over a Settings object. Copies are cheap and keep
 * referring to the same backing store. */
class SettingsScope {
public:
    bool has(const std::string& key) const;
    std::string get(const std::string& key, const std::string& fallback = std::string()) const;
    int getInt(const std::string& key, int fallback = 0) const;
    float getFloat(const std::string& key, float fallback = 0.0f) const;
    bool getBool(const std::string& key, bool fallback = false) const;

    SettingsScope& set(const std::string& key, const std::string& value);
    SettingsScope& set(const std::string& key, const char* value);
    SettingsScope& set(const std::string& key, int value);
    SettingsScope& set(const std::string& key, float value);
    SettingsScope& set(const std::string& key, bool value);
    void erase(const std::string& key);

    SettingsScope scope(const std::string& name) const;
    Settings& owner() const { return *settings_; }
    const std::string& prefix() const { return prefix_; }

private:
    friend class Settings;
    SettingsScope(Settings* settings, const std::string& prefix)
        : settings_(settings), prefix_(prefix) {}
    std::string fullKey(const std::string& key) const;

    Settings* settings_;
    std::string prefix_;
};

namespace detail {
inline std::string settingsTrim(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

inline std::string settingsUnquote(std::string s) {
    s = settingsTrim(s);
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

inline std::string settingsQuote(const std::string& s) {
    std::string out = "\"";
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' || s[i] == '"') out += '\\';
        out += s[i] == '\n' ? 'n' : s[i];
    }
    out += '"';
    return out;
}

inline std::string settingsNumber(float v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.7g", v);
    return std::string(buf);
}

inline bool settingsBool(const std::string& s, bool fallback) {
    std::string v = settingsTrim(s);
    for (std::size_t i = 0; i < v.size(); ++i)
        v[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(v[i])));
    if (v == "true" || v == "yes" || v == "on" || v == "1") return true;
    if (v == "false" || v == "no" || v == "off" || v == "0") return false;
    return fallback;
}
} // namespace detail

class Settings {
public:
    typedef std::map<std::string, std::string> Values;
    typedef std::function<void(Settings&)> MigrationFn;

    enum class Format { Auto, Ini, Json };

    Settings() : version_(0) {}

    /* ---------- flat, dot-separated keys ---------- */
    bool has(const std::string& key) const { return values_.find(key) != values_.end(); }
    std::string get(const std::string& key, const std::string& fallback = std::string()) const {
        Values::const_iterator it = values_.find(key);
        return it == values_.end() ? fallback : it->second;
    }
    int getInt(const std::string& key, int fallback = 0) const {
        Values::const_iterator it = values_.find(key);
        if (it == values_.end()) return fallback;
        char* end = nullptr;
        long v = std::strtol(it->second.c_str(), &end, 10);
        return (end && *end == '\0') ? static_cast<int>(v) : fallback;
    }
    float getFloat(const std::string& key, float fallback = 0.0f) const {
        Values::const_iterator it = values_.find(key);
        if (it == values_.end()) return fallback;
        char* end = nullptr;
        float v = std::strtof(it->second.c_str(), &end);
        return (end && *end == '\0') ? v : fallback;
    }
    bool getBool(const std::string& key, bool fallback = false) const {
        Values::const_iterator it = values_.find(key);
        return it == values_.end() ? fallback : detail::settingsBool(it->second, fallback);
    }

    Settings& set(const std::string& key, const std::string& value) {
        if (!key.empty()) values_[key] = value;
        return *this;
    }
    Settings& set(const std::string& key, const char* value) {
        return set(key, std::string(value ? value : ""));
    }
    Settings& set(const std::string& key, int value) {
        return set(key, std::to_string(value));
    }
    Settings& set(const std::string& key, float value) {
        return set(key, detail::settingsNumber(value));
    }
    Settings& set(const std::string& key, bool value) {
        return set(key, std::string(value ? "true" : "false"));
    }
    void erase(const std::string& key) { values_.erase(key); }
    void clear() { values_.clear(); version_ = 0; }
    std::size_t size() const { return values_.size(); }
    bool empty() const { return values_.empty(); }
    const Values& values() const { return values_; }

    /* Scoped access: s.scope("window.main").getInt("width", 800) */
    SettingsScope scope(const std::string& name) { return SettingsScope(this, name); }
    const SettingsScope scope(const std::string& name) const {
        return SettingsScope(const_cast<Settings*>(this), name);
    }

    /* ---------- schema version and migration ---------- */
    int version() const { return version_; }
    Settings& setVersion(int v) { version_ = v; return *this; }

    /* Runs fn once when the stored version is below target, then bumps it.
     * Returns true when the migration was applied. */
    bool migrate(int target, MigrationFn fn) {
        if (version_ >= target) return false;
        if (fn) fn(*this);
        version_ = target;
        return true;
    }
    /* Move a value to a new key, preserving the old value as fallback. */
    bool migrateKey(const std::string& oldKey, const std::string& newKey) {
        Values::iterator it = values_.find(oldKey);
        if (it == values_.end()) return false;
        if (!has(newKey)) values_[newKey] = it->second;
        values_.erase(it);
        return true;
    }

    /* ---------- parse / serialize ---------- */
    bool parse(const std::string& text, Format format = Format::Auto) {
        values_.clear();
        if (format == Format::Auto)
            format = text.find_first_of("{") == std::string::npos ? Format::Ini : Format::Json;

        std::string normalized;
        for (std::size_t i = 0; i < text.size(); ++i) {
            char c = text[i];
            normalized += (format == Format::Json && (c == '{' || c == '}' || c == ','))
                        ? '\n' : c;
        }
        std::string section;
        std::size_t pos = 0;
        while (pos <= normalized.size()) {
            std::size_t nl = normalized.find('\n', pos);
            std::string line = normalized.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
            pos = nl == std::string::npos ? normalized.size() + 1 : nl + 1;
            line = detail::settingsTrim(line);
            if (line.empty() || line[0] == '#' || line[0] == ';' ||
                line[0] == '{' || line[0] == '}') continue;
            if (line[0] == '[' && line[line.size() - 1] == ']') {
                section = detail::settingsTrim(line.substr(1, line.size() - 2));
                if (section == "meta" || section == "settings") section.clear();
                continue;
            }
            std::size_t eq = line.find('=');
            if (eq == std::string::npos) eq = line.find(':');
            if (eq == std::string::npos) continue;
            std::string key = detail::settingsUnquote(line.substr(0, eq));
            std::string value = detail::settingsUnquote(line.substr(eq + 1));
            if (key == "__version__") {
                int v = std::atoi(value.c_str());
                if (v > 0) version_ = v;
                continue;
            }
            if (!section.empty() && key.find('.') == std::string::npos)
                key = section + "." + key;
            if (!key.empty()) values_[key] = value;
        }
        return !values_.empty() || version_ > 0;
    }

    std::string serialize(Format format = Format::Ini) const {
        std::string out;
        if (format == Format::Json) {
            out += "{\n  \"__version__\": " + std::to_string(version_);
            for (Values::const_iterator it = values_.begin(); it != values_.end(); ++it)
                out += ",\n  " + detail::settingsQuote(it->first) + ": " +
                       detail::settingsQuote(it->second);
            out += "\n}\n";
        } else {
            out += "[settings]\n__version__ = " + std::to_string(version_) + "\n";
            for (Values::const_iterator it = values_.begin(); it != values_.end(); ++it)
                out += it->first + " = " + it->second + "\n";
        }
        return out;
    }

    static Format formatFromPath(const std::string& path) {
        std::string lower = detail::settingsTrim(path);
        std::transform(lower.begin(), lower.end(), lower.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return lower.size() >= 5 && lower.substr(lower.size() - 5) == ".json"
             ? Format::Json : Format::Ini;
    }

    bool loadFile(const std::string& path, Format format = Format::Auto) {
        std::ifstream in(path.c_str());
        if (!in) return false;
        std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        return parse(text, format == Format::Auto ? formatFromPath(path) : format);
    }
    bool saveFile(const std::string& path, Format format = Format::Auto) const {
        std::ofstream out(path.c_str());
        if (!out) return false;
        out << serialize(format == Format::Auto ? formatFromPath(path) : format);
        return out.good();
    }

private:
    Values values_;
    int version_;
};

/* ---------- SettingsScope implementation ---------- */
inline std::string SettingsScope::fullKey(const std::string& key) const {
    if (prefix_.empty()) return key;
    if (key.empty()) return prefix_;
    return prefix_ + "." + key;
}
inline bool SettingsScope::has(const std::string& key) const { return settings_->has(fullKey(key)); }
inline std::string SettingsScope::get(const std::string& key, const std::string& fallback) const {
    return settings_->get(fullKey(key), fallback);
}
inline int SettingsScope::getInt(const std::string& key, int fallback) const {
    return settings_->getInt(fullKey(key), fallback);
}
inline float SettingsScope::getFloat(const std::string& key, float fallback) const {
    return settings_->getFloat(fullKey(key), fallback);
}
inline bool SettingsScope::getBool(const std::string& key, bool fallback) const {
    return settings_->getBool(fullKey(key), fallback);
}
inline SettingsScope& SettingsScope::set(const std::string& key, const std::string& value) {
    settings_->set(fullKey(key), value);
    return *this;
}
inline SettingsScope& SettingsScope::set(const std::string& key, const char* value) {
    settings_->set(fullKey(key), value);
    return *this;
}
inline SettingsScope& SettingsScope::set(const std::string& key, int value) {
    settings_->set(fullKey(key), value);
    return *this;
}
inline SettingsScope& SettingsScope::set(const std::string& key, float value) {
    settings_->set(fullKey(key), value);
    return *this;
}
inline SettingsScope& SettingsScope::set(const std::string& key, bool value) {
    settings_->set(fullKey(key), value);
    return *this;
}
inline void SettingsScope::erase(const std::string& key) { settings_->erase(fullKey(key)); }
inline SettingsScope SettingsScope::scope(const std::string& name) const {
    return SettingsScope(settings_, fullKey(name));
}

} // namespace cuiplus

#endif // CUIPLUS_SETTINGS_HPP
