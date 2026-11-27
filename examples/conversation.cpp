/*
 * CUI++ example - Conversation & AI
 * ---------------------------------
 * Chat bubbles, reasoning, tool calls, agent plan/status, sources and
 * citations, context meter, response actions, prompts, model picker,
 * composer and voice orb.
 */
#include <cui++/cui++.hpp>

#include <cstdio>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Conversation & AI")
                .size(900, 1040)
                .accent(Accent::Violet));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(24).gap(12).width(Size::fill()).scrollY(true));

    root.add<Heading>("Conversation & AI", 1);
    Label& status = root.add<Label>("Everything below keeps its own state");

    /* ---- Chat ---------------------------------------------------------- */
    root.add<Heading>("Chat", 3);
    root.add<ChatDivider>("Today");
    root.add<ChatMessage>("Hello! How can I help you today?",
                          ChatOptions().author("Assistant").time("09:40").lastInGroup());
    root.add<ChatMessage>("Summarize this project", ChatOptions().mine().status("Read"));
    root.add<TypingIndicator>("Assistant");

    /* ---- Reasoning ----------------------------------------------------- */
    root.add<Heading>("Reasoning", 3);
    Reasoning& think = root.add<Reasoning>(
        "reason", ReasoningOptions().thinking().seconds(12));
    think.add<Label>("Reading 12 files, checking dependencies...");

    /* ---- Agent activity ------------------------------------------------ */
    root.add<Heading>("Agent activity", 3);
    root.add<AgentStatus>("Working on your request",
                          AgentStatusOptions().status(TaskStatus::Running).seconds(42));
    root.add<ToolCall>("read_file", ToolCallOptions()
                          .status(TaskStatus::Done)
                          .detail("src/main.cpp")
                          .input("{\"path\":\"src/main.cpp\"}")
                          .output("{\"lines\":120}")
                          .seconds(0.3f));
    AgentPlan& plan = root.add<AgentPlan>(
        std::vector<PlanStep>{
            PlanStep("Read sources", TaskStatus::Done),
            PlanStep("Build dependency graph", TaskStatus::Running, "12 files"),
            PlanStep("Write summary", TaskStatus::Pending)});
    plan.onClick([&](AgentPlan&, int index) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Plan step %d selected", index);
        status.setText(buf);
    });

    /* ---- Sources & citations ------------------------------------------- */
    root.add<Heading>("Sources", 3);
    SourceList& sources = root.add<SourceList>(
        std::vector<Source>{
            Source("https://example.com/docs", "Documentation", "CUI++ overview"),
            Source("https://example.com/api", "API reference", "Frame methods")});
    sources.onClick([&](SourceList&, int index) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Source %d opened", index);
        status.setText(buf);
    });
    Citation& cite = root.add<Citation>(1, Source("https://example.com/docs", "Documentation"));
    cite.onClick([&](Citation&) { status.setText("Citation opened"); });

    /* ---- Context meter ------------------------------------------------- */
    root.add<Heading>("Context", 3);
    root.add<ContextMeter>(7800.0f, 10000.0f,
                           ContextOptions()
                               .parts({VizItem("System", 1200, Color::accent()),
                                       VizItem("History", 6600, Color::fromNative(CUI_COLOR_SERIES(1)))})
                               .unit("tok"));

    /* ---- Response actions ---------------------------------------------- */
    root.add<Heading>("Response actions", 3);
    ResponseActions& actions = root.add<ResponseActions>(
        ResponseActionsOptions().copyText("A concise summary"));
    actions.onClick([&](ResponseActions&, ResponseAction a) {
        status.setText(a == ResponseAction::Copy ? "Copied" : "Action used");
    });

    /* ---- Prompt suggestions & model picker ----------------------------- */
    root.add<Heading>("Start a conversation", 3);
    PromptSuggestions& prompts = root.add<PromptSuggestions>(
        std::vector<PromptSuggestion>{
            PromptSuggestion("Summarize a document", "file", "Pull out the key points"),
            PromptSuggestion("Explain this code", "code", "Walk through a function")},
        PromptSuggestionsOptions().columns(2));
    prompts.onClick([&](PromptSuggestions&, int index) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Prompt %d chosen", index);
        status.setText(buf);
    });

    ModelPicker& model = root.add<ModelPicker>(
        std::vector<Model>{Model("Fast", "Quick answers", "New"),
                           Model("Deep", "Better reasoning")},
        ModelPickerOptions().placement(Placement::BottomStart));
    model.onClick([&](ModelPicker&, int index) {
        char buf[80];
        std::snprintf(buf, sizeof buf, "Model %d selected", index);
        status.setText(buf);
    });

    /* ---- Composer ------------------------------------------------------ */
    root.add<Heading>("Composer", 3);
    ChatComposer& composer = root.add<ChatComposer>(
        "ask", ComposerOptions()
                   .placeholder("Ask anything (Enter to send)")
                   .attachments(std::vector<std::string>{"notes.txt"})
                   .models(std::vector<Model>{Model("Fast"), Model("Deep")})
                   .width(Size::fill()));
    composer.onAction([&](ChatComposer&, ComposerAction a) {
        if (a == ComposerAction::Send) status.setText("Sent: " + composer.text());
        else if (a == ComposerAction::Attach) status.setText("Attach a file");
        else status.setText("Composer action");
    });

    /* ---- Voice orb & presence ------------------------------------------ */
    root.add<Heading>("Presence & voice", 3);
    root.add<Presence>(std::vector<PresenceUser>{
        PresenceUser("Ada", Color::accent(), Texture(), false),
        PresenceUser("Grace", Color::fromNative(CUI_COLOR_SERIES(1)), Texture(), true)});
    VoiceOrb& voice = root.add<VoiceOrb>(VoiceState::Listening, 0.4f,
                                         VoiceOrbOptions().size(64.0f));
    voice.onClick([&](VoiceOrb&) { status.setText("Voice orb clicked"); });

    /* ---- Comment ------------------------------------------------------- */
    root.add<Heading>("Comments", 3);
    Comment& comment = root.add<Comment>("Ada", "Nice summary!", CommentOptions().time("2h"));
    comment.onClick([&](Comment&, CommentAction a) {
        status.setText(a == CommentAction::Like ? "Liked" : "Reply clicked");
    });

    return app.run();
}
