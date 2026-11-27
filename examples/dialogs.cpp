/*
 * CUI++ example - Dialogs & feedback
 * ----------------------------------
 * Demonstrates modal dialogs, side sheets, toasts, inline alerts, banners,
 * badges and progress indicators (bar, ring, spinner, skeleton).
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Dialogs & feedback")
                .size(860, 860)
                .accent(Accent::Violet));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(24).gap(12).width(Size::fill()).scrollY(true));

    root.add<Heading>("Dialogs & feedback", 1);
    Label& status = root.add<Label>("Nothing happened yet");

    /* ---- Banner & inline alert ---------------------------------------- */
    Banner& banner = root.add<Banner>(
        "Scheduled maintenance tonight",
        BannerOptions().tone(Tone::Warning).action("Details"));
    banner.onAction([&](Banner&) { status.setText("Banner action clicked"); });

    Alert& alert = root.add<Alert>(
        "Heads up",
        AlertOptions().description("This is an inline alert you can dismiss.")
                      .tone(Tone::Info).dismissible());
    alert.onDismiss([&](Alert&) { status.setText("Alert dismissed"); });

    /* ---- Badges -------------------------------------------------------- */
    Row& badges = root.add<Row>(BoxStyle().gap(8));
    badges.add<Badge>("Stable", BadgeOptions().tone(Tone::Success).solid());
    badges.add<Badge>("3 new", BadgeOptions().tone(Tone::Danger).dot());
    badges.add<Badge>("Updated", BadgeOptions().tone(Tone::Violet).icon(CUI_ICON_CHECK));

    /* ---- Progress bar / ring / loading placeholders -------------------- */
    Slider& slider = root.add<Slider>("Upload", 0.4f, 0.0f, 1.0f);
    Progress& progress = root.add<Progress>(
        0.4f, ProgressOptions().label("Uploading").showValue().width(Size::fill()));
    slider.onChange([&](Slider&, float v) { progress.setValue(v); });

    Row& indicators = root.add<Row>(BoxStyle().gap(16).align(Align::Center));
    indicators.add<ProgressRing>("CPU", 0.72f, 76.0f);
    indicators.add<Spinner>(22.0f);
    indicators.add<Skeleton>(Size::px(160), 14.0f);

    /* ---- Toast --------------------------------------------------------- */
    Toast& toast = root.add<Toast>(
        "Document saved",
        ToastOptions().description("Your changes are safe.")
                      .tone(Tone::Success).action("Undo").showTimer());
    toast.onAction([&](Toast&) { status.setText("Undo clicked"); });
    root.add<Button>("Show toast", ButtonStyle::Secondary)
        .onClick([&](Button&) { toast.show(); });

    /* ---- Modal dialog with a right-aligned footer ---------------------- */
    Dialog& dialog = root.add<Dialog>(
        "Confirm deletion",
        DialogOptions().description("This cannot be undone.").width(420));
    dialog.add<SecondaryText>("Delete the selected item?");
    DialogFooter& footer = dialog.add<DialogFooter>();
    footer.add<Button>("Cancel", ButtonStyle::Secondary)
        .onClick([&](Button&) { dialog.close(); status.setText("Cancelled"); });
    footer.add<Button>("Delete", ButtonStyle::Danger)
        .onClick([&](Button&) { dialog.close(); status.setText("Deleted"); });

    root.add<Button>("Open dialog", ButtonStyle::Primary)
        .onClick([&](Button&) { dialog.open(); });

    /* ---- Side sheet ---------------------------------------------------- */
    Sheet& sheet = root.add<Sheet>(
        "Details",
        SheetOptions().side(Side::Right).size(360).description("Extra settings"));
    sheet.add<Heading>("Details", 2);
    sheet.add<CheckBox>("Notify me", true);
    sheet.add<Slider>("Volume", 0.6f, 0.0f, 1.0f);

    root.add<Button>("Open sheet", ButtonStyle::Outline)
        .onClick([&](Button&) { sheet.open(); });

    root.add<MutedText>("Press Q to quit");
    app.onFrame([&](Frame& f) {
        if (f.shortcut(0, CUI_KEY_Q)) app.quit();
    });
    return app.run();
}
