/*
 * CUI++ example - Select / Combo / Date / Time widgets
 * ----------------------------------------------------
 * Demonstrates Select (combobox), Calendar, DatePicker, ColorPicker,
 * MonthCalendar (with events), RangeCalendar, DateRangePicker, TimePicker
 * and TimeDial, plus the Date value type helpers.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Select / Combo / Date")
                .size(820, 940)
                .accent(Accent::Violet));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(28).gap(12).width(Size::fill()).scrollY(true));

    root.add<Heading>("Select / Combo / Date", 1);
    Label& status = root.add<Label>("Nothing changed yet");

    /* ---- Select / combobox ------------------------------------------- */
    Select& fruit = root.add<Select>(
        std::vector<std::string>{"Apple", "Banana", "Cherry"}, 0);
    fruit.options().label("Fruit").placeholder("Pick one").searchable(true);
    fruit.onChange([&](Select&, int i) {
        char buf[96]; std::snprintf(buf, sizeof buf, "Select = %d", i);
        status.setText(buf);
    });

    /* ---- Calendar + Date picker -------------------------------------- */
    Calendar& cal = root.add<Calendar>(Date::today());
    cal.onChange([&](Calendar&, Date d) {
        char buf[96];
        std::snprintf(buf, sizeof buf, "Calendar = %04d-%02d-%02d (%d days)",
                      d.year(), d.month(), d.day(), d.toDays());
        status.setText(buf);
    });

    DatePicker& depart = root.add<DatePicker>(Date::today());
    depart.options().label("Departure").placeholder("Pick a date");
    depart.onChange([&](DatePicker&, Date d) {
        char buf[96];
        std::snprintf(buf, sizeof buf, "Departure = %04d-%02d-%02d",
                      d.year(), d.month(), d.day());
        status.setText(buf);
    });

    /* ---- Color picker ------------------------------------------------ */
    ColorPicker& cp = root.add<ColorPicker>(Color::accent());
    cp.onChange([&](ColorPicker&, Color) { status.setText("Color changed"); });

    /* ---- Month calendar with events ---------------------------------- */
    Date today = Date::today();
    MonthCalendar& month = root.add<MonthCalendar>(today,
        std::vector<MonthEvent>{
            MonthEvent("Review", today, today, 9.5f, false, Tone::Info),
            MonthEvent("Holiday", today, today, 0.0f, true, Tone::Success)
        });
    month.options().firstWeekday(Weekday::Monday).cellHeight(72.0f);
    month.onChange([&](MonthCalendar&, const MonthResult& r) {
        char buf[96];
        std::snprintf(buf, sizeof buf, "Month: event=%d clicked=%d activated=%d",
                      r.event(), (int)r.dayClicked(), (int)r.dayActivated());
        status.setText(buf);
    });

    /* ---- Range calendar + date range picker -------------------------- */
    RangeCalendar& rc = root.add<RangeCalendar>(
        DateRange(Date::today(), Date::today()), 1);
    rc.onChange([&](RangeCalendar&, DateRange) { status.setText("Range calendar changed"); });

    DateRangePicker& drp = root.add<DateRangePicker>();
    drp.options().label("Travel dates").placeholder("Select a range");
    drp.onChange([&](DateRangePicker&, DateRange r) {
        char buf[128];
        std::snprintf(buf, sizeof buf, "Range: %04d-%02d-%02d .. %04d-%02d-%02d",
                      r.start().year(), r.start().month(), r.start().day(),
                      r.end().year(), r.end().month(), r.end().day());
        status.setText(buf);
    });

    /* ---- Time picker + dial ------------------------------------------ */
    TimePicker& tp = root.add<TimePicker>(9, 30);
    tp.options().label("Time").twelveHour(true).minuteStep(5);
    tp.onChange([&](TimePicker&, int h, int m) {
        char buf[64]; std::snprintf(buf, sizeof buf, "Time = %02d:%02d", h, m);
        status.setText(buf);
    });

    TimeDial& dial = root.add<TimeDial>(14, 0, 150.0f);
    dial.onChange([&](TimeDial&, int h, int m) {
        char buf[64]; std::snprintf(buf, sizeof buf, "Dial = %02d:%02d", h, m);
        status.setText(buf);
    });

    root.add<MutedText>("Press Q to quit");
    app.onFrame([&](Frame& f) {
        if (f.shortcut(0, CUI_KEY_Q)) app.quit();
    });
    return app.run();
}
