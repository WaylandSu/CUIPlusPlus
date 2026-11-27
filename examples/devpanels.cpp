/*
 * CUI++ example - Developer panels
 * --------------------------------
 * A CI/CD pipeline, a dependency graph, a test explorer, feature flags and
 * an API explorer. Every data array and string lives inside the widgets;
 * CUI edits flags in place and CUI++ syncs those edits back automatically.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Developer panels")
                .size(940, 1060)
                .accent(Accent::Violet));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(10).width(Size::fill()).scrollY(true));

    root.add<Heading>("Developer panels", 1);
    Label& status = root.add<Label>("Interact with any panel");

    /* ---- CI/CD pipeline ------------------------------------------------ */
    root.add<Heading>("Pipeline", 3);
    std::vector<std::string> stages;
    stages.push_back("build");
    stages.push_back("test");
    stages.push_back("deploy");
    std::vector<PipelineJob> jobs;
    jobs.push_back(PipelineJob("compile", 0, JobStatus::Passed, 12.5f));
    jobs.push_back(PipelineJob("lint", 0, JobStatus::Passed, 3.2f));
    jobs.push_back(PipelineJob("unit", 1, JobStatus::Running, 8.0f));
    jobs.push_back(PipelineJob("e2e", 1, JobStatus::Pending, -1.0f));
    jobs.push_back(PipelineJob("release", 2, JobStatus::Skipped, -1.0f));
    Pipeline& pipeline = root.add<Pipeline>(stages, jobs,
        PipelineOptions().width(Size::fill()));
    pipeline.onClick([&](Pipeline&, const PipelineResult& r) {
        status.setText(std::string("Pipeline job clicked: ") +
                       std::to_string(r.clicked()));
    });

    /* ---- Dependency graph --------------------------------------------- */
    root.add<Heading>("Dependency graph", 3);
    std::vector<GraphNode> nodes;
    nodes.push_back(GraphNode("app", "binary", Tone::Accent));
    nodes.push_back(GraphNode("ui", "library", Tone::Violet));
    nodes.push_back(GraphNode("core", "library", Tone::Teal));
    nodes.push_back(GraphNode("fmt", "3rd party", Tone::Neutral));
    std::vector<GraphEdge> edges;
    edges.push_back(GraphEdge(0, 1));
    edges.push_back(GraphEdge(0, 2));
    edges.push_back(GraphEdge(1, 2));
    edges.push_back(GraphEdge(2, 3));
    GraphView& graph = root.add<GraphView>(nodes, edges,
        GraphOptions().width(Size::fill()).height(260.0f).topDown());
    graph.onEvent([&](GraphView&, const GraphResult& r) {
        if (r.activated() >= 0) status.setText("Graph node activated");
    });

    /* ---- Test explorer ------------------------------------------------- */
    root.add<Heading>("Test explorer", 3);
    std::vector<TestItem> tests;
    tests.push_back(TestItem("suite core", 0, JobStatus::Passed, 1.2f));
    tests.push_back(TestItem("layout", 1, JobStatus::Passed, 0.3f));
    tests.push_back(TestItem("parse", 1, JobStatus::Failed, 0.8f,
                             "expected 42, got 41"));
    tests.push_back(TestItem("suite ui", 0, JobStatus::Running, 2.0f));
    tests.push_back(TestItem("widgets", 1, JobStatus::Running, 0.6f));
    TestExplorer& explorer = root.add<TestExplorer>(tests,
        TestExplorerOptions().width(Size::fill()).height(240.0f));
    explorer.onEvent([&](TestExplorer&, const TestExplorerResult& r) {
        if (r.runAll()) status.setText("Running all tests");
        else if (r.run() >= 0) status.setText("Running one test");
    });

    /* ---- Feature flags ------------------------------------------------- */
    root.add<Heading>("Feature flags", 3);
    std::vector<std::string> envs;
    envs.push_back("dev");
    envs.push_back("staging");
    envs.push_back("prod");
    std::vector<FeatureFlag> flags;
    FeatureFlag newEditor("new-editor", "The redesigned editor");
    newEditor.setOn(0, true); newEditor.setRollout(0, 100);
    newEditor.setOn(1, true); newEditor.setRollout(1, 25);
    newEditor.setOn(2, false); newEditor.setRollout(2, 0);
    flags.push_back(std::move(newEditor));
    FeatureFlag darkMode("dark-mode", "Default to dark theme");
    darkMode.setOn(2, true); darkMode.setRollout(2, 50);
    flags.push_back(std::move(darkMode));
    FeatureFlags& featureFlags = root.add<FeatureFlags>(flags, envs,
        FeatureFlagsOptions().width(Size::fill()).height(160.0f));
    featureFlags.onChange([&](FeatureFlags&, const FeatureFlagsResult& r) {
        status.setText("Flag changed in environment " + std::to_string(r.env()));
    });

    /* ---- API explorer -------------------------------------------------- */
    root.add<Heading>("API explorer", 3);
    std::vector<ApiParam> userParams;
    userParams.push_back(ApiParam("id", "path", "integer", true, "User id"));
    userParams.push_back(ApiParam("fields", "query", "string", false, "Fields to return"));
    std::vector<ApiEndpoint> endpoints;
    endpoints.push_back(ApiEndpoint("GET", "/users/{id}", "Get a user", "users",
                                    false, userParams));
    endpoints.push_back(ApiEndpoint("POST", "/users", "Create a user", "users"));
    endpoints.push_back(ApiEndpoint("DELETE", "/users/{id}", "Remove a user",
                                    "users", true));
    endpoints.push_back(ApiEndpoint("GET", "/health", "Health check",
                                    std::string(), false));
    ApiExplorer& api = root.add<ApiExplorer>(endpoints,
        ApiExplorerOptions().width(Size::fill()).height(280.0f));
    api.onEvent([&](ApiExplorer&, const ApiExplorerResult& r) {
        if (r.tryIt() >= 0) status.setText("Try it: endpoint " +
                                           std::to_string(r.tryIt()));
    });

    app.onFrame([&](Frame&) {
        char msg[128];
        std::snprintf(msg, sizeof msg,
                      "pipeline sel=%d graph sel=%d api sel=%d flag0/dev=%d/%d",
                      pipeline.selected(), graph.selected(), api.selected(),
                      featureFlags.flags()[0].on(0) ? 1 : 0,
                      featureFlags.flags()[0].rollout(0));
        status.setText(msg);
    });

    return app.run();
}
