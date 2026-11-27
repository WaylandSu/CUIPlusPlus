/*
 * CUI++ example - Planning & scheduling
 * -------------------------------------
 * Kanban board with draggable cards, week calendar, Gantt chart, onboarding
 * checklist, cron schedule picker, countdown, odometer counter and ticker.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Planning & scheduling")
                .size(1060, 1040)
                .accent(Accent::Violet));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(24).gap(12).width(Size::fill()).scrollY(true));

    root.add<Heading>("Planning & scheduling", 1);
    Label& status = root.add<Label>("Drag a card or a calendar event to try it");

    /* ---- Kanban -------------------------------------------------------- */
    root.add<Heading>("Kanban board", 3);
    Kanban& board = root.add<Kanban>("tasks");
    board.onMove([&](Kanban&, const KanbanMove& m) {
        char buf[120];
        std::snprintf(buf, sizeof buf, "Card %d: column %d -> %d, position %d",
                      m.card(), m.fromColumn(), m.toColumn(), m.toIndex());
        status.setText(buf);
    });

    const char* columns[] = {"To do", "In progress", "Done"};
    for (int c = 0; c < 3; ++c) {
        KanbanColumn& col = board.add<KanbanColumn>(
            columns[c], c == 0 ? 2 : 1,
            KanbanColumnOptions().dot(Color::token(CUI_TOKEN_ACCENT)).limit(5));
        col.onAdd([&](KanbanColumn& k) { status.setText(std::string("Add to ") + k.title()); });
        for (int k = 0; k < (c == 0 ? 2 : 1); ++k) {
            char title[40];
            std::snprintf(title, sizeof title, "Task %d-%d", c + 1, k + 1);
            KanbanCard& card = col.add<KanbanCard>(c * 10 + k);
            card.add<Label>(title);
            card.add<SecondaryText>("Click or drag me");
            card.onClick([&](KanbanCard& cd) {
                char buf[60];
                std::snprintf(buf, sizeof buf, "Clicked card %d", cd.cardId());
                status.setText(buf);
            });
        }
    }

    /* ---- Week calendar ------------------------------------------------- */
    root.add<Heading>("Week calendar", 3);
    WeekCalendar& week = root.add<WeekCalendar>(
        "week",
        std::vector<CalEvent>{
            CalEvent("Standup", 0, 9.0f, 9.5f, "Team room", Tone::Info),
            CalEvent("Review", 2, 13.0f, 14.5f, "Design", Tone::Violet),
            CalEvent("Demo", 4, 15.0f, 16.0f, "Remote", Tone::Success)},
        Date::today(),
        WeekOptions().startHour(8).endHour(20).height(Size::px(360)));
    week.onClick([&](WeekCalendar&, int index) {
        char buf[60];
        std::snprintf(buf, sizeof buf, "Event %d clicked", index);
        status.setText(buf);
    });

    /* ---- Gantt --------------------------------------------------------- */
    root.add<Heading>("Gantt chart", 3);
    Gantt& gantt = root.add<Gantt>(
        "plan",
        std::vector<GanttTask>{
            GanttTask("Design", 0, 3, 1.0f, "Ada", Tone::Violet),
            GanttTask("Build", 2, 9, 0.5f, "Grace", Tone::Info, 0),
            GanttTask("Launch", 10, 10, 0.0f, "", Tone::Success, 1, true)},
        Date::today(), 14,
        GanttOptions().dayWidth(36).rowHeight(40).height(Size::px(180)).today(1));
    gantt.onClick([&](Gantt&, int index) {
        char buf[60];
        std::snprintf(buf, sizeof buf, "Task %d clicked", index);
        status.setText(buf);
    });

    /* ---- Checklist ----------------------------------------------------- */
    root.add<Heading>("Onboarding checklist", 3);
    Checklist& checklist = root.add<Checklist>(
        "setup",
        std::vector<CheckStep>{
            CheckStep("Install CUI++", "Add the include path", "Done", true),
            CheckStep("Write a UI", "Use the retained widget tree", "Show me"),
            CheckStep("Ship it", "Link the CUI library", "Go")},
        ChecklistOptions().title("Get started").description("Three steps to productivity"));
    checklist.onAction([&](Checklist&, int index) {
        char buf[60];
        std::snprintf(buf, sizeof buf, "Checklist action %d", index);
        status.setText(buf);
    });

    /* ---- Schedule picker ----------------------------------------------- */
    root.add<Heading>("Schedule picker (cron)", 3);
    SchedulePicker& schedule = root.add<SchedulePicker>(
        "cron", "0 9 * * 1-5", ScheduleOptions().width(Size::fill()).nextCount(3));
    schedule.onChange([&](SchedulePicker& s, const ScheduleResult& r) {
        char buf[100];
        std::snprintf(buf, sizeof buf, "Cron '%s' %s", s.cron().c_str(),
                      r.valid() ? "valid" : "invalid");
        status.setText(buf);
    });

    /* ---- Countdown / counter / ticker ---------------------------------- */
    root.add<Heading>("Countdown & counters", 3);
    root.add<Countdown>("launch", 3 * 86400 + 5 * 3600 + 42,
                        CountdownOptions().compact());
    Counter& counter = root.add<Counter>(
        "visits", 48210.0,
        CounterOptions().size(48).font(FontRole::Display).groupThousands());
    root.add<Button>("+1", ButtonStyle::Outline)
        .onClick([&](Button&) { counter.setValue(counter.value() + 1); });

    root.add<Ticker>(
        "quotes",
        std::vector<TickerItem>{
            TickerItem("AAPL", "$195.12", 1.8f),
            TickerItem("MSFT", "$410.50", 0.6f),
            TickerItem("GOOG", "$155.20", -0.4f, true)},
        TickerOptions().speed(50).height(32));

    return app.run();
}
