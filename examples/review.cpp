/*
 * CUI++ example - Code review and version control views
 * -----------------------------------------------------
 * KPI cards, a compiler/linter problems panel, a commit graph, a coverage
 * tree and a source blame view. All data arrays live inside the widgets.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Code review")
                .size(900, 980)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(10).width(Size::fill()).scrollY(true));

    root.add<Heading>("Code review and version control", 1);
    Label& status = root.add<Label>("No review event yet");

    /* ---- KPI cards ----------------------------------------------------- */
    root.add<Heading>("Metrics", 3);
    std::vector<float> buildTimes;
    for (int i = 0; i < 8; ++i) buildTimes.push_back(42.0f - static_cast<float>(i));
    root.add<MetricCard>("Build time", "12.4s",
        MetricOptions().delta(-4.2f).lowerIsBetter()
                       .spark(buildTimes).icon(CUI_ICON_ACTIVITY));
    root.add<MetricCard>("Tests passing", "98.6%",
        MetricOptions().deltaLabel("+12 this week").delta(0.8f));

    /* ---- Problems panel ------------------------------------------------ */
    root.add<Heading>("Problems", 3);
    std::vector<Diagnostic> diags;
    diags.push_back(Diagnostic(Severity::Error, "use of undeclared identifier 'foo'",
                               "src/core/layout.c", 42, 9, "gcc", "-Werror"));
    diags.push_back(Diagnostic(Severity::Warning, "unused variable 'padding'",
                               "src/core/layout.c", 58, 12, "clang-tidy", "-Wunused-variable"));
    diags.push_back(Diagnostic(Severity::Info, "consider std::move here",
                               "src/ui/widgets.cpp", 17, 5, "clang-tidy", "performance-move"));
    diags.push_back(Diagnostic(Severity::Hint, "README needs an update",
                               std::string(), 0, 0));
    ProblemsPanel& problems = root.add<ProblemsPanel>(diags,
        ProblemsOptions().width(Size::fill()).height(160.0f));
    problems.onActivated([&](ProblemsPanel&, const ProblemsResult&) {
        status.setText("Problem opened");
    });

    /* ---- Commit graph -------------------------------------------------- */
    root.add<Heading>("Commit graph", 3);
    std::vector<Commit> commits;
    commits.push_back(Commit("a1b2c3d", "Merge feature branch", "alice",
                             "2 hours ago", "main, origin/main", 1, 2));
    commits.push_back(Commit("4e5f6a7", "Fix layout overflow", "bob",
                             "5 hours ago", std::string(), 3, -1));
    commits.push_back(Commit("8b9c0d1", "Add review views", "alice",
                             "yesterday", "tag: v1.2", 3, -1));
    commits.push_back(Commit("2c3d4e5", "Initial import", "carol",
                             "last week", std::string(), -1, -1));
    CommitGraph& graph = root.add<CommitGraph>(commits,
        CommitGraphOptions().width(Size::fill()).height(160.0f));
    graph.onEvent([&](CommitGraph&, const CommitGraphResult& r) {
        if (r.clicked() >= 0) status.setText("Commit selected");
        if (r.activated() >= 0) status.setText("Commit opened");
    });

    /* ---- Coverage ------------------------------------------------------ */
    root.add<Heading>("Coverage", 3);
    std::vector<CoverageFile> files;
    files.push_back(CoverageFile("src/core/layout.c", 320, 280, 40, 33, 18, 16));
    files.push_back(CoverageFile("src/ui/widgets.cpp", 540, 420, 62, 41, 34, 26));
    files.push_back(CoverageFile("src/main.c", 80, 76, 8, 8, 4, 4));
    CoveragePanel& coverage = root.add<CoveragePanel>(files,
        CoverageOptions().width(Size::fill()).height(170.0f).thresholds(50.0f, 80.0f));
    coverage.onActivated([&](CoveragePanel&, const CoverageResult&) {
        status.setText("Coverage file opened");
    });

    /* ---- Blame --------------------------------------------------------- */
    root.add<Heading>("Blame", 3);
    std::vector<BlameCommit> blameCommits;
    blameCommits.push_back(BlameCommit("a1b2c3d", "alice", "Merge feature branch", 1700000000));
    blameCommits.push_back(BlameCommit("4e5f6a7", "bob", "Fix layout overflow", 1699900000));
    std::vector<std::string> lines;
    std::vector<int> lineCommit;
    lines.push_back("#include <cui++/cui++.hpp>");      lineCommit.push_back(0);
    lines.push_back("");                                lineCommit.push_back(0);
    lines.push_back("int main() {");                    lineCommit.push_back(0);
    lines.push_back("    App app(config);");            lineCommit.push_back(1);
    lines.push_back("    return app.run();");           lineCommit.push_back(1);
    lines.push_back("}");                               lineCommit.push_back(1);
    BlameView& blame = root.add<BlameView>(lines, lineCommit, blameCommits,
        BlameOptions().width(Size::fill()).height(170.0f).lang("cpp"));
    blame.onEvent([&](BlameView&, const BlameResult&) {
        status.setText("Blame commit inspected");
    });

    return app.run();
}
