/* P2 framework services: i18n, settings persistence, undo/redo. */
#include <cui++/cui++.hpp>
#include <cui++/i18n.hpp>
#include <cui++/settings.hpp>
#include <cui++/undo.hpp>

#include <cstdio>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL line %d: %s\n", __LINE__, #cond); ++failures; } } while (0)

int main() {
    /* 1. Locale + plurals + catalog + formatting. */
    {
        cuiplus::Locale zh = cuiplus::Locale::parse("zh_CN");
        CHECK(zh.language == "zh" && zh.country == "CN");
        CHECK(!zh.rtl);
        cuiplus::Locale ar = cuiplus::Locale::parse("ar-SA");
        CHECK(ar.language == "ar" && ar.country == "SA" && ar.rtl);

        CHECK(cuiplus::pluralOf("en_US", 1) == cuiplus::PluralCategory::One);
        CHECK(cuiplus::pluralOf("en_US", 2) == cuiplus::PluralCategory::Other);
        CHECK(cuiplus::pluralOf("zh_CN", 2) == cuiplus::PluralCategory::Other);
        CHECK(cuiplus::pluralOf("ru_RU", 3) == cuiplus::PluralCategory::Few);
        CHECK(cuiplus::pluralOf("ru_RU", 11) == cuiplus::PluralCategory::Many);
        CHECK(cuiplus::pluralOf("ar_SA", 0) == cuiplus::PluralCategory::Zero);
        CHECK(cuiplus::pluralOf("ar_SA", 2) == cuiplus::PluralCategory::Two);

        cuiplus::Catalog catalog;
        CHECK(catalog.parse("[messages]\nwelcome = Welcome, {0}\nitem.one = {n} item\nitem.other = {n} items\n"));
        CHECK(catalog.size() == 3);
        CHECK(catalog.get("welcome") == "Welcome, {0}");
        const std::string text = catalog.serialize();
        cuiplus::Catalog copy;
        CHECK(copy.parse(text));
        CHECK(copy.size() == 3);

        cuiplus::I18n i18n("en_US");
        i18n.setFallback(catalog);
        CHECK(i18n.tr("welcome") == "Welcome, {0}");
        CHECK(i18n.trf("welcome", "Ada") == "Welcome, Ada");
        CHECK(i18n.trn("item", 1) == "1 item");
        CHECK(i18n.trn("item", 5) == "5 items");
        CHECK(i18n.formatNumber(1234567.5, 1) == "1,234,567.5");

        i18n.add("zh_CN", "welcome", "欢迎, {0}");
        i18n.add("zh_CN", "month.12", "十二月");
        i18n.add("zh_CN", "month.12.short", "12月");
        i18n.setLocale("zh_CN");
        CHECK(i18n.tr("welcome") == "欢迎, {0}");
        CHECK(i18n.trf("welcome", "小明") == "欢迎, 小明");
        CHECK(i18n.formatDate(2026, 12, 9) == "2026-12-09");
        CHECK(i18n.strings().month(11) == "十二月");  // Strings is 0-based
        CHECK(i18n.strings().native().month_short[11] &&
              std::string(i18n.strings().native().month_short[11]) == "12月");

        int directionChanges = 0;
        i18n.onDirectionChanged([&](const cuiplus::Locale&) { ++directionChanges; });
        i18n.setLocale("ar_SA");
        CHECK(i18n.isRtl());
        CHECK(i18n.textDirection() == cuiplus::TextDirection::Rtl);
        CHECK(i18n.mirror(cuiplus::Align::Start) == cuiplus::Align::End);
        CHECK(i18n.mirror(cuiplus::TextAlign::Left) == cuiplus::TextAlign::Right);
        CHECK(directionChanges == 1);
        i18n.setLocale("en_US");
        CHECK(directionChanges == 2);
    }

    /* 2. Settings: scopes, typed accessors, serialization, migration. */
    {
        cuiplus::Settings s;
        s.set("window.main.width", 960)
         .set("window.main.visible", true)
         .set("window.main.title", std::string("Main"));
        s.scope("window.main").set("height", 640);
        CHECK(s.getInt("window.main.width") == 960);
        CHECK(s.scope("window.main").getInt("height") == 640);
        CHECK(s.getBool("window.main.visible"));
        CHECK(s.get("window.main.title") == "Main");
        CHECK(s.scope("window.main").scope("x").get("missing", std::string("fallback")) == "fallback");

        const std::string json = s.serialize(cuiplus::Settings::Format::Json);
        cuiplus::Settings restored;
        CHECK(restored.parse(json, cuiplus::Settings::Format::Json));
        CHECK(restored.getInt("window.main.width") == 960);
        CHECK(restored.get("window.main.title") == "Main");
        const std::string ini = s.serialize(cuiplus::Settings::Format::Ini);
        cuiplus::Settings iniCopy;
        CHECK(iniCopy.parse(ini, cuiplus::Settings::Format::Ini));
        CHECK(iniCopy.getInt("window.main.height") == 640);
        CHECK(cuiplus::Settings::formatFromPath("a.json") == cuiplus::Settings::Format::Json);
        CHECK(cuiplus::Settings::formatFromPath("a.ini") == cuiplus::Settings::Format::Ini);

        restored.setVersion(1);
        CHECK(restored.migrate(2, [&](cuiplus::Settings& cfg) {
            CHECK(cfg.migrateKey("window.main.width", "window.width"));
        }));
        CHECK(restored.version() == 2);
        CHECK(restored.getInt("window.width") == 960);
        CHECK(!restored.has("window.main.width"));
        CHECK(!restored.migrate(2, [](cuiplus::Settings&) {}));
    }

    /* 3. Undo stack: tracking, merge, explicit commands, transactions. */
    {
        cuiplus::Property<std::string> text("A");
        cuiplus::Property<int> count(1);
        cuiplus::UndoStack history;
        int changes = 0;
        history.onChanged([&](cuiplus::UndoStack&) { ++changes; });
        cuiplus::Connection connection = history.track(text, "text");
        cuiplus::Connection countConnection = history.track(count, "count");
        (void)countConnection;

        text.set("B");
        text.set("C");
        CHECK(history.undoCount() == 1);   // consecutive edits merged
        CHECK(changes == 1);   // merge does not grow history
        CHECK(history.undoLabel() == "text");
        CHECK(history.undo());
        CHECK(text.get() == "A");
        CHECK(history.canRedo());
        CHECK(history.redo());
        CHECK(text.get() == "C");

        history.execute(new cuiplus::PropertyCommand<int>(count, 5, "count"));
        CHECK(count.get() == 5);
        CHECK(history.undoCount() == 2);
        CHECK(history.undo());
        CHECK(count.get() == 1);

        history.beginTransaction("bulk");
        text.set("D");
        count.set(9);
        history.endTransaction();
        CHECK(history.undoCount() == 2);   // two edits -> one composite
        CHECK(history.undoLabel() == "bulk");
        CHECK(history.undo());
        CHECK(text.get() == "C" && count.get() == 1);

        history.setLimit(1);
        CHECK(history.undoCount() <= 1);
        connection.disconnect();
        const std::size_t before = history.undoCount();
        text.set("E");
        CHECK(history.undoCount() == before);

        history.clear();
        CHECK(!history.canUndo() && !history.canRedo());
    }

    /* 4. FormUndo tracks FormModel fields by name. */
    {
        cuiplus::Property<std::string> name("Ada");
        cuiplus::Property<int> age(30);
        cuiplus::FormModel form;
        form.add("name", name);
        form.add("age", age);

        cuiplus::UndoStack history;
        cuiplus::FormUndo formUndo(history);
        formUndo.field<std::string>(form, "name").field<int>(form, "age");
        CHECK(formUndo.trackedCount() == 2);

        name.set("Bob");
        age.set(31);
        CHECK(history.undoCount() == 2);
        CHECK(history.undo());
        CHECK(age.get() == 30);
        CHECK(history.undo());
        CHECK(name.get() == "Ada");
        formUndo.clear();
        CHECK(formUndo.trackedCount() == 0);
    }

    if (failures == 0) std::printf("framework_p2_test: all checks passed\n");
    return failures ? 1 : 0;
}
