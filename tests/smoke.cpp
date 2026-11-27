/*
 * CUI++ automated smoke test
 * --------------------------
 * Builds a full widget tree, paints it for a few frames in a hidden window,
 * exercises callbacks programmatically, then quits. No display interaction
 * required. Verifies the CUI++ closed loop end to end.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <cstdlib>

using namespace cuiplus;

static int g_button_clicks = 0;
static bool g_toggle_value = false;
static int g_input_events = 0;
static int g_select_events = 0;
static int g_nav_events = 0;
static int g_menu_events = 0;
static int g_tour_events = 0;
static int g_feedback_events = 0;
static int g_data_events = 0;
static int g_chart_events = 0;
static int g_tools_events = 0;
static int g_ai_events = 0;
static int g_grid_events = 0;
static int g_plan_events = 0;
static int g_chrome_events = 0;
static int g_disclosure_events = 0;
static int g_inputs_events = 0;
static int g_canvas_paints = 0;
static int g_nodes_events = 0;
static int g_motion_events = 0;
static int g_media_events = 0;
static int g_network_events = 0;
static int g_profiling_events = 0;
static int g_review_events = 0;
static int g_query_events = 0;
static int g_visual_events = 0;
static int g_devpanels_events = 0;
static int g_foundations_events = 0;
static int g_extras_events = 0;
static std::string g_last_text;

int main(void) {
    App app(AppConfig()
                .title("CUI++ smoke test")
                .size(640, 480)
                .hidden(true)      // don't pop a window during CI
                .continuous(true)); // don't block in event wait; drive frames immediately

    Window& win = app.window();
    Column& root = win.add<Column>(BoxStyle().pad(16).gap(8).width(Size::fill()));

    /* ---- Text category (batch 1) ------------------------------------ */
    root.add<Heading>("Smoke", 2);
    root.add<Text>("styled", TextStyle().align(TextAlign::Center).tabular());
    root.add<Code>("code");
    root.add<Kbd>("Ctrl K");
    root.add<Icon>("heart", 16.0f);
    Link& link = root.add<Link>("link");
    link.onClick([](Link&) {});

    Label& label = root.add<Label>("initial");

    Button& btn = root.add<Button>("Press", ButtonStyle::Primary);
    btn.onClick([&](Button& b) {
        g_button_clicks = b.clicks();
        label.setText("clicked");
    });

    /* ---- Buttons category (batch 2) --------------------------------- */
    static int g_hold_clicks = 0;
    HoldButton& hold = root.add<HoldButton>("Hold", 0.5f);
    hold.onClick([&](HoldButton& b) { g_hold_clicks = b.clicks(); });
    Segmented& seg = root.add<Segmented>(std::vector<std::string>{"A", "B"}, 0);
    seg.onChange([](Segmented&, int) {});
    SplitButton& split = root.add<SplitButton>("Export", std::vector<std::string>{"PDF"});
    split.onAction([](SplitButton&, int) {});
    ToggleGroup& tg = root.add<ToggleGroup>(
        std::vector<std::string>{"X", "Y"}, std::vector<bool>{false, false});
    tg.onChange([](ToggleGroup&, int, bool) {});
    ConfirmButton& confirm = root.add<ConfirmButton>("Delete");
    confirm.onClick([](ConfirmButton&) {});
    StatusButton& statusBtn = root.add<StatusButton>("Save", Status::Idle);
    statusBtn.onClick([](StatusButton&) {});
    CopyButton& copy = root.add<CopyButton>("copy", "text");
    copy.onClick([](CopyButton&) {});
    ButtonGroup& group = root.add<ButtonGroup>();
    group.add<Button>("G1", ButtonStyle::Outline);

    Toggle& toggle = root.add<Toggle>("Feature", false);
    toggle.onChange([](Toggle&, bool v) { g_toggle_value = v; });

    /* ---- Selection category (batch 3) -------------------------------- */
    static int g_rating = 0;
    Radio& singleRadio = root.add<Radio>("Option 1", 0, 1);
    singleRadio.onChange([](Radio&, bool) {});
    RadioGroup& radio = root.add<RadioGroup>(std::vector<std::string>{"A", "B"}, 0);
    radio.onChange([](RadioGroup&, int) {});
    RadioCards& cards = root.add<RadioCards>(
        std::vector<Choice>{Choice("One", "desc"), Choice("Two")}, 0);
    cards.onChange([](RadioCards&, int) {});
    Chip& chip = root.add<Chip>("chip", false);
    chip.onChange([](Chip&, bool) {});
    RangeSlider& range = root.add<RangeSlider>("Range", 0.2f, 0.8f, 0.0f, 1.0f);
    range.onChange([](RangeSlider&, float, float) {});
    Rating& rating = root.add<Rating>(3, 5);
    rating.onChange([&](Rating&, int v) { g_rating = v; });
    RulerSlider& ruler = root.add<RulerSlider>("Ruler", 5.0f, 0.0f, 10.0f);
    ruler.onChange([](RulerSlider&, float) {});
    std::vector<float> bins{1.0f, 2.0f, 3.0f};
    HistogramSlider& hist = root.add<HistogramSlider>("Hist", bins, 0.0f, 2.0f, 0.0f, 3.0f);
    hist.onChange([](HistogramSlider&, float, float) {});
    Knob& knob = root.add<Knob>("Knob", 0.5f, 0.0f, 1.0f);
    knob.onChange([](Knob&, float) {});
    Fader& fader = root.add<Fader>("Fader", 0.5f, 0.0f, 1.0f);
    fader.onChange([](Fader&, float) {});
    MultiSelect& multi = root.add<MultiSelect>(
        std::vector<std::string>{"X", "Y"}, std::vector<bool>{false, false});
    multi.onChange([](MultiSelect&) {});

    root.add<CheckBox>("Check", true);
    root.add<Slider>("Volume", 0.5f, 0.0f, 1.0f);
    TextInput& input = root.add<TextInput>("Name", "Ada", 64);
    input.onChange([](TextInput&, const std::string&) { ++g_input_events; });

    /* ---- Text input category (batch 4) ------------------------------- */
    TextArea& area = root.add<TextArea>("hello", 128);
    area.onChange([](TextArea&, const std::string& v) {
        ++g_input_events; g_last_text = v;
    });
    SearchInput& search = root.add<SearchInput>("find", "", 128);
    search.onChange([](SearchInput&, const std::string&) { ++g_input_events; });
    NumberInput& number = root.add<NumberInput>(5.0, 0.0, 10.0);
    number.onChange([](NumberInput&, double) { ++g_input_events; });
    TagInput& tags = root.add<TagInput>("a, b", 128);
    tags.onChange([](TagInput&, const std::string&) { ++g_input_events; });
    OtpInput& otp = root.add<OtpInput>(4);
    otp.setCode("1234");
    otp.onChange([](OtpInput&, const std::string&) { ++g_input_events; });
    MoneyInput& money = root.add<MoneyInput>(9.99);
    money.onChange([](MoneyInput&, double) { ++g_input_events; });

    /* ---- Select / Combo / Date category (batch 5) -------------------- */
    Select& sel = root.add<Select>(std::vector<std::string>{"A", "B"}, 0);
    sel.onChange([](Select&, int) { ++g_select_events; });
    Calendar& cal = root.add<Calendar>(Date::today());
    cal.onChange([](Calendar&, Date) { ++g_select_events; });
    DatePicker& dp = root.add<DatePicker>(Date::today());
    dp.onChange([](DatePicker&, Date) { ++g_select_events; });
    ColorPicker& cp = root.add<ColorPicker>(Color::accent());
    cp.onChange([](ColorPicker&, Color) { ++g_select_events; });
    MonthCalendar& month = root.add<MonthCalendar>();
    month.onChange([](MonthCalendar&, const MonthResult&) { ++g_select_events; });
    RangeCalendar& rcal = root.add<RangeCalendar>();
    rcal.onChange([](RangeCalendar&, DateRange) { ++g_select_events; });
    DateRangePicker& drp = root.add<DateRangePicker>();
    drp.onChange([](DateRangePicker&, DateRange) { ++g_select_events; });
    TimePicker& tp = root.add<TimePicker>(9, 30);
    tp.onChange([](TimePicker&, int, int) { ++g_select_events; });
    TimeDial& td = root.add<TimeDial>(9, 0, 100.0f);
    td.onChange([](TimeDial&, int, int) { ++g_select_events; });

    /* ---- Navigation category (batch 6) ------------------------------- */
    Tabs& tabs = root.add<Tabs>(std::vector<std::string>{"A", "B"}, 0);
    tabs.onChange([](Tabs&, int) { ++g_nav_events; });
    NavItem& nav = root.add<NavItem>("Home", false);
    nav.options().group("main");
    nav.onClick([](NavItem&) { ++g_nav_events; });
    root.add<NavSection>("Section");
    Breadcrumb& crumb = root.add<Breadcrumb>(
        std::vector<std::string>{"Home", "Child"});
    crumb.onClick([](Breadcrumb&, int) { ++g_nav_events; });
    Pagination& pages = root.add<Pagination>(5, 0);
    pages.onChange([](Pagination&, int) { ++g_nav_events; });
    root.add<Stepper>(std::vector<std::string>{"S1", "S2"}, 0);
    TabBar& bar = root.add<TabBar>(std::vector<TabBarItem>{
        TabBarItem(nullptr, "One"), TabBarItem(nullptr, "Two")}, 0);
    bar.onChange([](TabBar&, int) { ++g_nav_events; });

    /* ---- Menus & popovers category (batch 7) -------------------------- */
    Menu& menu = root.add<Menu>("Menu", MenuOptions().placement(Placement::BottomEnd));
    menu.add<MenuLabel>("Group");
    MenuItem& item = menu.add<MenuItem>("Item", MenuItemOptions().shortcut("Ctrl I"));
    item.onClick([](MenuItem&) { ++g_menu_events; });
    menu.add<MenuSeparator>();

    ContextMenu& ctx = root.add<ContextMenu>("ctx");
    MenuItem& ctxItem = ctx.add<MenuItem>("Copy");
    ctxItem.onClick([](MenuItem&) { ++g_menu_events; });

    std::unique_ptr<Popover> popHolder = make<Popover>("filter");
    Popover* pop = popHolder.get();
    pop->options().placement(Placement::BottomStart).width(220);
    pop->add<CheckBox>("Inside", false);
    root.add<Button>("Anchor", ButtonStyle::Outline);
    root.adopt(std::move(popHolder));

    MenuBar& mbar = root.add<MenuBar>();
    MenuBarMenu& mfile = mbar.add<MenuBarMenu>("File");
    MenuItem& fileItem = mfile.add<MenuItem>("New");
    fileItem.onClick([](MenuItem&) { ++g_menu_events; });
    root.add<Tooltip>("tooltip");

    Tour tour(std::vector<TourStep>{TourStep("T", "Body")}, -1);
    tour.onEvent([](Tour&, TourEvent) { ++g_tour_events; });

    /* ---- Dialogs & feedback category (batch 8) ------------------------ */
    Dialog& dlg = root.add<Dialog>("Dlg", DialogOptions().description("desc"));
    dlg.onClose([](Dialog&) { ++g_feedback_events; });
    dlg.open();
    dlg.close();  // keep it closed during the smoke frames

    Sheet& sheet = root.add<Sheet>("Sheet", SheetOptions().side(Side::Left));
    sheet.open();
    sheet.close();

    Toast& toast = root.add<Toast>("Saved", ToastOptions().action("Undo"));
    toast.onAction([](Toast&) { ++g_feedback_events; });
    toast.show();
    toast.trigger();

    Alert& alert = root.add<Alert>("Alert");
    alert.onDismiss([](Alert&) { ++g_feedback_events; });
    alert.trigger();

    Banner& banner = root.add<Banner>("Banner", BannerOptions().action("Go"));
    banner.onAction([](Banner&) { ++g_feedback_events; });
    banner.trigger();

    root.add<Badge>("New", BadgeOptions().tone(Tone::Info));
    root.add<Progress>(0.5f, ProgressOptions().label("P"));
    root.add<ProgressRing>("R", 0.5f, 60.0f);
    root.add<Spinner>(16.0f);
    root.add<Skeleton>(Size::px(80), 12.0f);

    /* ---- Data display category (batch 9) ------------------------------- */
    Accordion& acc = root.add<Accordion>("Acc", false);
    acc.add<Text>("body");
    acc.onToggle([](Accordion&, bool) { ++g_data_events; });
    acc.toggle();
    acc.toggle();

    TreeNode& tree = root.add<TreeNode>("Tree", false, TreeOptions().leaf());
    tree.onClick([](TreeNode&) { ++g_data_events; });
    tree.trigger();

    ListItem& rowItem = root.add<ListItem>("Row", ListItemOptions().subtitle("sub"));
    rowItem.onSelect([](ListItem&) { ++g_data_events; });
    rowItem.trigger();

    VirtualList& vlist = root.add<VirtualList>("VL", 12, 30.0f, Size::px(120));
    vlist.onBuild([](Frame&, int) {});

    Table& table = root.add<Table>(
        "T", std::vector<TableColumn>{TableColumn("A"), TableColumn("B")});
    TableRow& brow = table.add<TableRow>();
    brow.cell("x");
    brow.cell("y");
    brow.onClick([](TableRow&) { ++g_data_events; });
    brow.trigger();
    table.setSort(1, true);

    EmptyState& empty = root.add<EmptyState>("Empty");
    empty.onAction([](EmptyState&) { ++g_data_events; });
    empty.trigger();
    root.add<TimelineItem>("Event", TimelineOptions().description("d"));

    /* ---- Charts & images category (batch 10) -------------------------- */
    std::vector<float> cv{3, 6, 4, 8};
    std::vector<std::string> cl{"Q1", "Q2", "Q3", "Q4"};
    LineChart& lineChart = root.add<LineChart>(
        "lc", std::vector<Series>{Series("S", cv)},
        ChartOptions().height(160).labels(cl).area().smooth());
    (void)lineChart;
    root.add<BarChart>("bc", std::vector<Series>{Series("S", cv)},
                       ChartOptions().height(160).labels(cl).stacked());
    root.add<DonutChart>("dc", std::vector<float>{1, 2, 3}, cl);
    root.add<Sparkline>(cv, Size::px(100), 30.0f, Color::accent());
    root.add<Gauge>("G", 0.5f, 80.0f);
    root.add<RadialGauge>("rg", 50.0f, 0.0f, 100.0f,
                          RadialGaugeOptions().label("L")
                              .bands(std::vector<GaugeBand>{GaugeBand(60, Tone::Success)}));

    Heatmap& heat = root.add<Heatmap>("hm", std::vector<float>{1, 2, 3, 4}, 2, 2,
                                      HeatmapOptions().rowLabels({"r1", "r2"})
                                          .colLabels({"c1", "c2"}));
    heat.onClick([](Heatmap&, int) { ++g_chart_events; });
    Treemap& treemap = root.add<Treemap>(
        "tm", std::vector<VizItem>{VizItem("a", 1), VizItem("b", 2)});
    treemap.onClick([](Treemap&, int) { ++g_chart_events; });
    root.add<Funnel>("fn", std::vector<VizItem>{VizItem("a", 2), VizItem("b", 1)});
    root.add<BarList>("bl", std::vector<VizItem>{VizItem("a", 3), VizItem("b", 1)});
    root.add<ActivityRings>("ar", std::vector<VizItem>{VizItem("m", 0.5f)});
    root.add<ScatterChart>(
        "sc", std::vector<ScatterSeries>{ScatterSeries("s", std::vector<Vec2>{Vec2(1, 2)})});
    root.add<Candlestick>("cs", std::vector<Candle>{Candle(1, 2, 0, 1.5f, 10)});
    root.add<Sankey>("sk", std::vector<std::string>{"a", "b"},
                     std::vector<SankeyLink>{SankeyLink(0, 1, 1.0f)});
    root.add<Waffle>("wf", std::vector<VizItem>{VizItem("a", 1)});
    root.add<SplitBar>("sb", std::vector<VizItem>{VizItem("a", 1), VizItem("b", 2)});
    root.add<RadarChart>("rc", std::vector<Series>{Series("s", std::vector<float>{1, 2})},
                         std::vector<std::string>{"x", "y"});
    root.add<CalendarHeatmap>("ch", Date::today(), std::vector<float>{1, 2, 3});

    /* Image widgets: empty textures -> graceful skip in a hidden window. */
    Image& image = root.add<Image>(Texture(), ImageOptions().width(Size::px(80)));
    (void)image;
    ImageView& iv = root.add<ImageView>(Texture());
    iv.options().width(Size::px(80));
    ImageCompare& ic = root.add<ImageCompare>(Texture(), Texture());
    ic.setPosition(0.4f);
    root.add<Cropper>(Texture());
    root.add<Avatar>("Ada", AvatarOptions().status("online"));
    root.add<AvatarGroup>(std::vector<std::string>{"Ada", "Grace"}, 2, 24.0f);

    /* ---- Developer tools category (batch 11) -------------------------- */
    CommandPalette& palette = root.add<CommandPalette>(
        std::vector<Command>{Command("New", "file"), Command("Open", "folder")});
    palette.onChange([](CommandPalette&, int) { ++g_tools_events; });
    root.add<CodeBlock>("int x;\n", CodeOptions().lang("cpp").title("x.cpp"));

    JsonView& json = root.add<JsonView>("{\"a\":1}", JsonOptions().expandDepth(2));
    json.onValidChanged([](JsonView&, bool) { ++g_tools_events; });

    Markdown& md = root.add<Markdown>("## Hi\n- [ ] task\n[link](https://x)", MarkdownOptions().compact());
    md.onLink([](Markdown&, const std::string&) { ++g_tools_events; });
    md.onTask([](Markdown&, int, bool) { ++g_tools_events; });

    CodeEditor& editor = root.add<CodeEditor>("int x = 1;\n",
        CodeEditorOptions().lang("cpp").height(140.0f));
    editor.onChange([](CodeEditor&, const CodeEditorResult&) { ++g_tools_events; });
    editor.gotoLine(1, 1);

    DiffView& diff = root.add<DiffView>("a\nb\n", "a\nc\n",
        DiffOptions().mode(DiffMode::Inline).language("cpp"));
    diff.onChange([](DiffView&, int) { ++g_tools_events; });

    Inspector& inspector = root.add<Inspector>();
    InspectorGroup& igroup = inspector.add<InspectorGroup>("Props", true);
    PropFloat& pf = igroup.add<PropFloat>("Scale", 1.0f, PropOptions().range(0, 10));
    pf.onChange([](PropFloat&, float) { ++g_tools_events; });
    PropInt& pi = igroup.add<PropInt>("Count", 3);
    pi.onChange([](PropInt&, int) { ++g_tools_events; });
    PropBool& pb = igroup.add<PropBool>("Visible", true);
    pb.onChange([](PropBool&, bool) { ++g_tools_events; });
    igroup.add<PropText>("Name", "abc");
    PropEnum& penum = igroup.add<PropEnum>("Mode", std::vector<std::string>{"A", "B"}, 0);
    PropColor& pcolor = igroup.add<PropColor>("Tint", Color::accent());
    PropVec& pvec = igroup.add<PropVec>("Pos", std::vector<float>{0, 0, 0});

    std::shared_ptr<LogBuffer> logs(new LogBuffer(64, 4096));
    logs->append(LogLevel::Info, "hello");
    logs->append(LogLevel::Warn, "careful");
    root.add<LogView>(logs, LogOptions().height(120.0f).timestamps());

    std::shared_ptr<TerminalBuffer> term(new TerminalBuffer(4096, 64));
    term->write("ready\n");
    Terminal& terminal = root.add<Terminal>(term, TerminalOptions().height(140.0f));
    terminal.onCommand([](Terminal&, const std::string&) { ++g_tools_events; });

    std::vector<uint8_t> hexBytes;
    for (int i = 0; i < 32; ++i) hexBytes.push_back(static_cast<uint8_t>(i));
    HexView& hex = root.add<HexView>(hexBytes, HexOptions().height(140.0f).base(0x1000));
    hex.onChange([](HexView&, const HexResult&) { ++g_tools_events; });

    std::vector<DiffHunk> hunks(8);
    DiffStats dstats;

    /* ---- Conversation / AI category (batch 12) ----------------------- */
    ChatMessage& chat = root.add<ChatMessage>(
        "Hello", ChatOptions().author("Ada").time("10:00").mine());
    (void)chat;
    root.add<ChatDivider>("Today");
    root.add<TypingIndicator>("Bot");

    Reasoning& reasoning = root.add<Reasoning>("why", ReasoningOptions().thinking().seconds(3));
    reasoning.add<Text>("thinking body");

    root.add<ToolCall>("read", ToolCallOptions().status(TaskStatus::Done).detail("a.cpp"));

    AgentPlan& agent = root.add<AgentPlan>(
        std::vector<PlanStep>{PlanStep("One", TaskStatus::Done), PlanStep("Two")});
    agent.onClick([](AgentPlan&, int) { ++g_ai_events; });

    root.add<AgentStatus>("Running", AgentStatusOptions().status(TaskStatus::Running));

    SourceList& sources = root.add<SourceList>(
        std::vector<Source>{Source("https://example.com", "Doc"), Source("https://x.com", "X")});
    sources.onClick([](SourceList&, int) { ++g_ai_events; });

    Citation& cite = root.add<Citation>(1, Source("https://example.com", "Doc"));
    cite.onClick([](Citation&) { ++g_ai_events; });

    root.add<ContextMeter>(50.0f, 100.0f,
                           ContextOptions().parts({VizItem("system", 10)}).unit("tok"));

    ResponseActions& response = root.add<ResponseActions>(
        ResponseActionsOptions().copyText("answer"));
    response.onClick([](ResponseActions&, ResponseAction) { ++g_ai_events; });

    PromptSuggestions& prompts = root.add<PromptSuggestions>(
        std::vector<PromptSuggestion>{PromptSuggestion("Summarize"), PromptSuggestion("Explain")},
        PromptSuggestionsOptions().columns(2));
    prompts.onClick([](PromptSuggestions&, int) { ++g_ai_events; });

    ModelPicker& models = root.add<ModelPicker>(
        std::vector<Model>{Model("Fast", "quick"), Model("Deep", "slow")});
    models.onClick([](ModelPicker&, int) { ++g_ai_events; });

    ChatComposer& composer = root.add<ChatComposer>(
        "ask", ComposerOptions().placeholder("Ask")
                   .attachments(std::vector<std::string>{"a.txt"})
                   .models(std::vector<Model>{Model("Fast")}));
    composer.onAction([](ChatComposer&, ComposerAction) { ++g_ai_events; });
    composer.setText("hello");

    root.add<Presence>(std::vector<PresenceUser>{PresenceUser("Ada")});

    VoiceOrb& voice = root.add<VoiceOrb>(VoiceState::Idle, 0.0f);
    voice.onClick([](VoiceOrb&) { ++g_ai_events; });

    Comment& comment = root.add<Comment>("Ada", "Nice", CommentOptions().time("2h"));
    comment.onClick([](Comment&, CommentAction) { ++g_ai_events; });

    /* ---- Data grid & file dialogs category (batch 13) ----------------- */
    DataGrid& grid = root.add<DataGrid>(
        "grid", std::vector<GridColumn>{GridColumn("A"), GridColumn("B")}, 4,
        GridOptions().height(Size::px(120)));
    grid.selectable(4).sortable();
    grid.onBuild([](DataGrid&, Frame& f, int) { f.dataGridCellText("x"); });
    grid.onRowClick([](DataGrid&, int) { ++g_grid_events; });
    grid.onSort([](DataGrid&, const SortState&) { ++g_grid_events; });

    TreeTable& treeTable = root.add<TreeTable>(
        "tt", std::vector<GridColumn>{GridColumn("Name")},
        std::vector<TreeTableNode>{TreeTableNode(-1, 1, -1, true, true), TreeTableNode(0)});
    treeTable.onBuild([](TreeTable& t, Frame& f, int n) {
        t.treeTableName(f, n, "node");
    });

    TreeCell& treeCell = root.add<TreeCell>("Cell", 0, true);
    treeCell.onClick([](TreeCell&, bool) { ++g_grid_events; });

    FilterBar& filters = root.add<FilterBar>(
        std::vector<FilterField>{FilterField("Role", std::vector<std::string>{"A", "B"})});
    filters.onChange([](FilterBar&) { ++g_grid_events; });

    PathBar& pathBar = root.add<PathBar>(std::vector<std::string>{"C:", "Users"});
    pathBar.onClick([](PathBar&, const PathBarResult&) { ++g_grid_events; });
    MenuItem& pathMenuItem = pathBar.add<PathBarMenu>(0).add<MenuItem>("Child");
    pathMenuItem.onClick([](MenuItem&) { ++g_grid_events; });

    FileBrowser& browser = root.add<FileBrowser>(".", FileBrowserOptions().height(Size::px(120)));
    browser.onChange([](FileBrowser&, const FileBrowserResult&) { ++g_grid_events; });

    FilePicker& picker = root.add<FilePicker>(FilePickerOptions().title("Open"));
    picker.onPick([](FilePicker&, const std::string&) { ++g_grid_events; });

    /* ---- Planning & scheduling category (batch 14) -------------------- */
    Kanban& kanban = root.add<Kanban>("board");
    kanban.onMove([](Kanban&, const KanbanMove&) { ++g_plan_events; });
    KanbanColumn& kcol = kanban.add<KanbanColumn>("Todo", 1);
    kcol.onAdd([](KanbanColumn&) { ++g_plan_events; });
    KanbanCard& kcard = kcol.add<KanbanCard>(7);
    kcard.add<Label>("card");
    kcard.onClick([](KanbanCard&) { ++g_plan_events; });

    WeekCalendar& week = root.add<WeekCalendar>(
        "week", std::vector<CalEvent>{CalEvent("Standup", 0, 9.0f, 9.5f)},
        Date::today(), WeekOptions().height(Size::px(120)));
    week.onClick([](WeekCalendar&, int) { ++g_plan_events; });

    Gantt& gantt = root.add<Gantt>(
        "gantt", std::vector<GanttTask>{GanttTask("Build", 0, 2)},
        Date::today(), 5, GanttOptions().height(Size::px(120)));
    gantt.onClick([](Gantt&, int) { ++g_plan_events; });

    Checklist& checklist = root.add<Checklist>(
        "setup", std::vector<CheckStep>{CheckStep("Install", "desc", "Go")});
    checklist.onAction([](Checklist&, int) { ++g_plan_events; });
    checklist.steps()[0].setDone(true);

    SchedulePicker& schedule = root.add<SchedulePicker>("cron", "0 9 * * *");
    schedule.onChange([](SchedulePicker&, const ScheduleResult&) { ++g_plan_events; });

    root.add<Countdown>("cd", 3600.0, CountdownOptions().compact());
    Counter& counter = root.add<Counter>("cnt", 1234.0, CounterOptions().groupThousands());
    counter.setValue(4321.0);
    root.add<Ticker>("ticker", std::vector<TickerItem>{TickerItem("A", "1", 0.5f)});

    /* ---- App chrome category (batch 15) ------------------------------- */
    Toolbar& toolbar = root.add<Toolbar>(ToolbarOptions().noBorder());
    ToolButton& tool = toolbar.add<ToolButton>("New", "i",
                                               ToolOptions().tooltip("New").shortcut("Ctrl N"));
    tool.onClick([](ToolButton&) { ++g_chrome_events; });
    tool.toggleable();
    toolbar.add<ToolSeparator>();
    toolbar.add<ToolSpacer>();

    StatusBar& status = root.add<StatusBar>(StatusBarOptions().noBorder());
    status.add<StatusText>("Ready", StatusItemOptions().icon("check").tone(Tone::Success));
    StatusItem& statusItem = status.add<StatusItem>("UTF-8", StatusItemOptions().tooltip("Encoding"));
    statusItem.onClick([](StatusItem&) { ++g_chrome_events; });
    status.add<StatusProgress>(0.5f, StatusProgressOptions().label("Load").width(60));
    status.add<StatusSpacer>();

    DocTabs& doctabs = root.add<DocTabs>(
        std::vector<DocTab>{DocTab("a.c"), DocTab("b.c", "", "", true)});
    doctabs.onChange([](DocTabs&, const DocTabsResult&) { ++g_chrome_events; });

    Dockspace& dock = root.add<Dockspace>("dock", DockspaceOptions().height(Size::px(160)));
    DockPanel& panel = dock.add<DockPanel>("Inspector", DockPanelOptions().icon("i"), true);
    panel.add<Label>("panel body");

    UserMenu& user = root.add<UserMenu>("Ada", UserMenuOptions().detail("ada@example.com").status("online"));
    user.add<MenuItem>("Sign out").onClick([](MenuItem&) { ++g_chrome_events; });

    SpeedDial& dial = root.add<SpeedDial>(
        "dial", std::vector<SpeedAction>{SpeedAction("i", "Add"), SpeedAction("i", "Edit")},
        SpeedDialOptions().icon("plus").placement(Placement::TopEnd));
    dial.onClick([](SpeedDial&, int) { ++g_chrome_events; });

    ThemeSwitcher& themeSwitcher = root.add<ThemeSwitcher>(0, true);
    themeSwitcher.onChange([](ThemeSwitcher&, int) { ++g_chrome_events; });
    ThemeToggle& themeToggle = root.add<ThemeToggle>();
    themeToggle.onClick([](ThemeToggle&) { ++g_chrome_events; });

    /* ---- Disclosure & presentation category (batch 16) ---------------- */
    Split& splitView = root.add<Split>("split", SplitOptions().height(Size::px(60)));
    splitView.first().add<Label>("left");
    splitView.second().add<Label>("right");

    Carousel& carousel = root.add<Carousel>(
        "carousel", CarouselOptions().height(60));
    carousel.addSlide().add<Label>("slide1");
    carousel.onChange([](Carousel&, int) { ++g_disclosure_events; });

    CardStack& stack = root.add<CardStack>(
        "deck", CardStackOptions().height(60));
    stack.addCard().add<Label>("card1");
    stack.onFlick([](CardStack&, int) { ++g_disclosure_events; });

    root.add<Spotlight>(SpotlightOptions().height(Size::px(60)))
        .add<Label>("spot");
    root.add<HoverCard>("hover", HoverCardOptions().width(100))
        .add<Label>("hover body");

    ExpandableText& expandText = root.add<ExpandableText>(
        "bio", "long text", ExpandableTextOptions().lines(2));
    expandText.onChange([](ExpandableText&, bool) { ++g_disclosure_events; });

    ExpandableCard& expandCard = root.add<ExpandableCard>(
        "details", ExpandableCardOptions().description("desc"));
    expandCard.add<Label>("body");
    expandCard.onToggle([](ExpandableCard&) { ++g_disclosure_events; });

    Reorder& reorder = root.add<Reorder>("order");
    reorder.addRow().add<Label>("r1");
    reorder.addRow().add<Label>("r2");
    reorder.onChange([](Reorder&) { ++g_disclosure_events; });

    SwipeItem& swipe = root.add<SwipeItem>(
        "mail", std::vector<SwipeAction>(),
        std::vector<SwipeAction>{SwipeAction("trash", "Delete", Tone::Danger)});
    swipe.add<Label>("row");
    swipe.onAction([](SwipeItem&, int) { ++g_disclosure_events; });

    Toc& toc = root.add<Toc>(
        "doc", std::vector<TocItem>{TocItem("One", "one", 0)});
    toc.onChange([](Toc&, int) { ++g_disclosure_events; });

    ConfirmPopover& confirmPop = root.add<ConfirmPopover>(
        "del", ConfirmPopoverOptions().title("Delete?"));
    confirmPop.onConfirm([](ConfirmPopover&) { ++g_disclosure_events; });

    /* ---- More inputs category (batch 17) ------------------------------- */
    InlineEdit& inlineEdit = root.add<InlineEdit>("editable");
    inlineEdit.onChange([](InlineEdit&, const std::string&) { ++g_inputs_events; });

    root.add<Emoji>("smile", 20);
    EmojiPicker& emojiPick = root.add<EmojiPicker>(EmojiPickerOptions().noPreview());
    emojiPick.onPick([](EmojiPicker&, const std::string&) { ++g_inputs_events; });

    SignaturePad& signature = root.add<SignaturePad>(SignatureOptions().height(60));
    signature.onStroke([](SignaturePad&) { ++g_inputs_events; });

    Dropzone& dropzone = root.add<Dropzone>(DropzoneOptions().height(60));
    dropzone.onDrop([](Dropzone&, const std::vector<std::string>&) { ++g_inputs_events; });
    dropzone.onBrowse([](Dropzone&) { ++g_inputs_events; });

    WheelPicker& wheel = root.add<WheelPicker>(
        std::vector<std::string>{"Mon", "Tue", "Wed"}, 0);
    wheel.onChange([](WheelPicker&, int) { ++g_inputs_events; });

    ShortcutRecorder& recorder = root.add<ShortcutRecorder>(
        KeyCombo(Key::K, CUI_MOD_CTRL));
    recorder.onChange([](ShortcutRecorder&, KeyCombo) { ++g_inputs_events; });

    Reactions& reactions = root.add<Reactions>(
        std::vector<Reaction>{Reaction("heart", 3), Reaction("star", 1, true)});
    reactions.onChange([](Reactions&, int) { ++g_inputs_events; });

    Keymap& keymap = root.add<Keymap>(
        std::vector<KeymapBinding>{
            KeymapBinding(KeyCombo(Key::C, CUI_MOD_CTRL), "Copy", 0),
            KeymapBinding(KeyCombo(Key::V, CUI_MOD_CTRL), "Paste", 0)});
    keymap.onClick([](Keymap&, Key) { ++g_inputs_events; });

    /* ---- Capture & custom drawing category (batch 18) ------------------ */
    Canvas& canvas = root.add<Canvas>(Size::fill(), Size::px(60));
    canvas.onPaint([](Canvas&, Frame& f, const Rect& r) {
        f.drawRect(r, Corners::uniform(4), Color::surface());
        ++g_canvas_paints;
    });
    DotDisplay& dotDisplay = root.add<DotDisplay>(
        "12:34", DotDisplayOptions().pitch(4).accent());

    /* ---- Node editor category (batch 19) ------------------------------ */
    NodeEditor& graph = root.add<NodeEditor>(
        "graph", NodeEditorOptions().height(Size::px(140)).minimap(true));
    Node& gnode = graph.add<Node>(101, "Source", 10.0f, 10.0f,
                                  NodeOptions().width(120.0f));
    NodePin& gpin = gnode.add<NodePin>(201, "Out", PinDirection::Output,
                                       PinOptions().type(1));
    gpin.onLinkChange([](NodePin&, bool) { ++g_nodes_events; });
    gnode.onSelectChange([](Node&, bool) { ++g_nodes_events; });
    Node& gnode2 = graph.add<Node>(102, "Sink", 200.0f, 10.0f);
    gnode2.add<NodePin>(202, "In", PinDirection::Input, PinOptions().type(1));
    gnode2.add<NodeContent>().add<Label>("content");
    int gwire = graph.addLink(201, 202);
    int g_created_id = -1;
    graph.onLinkCreated([&](NodeEditor&, int id, int, int) {
        ++g_nodes_events; g_created_id = id;
    });
    graph.onLinkRemoved([](NodeEditor&, int) { ++g_nodes_events; });
    graph.onNodeDeleted([](NodeEditor&, int) { ++g_nodes_events; });
    graph.view().set(3.0f, 4.0f);
    graph.view().setZoom(0.8f);

    /* ---- Motion and text effects category (batch 20) ------------------ */
    ShimmerText& shimmer = root.add<ShimmerText>(
        "thinking", TextFxOptions().speed(1.0f));
    Typewriter& typed = root.add<Typewriter>(
        "typed text", TextFxOptions().speed(100.0f).caret());
    typed.onComplete([](Typewriter&) { ++g_motion_events; });
    TextReveal& reveal = root.add<TextReveal>(
        "revealed text", TextFxOptions().speed(6.0f));
    WordRotate& rotate = root.add<WordRotate>(
        std::vector<std::string>{"one", "two"}, 1.0f);
    NumberRoll& roll = root.add<NumberRoll>(
        "1,234", TextFxOptions().font(FontRole::Display).size(20.0f));
    GradientText& gradient = root.add<GradientText>(
        "gradient", GradientTextOptions().animate());
    Loader& loader = root.add<Loader>(LoaderOptions().style(LoaderStyle::Orbit));
    AnimatedValue& animated = root.add<AnimatedValue>(0.25f);
    animated.setTarget(0.75f);

    /* ---- Media / playback category (batch 21) -------------------------- */
    Waveform& wave = root.add<Waveform>(
        std::vector<float>{0.1f, 0.5f, 0.9f}, 0.2f,
        WaveformOptions().width(Size::px(240.0f)).height(40.0f));
    wave.onSeek([](Waveform&, float) { ++g_media_events; });
    NowPlaying& player = root.add<NowPlaying>(
        NowPlayingState("song", "artist", 10.0f, 200.0f, false),
        NowPlayingOptions().compact());
    player.onAction([](NowPlaying&, int) { ++g_media_events; });
    LevelMeter& levels = root.add<LevelMeter>(
        std::vector<float>{0.5f, 0.6f},
        LevelMeterOptions().length(120.0f).scale());
    levels.onClipCleared([](LevelMeter&) { ++g_media_events; });
    Scrub& gain = root.add<Scrub>("Gain", 0.0f, -60.0f, 12.0f,
        ScrubOptions().step(1.0f).suffix(" dB"));
    gain.onChange([](Scrub&, float) { ++g_media_events; });
    Meter& storage = root.add<Meter>("Storage", 4.0f, 8.0f, "GB");
    Readout& readout = root.add<Readout>("Latency", "42",
        ReadoutOptions().unit("MS").detail("fast"));
    std::vector<float> upDays;
    upDays.push_back(0.99f); upDays.push_back(0.95f);
    std::vector<UptimeService> upServices;
    upServices.push_back(UptimeService("API", upDays));
    Uptime& uptime = root.add<Uptime>(upServices);
    uptime.onHover([](Uptime&, int, int) { ++g_media_events; });

    /* ---- Network / API client tools (batch 22) ------------------------- */
    RequestBar& request = root.add<RequestBar>(
        "https://api.example.com/v1/items?a=1&b=two%20words",
        HttpMethod::Post, 256, RequestBarOptions().width(Size::px(300.0f)));
    request.onRequest([](RequestBar&, const RequestResult&) { ++g_network_events; });
    ResponseStatus& netStatus = root.add<ResponseStatus>(200, 0.12, 512.0);
    std::vector<KvPair> kvRows;
    kvRows.push_back(KvPair("a", "1"));
    kvRows.push_back(KvPair("b", "two words"));
    KeyValueEditor& kv = root.add<KeyValueEditor>(kvRows);
    kv.onChange([](KeyValueEditor&) { ++g_network_events; });

    /* ---- Profiling views (batch 23) ----------------------------------- */
    std::vector<FlameSpan> fspans;
    fspans.push_back(FlameSpan("root", 0.0, 1.0, 0));
    fspans.push_back(FlameSpan("child", 0.2, 0.8, 1));
    FlameGraph& flame = root.add<FlameGraph>(fspans,
        FlameOptions().width(Size::px(300.0f)).height(120.0f));
    flame.onEvent([](FlameGraph&, const FlameResult&) { ++g_profiling_events; });
    std::vector<TraceTrack> ttracks;
    ttracks.push_back(TraceTrack("main"));
    std::vector<TraceSpan> tspans;
    tspans.push_back(TraceSpan("work", 0.1, 0.6, 0, 0));
    TraceViewWidget& trace = root.add<TraceViewWidget>(ttracks, tspans);
    trace.onEvent([](TraceViewWidget&, const TraceResult&) { ++g_profiling_events; });
    std::vector<StackFrame> sframes;
    sframes.push_back(StackFrame("f", "a.cpp", 1, 2));
    StackTrace& callstack = root.add<StackTrace>(sframes);
    callstack.onClick([](StackTrace&, int) { ++g_profiling_events; });
    std::vector<NetRequest> reqs;
    reqs.push_back(NetRequest("/a", "GET", 200, "fetch", 100.0, 0.0));
    Waterfall& waterfall = root.add<Waterfall>(reqs);
    waterfall.onEvent([](Waterfall&, const WaterfallResult&) { ++g_profiling_events; });
    std::vector<double> times;
    times.push_back(1.0); times.push_back(5.0);
    EventTrack& events = root.add<EventTrack>(times, 0.0, 10.0);
    events.onEvent([](EventTrack&, const EventTrackResult&) { ++g_profiling_events; });
    std::vector<HistogramSeries> hseries;
    hseries.push_back(HistogramSeries("info", std::vector<float>{1.0f, 2.0f}, Tone::Info));
    TimeHistogram& thist = root.add<TimeHistogram>(0.0, 60.0, 2, hseries);
    thist.onEvent([](TimeHistogram&, const TimeHistogramResult&) { ++g_profiling_events; });

    /* ---- Code review / version control (batch 24) ---------------------- */
    root.add<MetricCard>("Build", "12s",
        MetricOptions().delta(-1.5f).spark(std::vector<float>{4.0f, 3.0f}));
    std::vector<Diagnostic> diags;
    diags.push_back(Diagnostic(Severity::Error, "bad token", "a.c", 3, 1, "gcc", "E1"));
    ProblemsPanel& problems = root.add<ProblemsPanel>(diags);
    problems.onActivated([](ProblemsPanel&, const ProblemsResult&) { ++g_review_events; });
    std::vector<Commit> commits;
    commits.push_back(Commit("abcd123", "first", "alice", "today", std::string(), -1, -1));
    CommitGraph& commitsView = root.add<CommitGraph>(commits);
    commitsView.onEvent([](CommitGraph&, const CommitGraphResult&) { ++g_review_events; });
    std::vector<CoverageFile> covFiles;
    covFiles.push_back(CoverageFile("src/a.c", 10, 8, 2, 1, 1, 1));
    CoveragePanel& coverage = root.add<CoveragePanel>(covFiles);
    coverage.onActivated([](CoveragePanel&, const CoverageResult&) { ++g_review_events; });
    std::vector<BlameCommit> blameCommits;
    blameCommits.push_back(BlameCommit("abcd123", "alice", "first", 1700000000));
    std::vector<std::string> blameLines;
    blameLines.push_back("int main() {}");
    std::vector<int> blameMap;
    blameMap.push_back(0);
    BlameView& blame = root.add<BlameView>(blameLines, blameMap, blameCommits);
    blame.onEvent([](BlameView&, const BlameResult&) { ++g_review_events; });

    /* ---- Query builder / regex tester (batch 25) ----------------------- */
    std::vector<QueryField> qFields;
    qFields.push_back(QueryField("name", QueryType::Text));
    qFields.push_back(QueryField("level", QueryType::Choice,
                                 std::vector<std::string>{"low", "high"}));
    std::vector<QueryNode> qNodes;
    qNodes.push_back(QueryNode::group(0));
    qNodes.push_back(QueryNode::rule(1, 0, 2, "alpha"));
    QueryBuilder& query = root.add<QueryBuilder>(qFields, qNodes);
    query.onChange([](QueryBuilder&, const QueryResult&) { ++g_query_events; });
    RegexTester& regex = root.add<RegexTester>(std::string("[a-z]+"),
                                               std::string("alpha 123 beta"));
    regex.onChange([](RegexTester&, const RegexTesterResult&) { ++g_query_events; });

    /* ---- Visual editors (batch 26) ------------------------------------- */
    std::vector<CurveKey> curveKeys;
    curveKeys.push_back(CurveKey(0.0f, 0.0f));
    curveKeys.push_back(CurveKey(1.0f, 1.0f));
    CurveEditor& curve = root.add<CurveEditor>(curveKeys,
        CurveEditorOptions().height(120.0f), 4);
    curve.onChange([](CurveEditor&, const CurveEditorResult&) { ++g_visual_events; });
    std::vector<GradientStop> stops;
    stops.push_back(GradientStop(0.0f, Color::rgb(0x000000)));
    stops.push_back(GradientStop(1.0f, Color::rgb(0xFFFFFF)));
    GradientEditor& gradientEditor = root.add<GradientEditor>(stops,
        GradientEditorOptions().height(28.0f), 4);
    gradientEditor.onChange([](GradientEditor&, const GradientEditorResult&) { ++g_visual_events; });
    TimelineTrack track("Take", std::string(), 0, 8, 4);
    track.addKey(CurveKey(0.0f, 0.0f));
    std::vector<TimelineTrack> tlTracks;
    tlTracks.push_back(std::move(track));
    TimelineEditor& timeline = root.add<TimelineEditor>(std::move(tlTracks),
        TimelineEditorOptions().range(0.0f, 2.0f).height(120.0f));
    timeline.onChange([](TimelineEditor&, const TimelineEditorResult&) { ++g_visual_events; });

    /* ---- Developer panels (batch 27) ----------------------------------- */
    std::vector<std::string> smokeStages;
    smokeStages.push_back("build");
    smokeStages.push_back("test");
    std::vector<PipelineJob> smokeJobs;
    smokeJobs.push_back(PipelineJob("compile", 0, JobStatus::Passed, 1.5f));
    smokeJobs.push_back(PipelineJob("unit", 1, JobStatus::Running, 0.5f));
    Pipeline& pipeline = root.add<Pipeline>(smokeStages, smokeJobs,
        PipelineOptions().width(Size::fill()));
    pipeline.onClick([](Pipeline&, const PipelineResult&) { ++g_devpanels_events; });

    std::vector<GraphNode> smokeNodes;
    smokeNodes.push_back(GraphNode("a", "root", Tone::Accent));
    smokeNodes.push_back(GraphNode("b", "leaf", Tone::Teal));
    std::vector<GraphEdge> smokeEdges;
    smokeEdges.push_back(GraphEdge(0, 1));
    GraphView& graphView = root.add<GraphView>(smokeNodes, smokeEdges,
        GraphOptions().width(Size::fill()).height(160.0f));
    graphView.onEvent([](GraphView&, const GraphResult&) { ++g_devpanels_events; });

    std::vector<TestItem> smokeTests;
    smokeTests.push_back(TestItem("suite", 0, JobStatus::Passed, 0.2f));
    smokeTests.push_back(TestItem("case", 1, JobStatus::Failed, 0.1f, "nope"));
    TestExplorer& testExplorer = root.add<TestExplorer>(smokeTests,
        TestExplorerOptions().width(Size::fill()).height(160.0f));
    testExplorer.onEvent([](TestExplorer&, const TestExplorerResult&) { ++g_devpanels_events; });

    std::vector<std::string> smokeEnvs;
    smokeEnvs.push_back("dev");
    smokeEnvs.push_back("prod");
    std::vector<FeatureFlag> smokeFlags;
    FeatureFlag smokeFlag("flag", "desc");
    smokeFlag.setOn(0, true); smokeFlag.setRollout(0, 50);
    smokeFlags.push_back(std::move(smokeFlag));
    FeatureFlags& featureFlags = root.add<FeatureFlags>(smokeFlags, smokeEnvs,
        FeatureFlagsOptions().width(Size::fill()).height(120.0f));
    featureFlags.onChange([](FeatureFlags&, const FeatureFlagsResult&) { ++g_devpanels_events; });

    std::vector<ApiParam> smokeParams;
    smokeParams.push_back(ApiParam("id", "path", "integer", true));
    std::vector<ApiEndpoint> smokeEndpoints;
    smokeEndpoints.push_back(ApiEndpoint("GET", "/items/{id}", "Get item",
                                         "items", false, smokeParams));
    ApiExplorer& apiExplorer = root.add<ApiExplorer>(smokeEndpoints,
        ApiExplorerOptions().width(Size::fill()).height(160.0f));
    apiExplorer.onEvent([](ApiExplorer&, const ApiExplorerResult&) { ++g_devpanels_events; });

    /* ---- Batch 30: dot chart / dock / tile / avatar upload -------------- */
    std::vector<DotSeries> smokeSeries;
    smokeSeries.push_back(DotSeries(std::vector<float>{1.0f, 4.0f, 2.0f}, "v", true));
    DotChart& dotChart = root.add<DotChart>("dots", smokeSeries, 3,
        DotChartOptions().height(140.0f).unit("U"));
    dotChart.onClick([](DotChart&, const DotChartResult&) { ++g_extras_events; });

    Dock& smokeDock = root.add<Dock>("dock", 0.0f, 0.0f);
    smokeDock.add("home", "Home").add("gear", "Settings");
    smokeDock.onClick([](Dock&, int) { ++g_extras_events; });

    ControlTile& smokeTile = root.add<ControlTile>("Wi-Fi", false);
    smokeTile.onChange([](ControlTile&, bool) { ++g_extras_events; });

    AvatarUpload& smokeAvatar = root.add<AvatarUpload>("avatar", "Ada");
    smokeAvatar.onClick([](AvatarUpload&, int) { ++g_extras_events; });

    Card& card = root.add<Card>(10.0f);
    card.add<SecondaryText>("card body");
    Row& row = root.add<Row>(BoxStyle().gap(6));
    row.add<MutedText>("row child");
    row.add<Spacer>();

    /* Drive callbacks directly, the same way a user click would. */
    btn.trigger();       // programmatically fire the click, same as a user click
    link.trigger();      // text category: link callback
    hold.trigger();      // buttons category: fire all click-style callbacks
    split.trigger(0);    // split button main action
    confirm.trigger();
    statusBtn.trigger();
    copy.trigger();
    singleRadio.trigger();
    radio.trigger(1);
    cards.trigger(1);
    chip.trigger(true);
    range.trigger(0.1f, 0.9f);
    rating.trigger(5);
    ruler.trigger(7.0f);
    hist.trigger(0.0f, 2.0f);
    knob.trigger(0.8f);
    fader.trigger(0.3f);
    multi.trigger();
    input.trigger();     // text input callbacks (change + submit)
    area.trigger();
    search.trigger();
    number.trigger();
    tags.trigger();
    otp.trigger();
    money.trigger();
    sel.trigger(1);
    cal.trigger();
    dp.trigger();
    cp.trigger();
    month.trigger();
    rcal.trigger();
    drp.trigger();
    tp.trigger();
    td.trigger();
    tabs.trigger(1);
    nav.trigger();
    crumb.trigger(0);
    pages.trigger(2);
    bar.trigger(1);
    item.trigger();      // menus category: dropdown + context + menu bar items
    ctxItem.trigger();
    fileItem.trigger();
    pop->toggle();       // applied on the next paint, same as a button click
    tour.trigger(TourEvent::Next);
    heat.trigger(1);     // charts category: clicked-mark callbacks
    treemap.trigger(0);
    palette.trigger();   // developer tools: programmatic callbacks
    md.triggerLink("https://example.com");
    editor.trigger();
    diff.trigger(0);
    pf.trigger();
    pi.trigger();
    pb.trigger();
    terminal.triggerCommand("help");
    hex.trigger();
    Frame::diffCompute("a\nb\n", "a\nc\n", 0, hunks, dstats);

    /* Conversation / AI: programmatic callbacks. */
    agent.trigger(1);
    sources.trigger(0);
    cite.trigger();
    response.trigger(ResponseAction::Copy);
    prompts.trigger(1);
    models.trigger(1);
    composer.trigger(ComposerAction::Send);
    voice.trigger();
    comment.trigger(CommentAction::Like);

    /* Data grid & files: programmatic callbacks. */
    grid.triggerSort(1, true);
    grid.setSelected(0, true);
    treeCell.trigger();
    filters.trigger();
    pathBar.trigger(0);
    pathMenuItem.trigger();
    browser.trigger();
    picker.trigger("/tmp/file.txt");

    /* Planning & scheduling: programmatic callbacks and cron math. */
    kanban.trigger(KanbanMove(7, 0, 1, 0));
    kcol.trigger();
    kcard.trigger();
    week.trigger(0);
    gantt.trigger(0);
    checklist.trigger(0);
    schedule.trigger();
    std::int64_t cron_next = 0;
    Frame::cronNext("*/5 * * * *", 0, 0, cron_next);

    /* App chrome: programmatic callbacks and layout save/load. */
    tool.trigger();
    statusItem.trigger();
    doctabs.trigger();
    panel.trigger();
    dial.trigger(0);
    themeSwitcher.trigger(1);
    themeToggle.trigger();

    /* Disclosure: programmatic callbacks. */
    splitView.setRatio(0.6f);
    carousel.trigger(1);
    stack.trigger(-1);
    expandText.trigger();
    expandCard.trigger();
    reorder.trigger();
    swipe.trigger(100);
    toc.trigger(0);
    confirmPop.trigger();

    /* More inputs: programmatic callbacks and helper methods. */
    inlineEdit.trigger();
    emojiPick.trigger("smile");
    signature.trigger();
    dropzone.trigger();
    wheel.trigger(2);
    recorder.trigger();
    reactions.trigger(1);
    keymap.trigger(Key::Enter);
    std::string key_name = Frame::keyName(Key::K);
    std::string shortcut_lbl = Frame::keyName(Key::Enter);

    /* Custom drawing: geometry / color helpers / clipboard. */
    Rect r(1.0f, 2.0f, 30.0f, 40.0f);
    bool in_rect = r.contains(5.0f, 5.0f) && !r.contains(50.0f, 5.0f);
    Corners corners = Corners::uniform(4.0f);
    Color blended = Frame::mix(Color::accent(), Color::foreground(), 0.5f);
    Color faded = Frame::alpha(blended, 0.5f);
    Color warm = Frame::oklch(0.7f, 0.1f, 30.0f);
    TextMetrics metrics;
    (void)corners; (void)faded; (void)warm;
    dotDisplay.setText("00:01");

    /* Node editor: programmatic graph events. */
    gnode.trigger(true);
    gpin.trigger(true);
    graph.triggerLinkCreated(202, 203);
    graph.triggerLinkRemoved(gwire);
    graph.triggerNodeDeleted(999);

    /* Motion: programmatic text changes and state assertions. */
    typed.trigger();
    shimmer.setText("done");
    reveal.setText("changed");
    rotate.setWords(std::vector<std::string>{"A", "B"});
    roll.setText("2,345");
    gradient.setText("changed");
    loader.options().style(LoaderStyle::Grid);
    animated.setValue(0.5f);

    /* Media: programmatic callbacks and state assertions. */
    wave.trigger(0.75f);
    player.state().setPlaying(true);
    player.trigger(static_cast<int>(PlayerAction::Toggle) |
                   static_cast<int>(PlayerAction::Seek));
    levels.setLevels(std::vector<float>{0.3f, 0.4f, 0.5f});
    levels.trigger();
    gain.trigger(-6.0f);
    storage.set(5.0f, 8.0f);
    readout.setValue("43");
    uptime.services()[0].days()[0] = 0.98f;
    uptime.trigger(0, 0);

    /* Network: stateless helpers, programmatic events and state. */
    request.setUrl("https://api.example.com/v1/items?a=1&b=two%20words");
    request.trigger(true, false, true);
    netStatus.set(404, 0.05, 128.0);
    kv.trigger();
    std::vector<cui_kv_pair> decoded(8);
    int decoded_count = Frame::urlParams(request.url().c_str(), &decoded[0], 8);
    std::string rebuilt = request.url();
    bool rebuilt_ok = Frame::urlSetParams(rebuilt, &decoded[0], decoded_count);
    std::string reason_404 = Frame::httpReason(404);
    std::string method_name = Frame::httpMethodName(static_cast<int>(HttpMethod::Post));

    /* Profiling: programmatic events, sort helpers and state assertions. */
    flame.trigger();
    flame.spans()[1].setName("renamed");
    flame.setSelected(1);
    trace.trigger();
    callstack.trigger(0);
    waterfall.trigger(0, -1);
    events.times()[0] = 2.0;
    events.trigger();
    thist.series()[0].counts()[0] = 3.0f;
    thist.trigger();
    /* Sorting helpers are static; exercise them on a temporary native array. */
    cui_flame_span sort_spans[2];
    sort_spans[0] = FlameSpan("b", 0.5, 0.9, 1).nativeRef();
    sort_spans[1] = FlameSpan("a", 0.0, 0.4, 0).nativeRef();
    Frame::flameSort(sort_spans, 2);
    cui_trace_span sort_tspans[1];
    sort_tspans[0] = TraceSpan("w", 0.0, 1.0, 0, 0).nativeRef();
    Frame::traceSort(sort_tspans, 1);

    /* Code review: programmatic events and state assertions. */
    problems.diagnostics()[0].setMessage("fixed token");
    problems.trigger();
    commitsView.setSelected(0);
    commitsView.trigger();
    coverage.files()[0].setCounts(10, 9);
    coverage.trigger();
    blame.commits()[0].setSummary("updated");
    blame.trigger();
    MetricOptions metricOpts = MetricOptions().delta(2.0f);
    metricOpts.native();

    /* Query / regex: programmatic events and static helpers. */
    query.nodes()[1].setValue("beta");
    query.trigger();
    regex.setPattern("[0-9]+");
    regex.setFlags(static_cast<int>(RegexFlag::ICase));
    regex.trigger();
    std::string opName = Frame::queryOpName(QueryType::Text, 2);
    std::string querySentence = Frame::queryText(
        &query.fields()[0].native(), 1, &query.nodes()[0].native(), query.count());
    RegexSearchResult regexHit = Frame::regexSearch("[0-9]+", 0, "a1b2", 4, 0);

    /* Visual editors: programmatic events and eval helpers. */
    curve.key(0).setY(0.25f);
    curve.trigger();
    gradientEditor.stop(0).setColor(Color::rgb(0x112233));
    gradientEditor.trigger();
    timeline.setTime(1.0f);
    timeline.trigger();
    float curveValue = curve.eval(1.0f);
    std::uint32_t rampColor = gradientEditor.eval(0.5f).rgbHex();

    pipeline.setSelected(1);
    pipeline.trigger();
    graphView.setSelected(1);
    graphView.trigger();
    testExplorer.trigger();
    featureFlags.flags()[0].setOn(1, true);
    featureFlags.flags()[0].setRollout(1, 75);
    featureFlags.trigger();
    apiExplorer.setSelected(0);
    apiExplorer.trigger();

    dotChart.trigger();
    smokeDock.trigger(1);
    smokeTile.trigger();
    smokeAvatar.trigger();

    /* LogBuffer readback via owned LogLine. */
    LogBuffer smokeLog(16, 1024);
    smokeLog.append(LogLevel::Warn, "careful");
    LogLine smokeLine(LogLevel::Info, 0.0, std::string());
    bool logRead = smokeLog.get(0, smokeLine) &&
                   smokeLine.level() == LogLevel::Warn &&
                   smokeLine.text() == "careful" &&
                   static_cast<int>(smokeLog.lines().size()) == 1;

    /* Retained state rebinding: studio.cpp uses these to repoint the
     * inspector widgets at another object without rebuilding the tree. */
    penum.setValue(1);
    pcolor.setValue(Color::rgb(0x112233));
    pvec.setValue(std::vector<float>{1.0f, 2.0f, 3.0f});
    bool propRebindOk = penum.index() == 1 &&
                        pcolor.value().rgbHex() == 0x112233 &&
                        pvec.value().size() == 3 && pvec.value()[2] == 3.0f;

    /* Mixed mode: the pre-frame hook must run before the widget tree paints,
     * the post-frame hook once per rendered frame. */
    int preFrames = 0;
    int postFrames = 0;
    app.onPreFrame([&](Frame&) { ++preFrames; });

    /* Quit automatically after a few frames. */
    int frames = 0;
    std::uint64_t lastFrameCount = 0;
    bool foundations_ok = false;
    bool injection_ok = false;
    std::string accent_label;
    app.onFrame([&](Frame& f) {
        ++postFrames;
        metrics = f.measureText(FontRole::Medium, 12.0f, "Measure");

        /* ---- Foundations (batch 28): context queries, fonts, theme,
         * localization - all need a live frame, so exercise them here. */
        Font builtin = Font::role(FontRole::Body);
        f.fontSetRole(FontRole::Mono, builtin);
        f.fontAddFallback(builtin, Font::role(FontRole::Icons));
        TextMetrics fm = f.measureText(builtin, 12.0f, "x");
        ThemeStyle theme = f.theme();
        if (theme.valid()) theme.radius(9.0f, 11.0f, 13.0f).motion(1.0f);
        Strings loc;
        loc.months(std::vector<std::string>(12, std::string("M")));
        loc.today("Today");
        f.setStrings(loc);
        Strings got = f.getStrings();
        {
            Frame::IdScope scope = f.idScope("smoke");
            f.pushIdInt(7);
            void* mem = f.state(f.lastId(), 16);
            if (mem) ++g_foundations_events;
        }
        lastFrameCount = f.frameCount();
        accent_label = Frame::accentName(f.accent());
        /* wantsKeyboard()/wantsMouse() are legitimately true here (text inputs
         * in the tree have focus), so call them for coverage but don't assert. */
        (void)f.wantsMouse();
        foundations_ok = builtin.valid() && fm.width() > 0.0f && theme.valid() &&
                         got.today() == "Today" && !accent_label.empty() &&
                         f.frameCount() >= 1 && f.needsRedraw();

        /* ---- Batch 29: input injection / platform services. Inject once
         * on the last frame so synthetic mouse/key events don't disturb the
         * widget tree used by the other assertions. */
        if (frames == 2) {
            f.injectMouseMove(10.0f, 20.0f);
            f.injectMouseButton(MouseButton::Left, true);
            f.injectMouseLeave();
            f.injectScroll(0.0f, 1.0f);
            f.injectKey(Key::A, true, detail::to_c(Mod::Ctrl));
            f.injectKey(Key::A, false, detail::to_c(Mod::Ctrl));
            f.injectText("smoke");
            f.injectFocus(true);
            f.injectFileHover(false, 0.0f, 0.0f);
            std::vector<std::string> paths;
            paths.push_back("a.txt");
            paths.push_back("b.txt");
            f.injectFileDrop(paths, 1.0f, 2.0f);
            f.setClipboard("copied");
            std::string clip = f.getClipboard();
            f.setViewport(640.0f, 480.0f, 1.0f);
            {
                Frame::DisabledScope sc = f.disabledScope(true);
                (void)sc;
            }
            f.stateOnFree(f.lastId(), 0);
            Vec2 sz = app.size();
            injection_ok = clip == "copied" && sz.x() >= 0.0f &&
                           f.droppedFileCount() >= 0 &&
                           static_cast<int>(f.cursor()) >= 0;
        }

        if (++frames >= 3) app.quit();
    });

    int rc = app.run();

    /* Batch 31: headless Context + software renderer (no App, no window). */
    bool embedded_ok = false;
    {
        SoftwareRenderer sw;
        ContextDesc desc;
        desc.theme(Theme::Dark).accent(Accent::Blue);
        if (sw.valid()) desc.renderer(sw.iface());
        Context ctx(desc);
        if (ctx.valid()) {
            ctx.setViewport(320.0f, 240.0f, 1.0f);
            Window headless("smoke");
            Column& hroot = headless.add<Column>(BoxStyle().pad(8).gap(4));
            hroot.add<Label>("headless");
            hroot.add<Button>("go");
            int headlessPre = 0, headlessPost = 0;
            ctx.onPreFrame([&](Frame&) { ++headlessPre; });
            ctx.onFrame([&](Frame&) { ++headlessPost; });
            ctx.paint(headless, 1.0f / 60.0f);
            const cui_draw_data* dd = ctx.drawData();
            embedded_ok = dd != nullptr && dd->width_px == 320 && dd->height_px == 240 &&
                          headlessPre == 1 && headlessPost == 1;
            if (sw.valid() && dd) {
                std::vector<unsigned char> px(320 * 240 * 4, 0);
                sw.setThreads(1);
                sw.render(dd, &px[0], 320, 240, 320 * 4, SwFormat::Bgra);
            }
            Context moved(std::move(ctx));
            embedded_ok = embedded_ok && moved.valid();
        }
    }

    /* Regression: Window is the root container and must fill the viewport.
     * A fill-height Dockspace directly under it has to get real geometry;
     * with a fit-height Window it received 0px height and painted nothing. */
    bool rootFillOk = false;
    {
        Context ctx;
        if (ctx.valid()) {
            ctx.setViewport(480.0f, 320.0f, 1.0f);
            Window filled("filled");
            Canvas& canvas = filled.add<Canvas>(Size::fill(), Size::fill());
            canvas.onPaint([&](Canvas&, Frame&, const Rect& r) {
                rootFillOk = r.h() > 100.0f;
            });
            ctx.paint(filled, 1.0f / 60.0f);
        }
    }

    /* Basic assertions on retained state. */
    bool ok = true;
    if (rc != 0) { std::printf("FAIL: App::run returned %d\n", rc); ok = false; }
    if (g_button_clicks < 1) { std::printf("FAIL: button callback not fired\n"); ok = false; }
    if (link.clicks() < 1) { std::printf("FAIL: link callback not fired\n"); ok = false; }
    if (g_hold_clicks < 1) { std::printf("FAIL: hold button callback not fired\n"); ok = false; }
    if (g_rating != 5) { std::printf("FAIL: rating callback not fired\n"); ok = false; }
    if (!singleRadio.selected()) { std::printf("FAIL: radio did not own its value\n"); ok = false; }
    if (g_input_events < 7) { std::printf("FAIL: input callbacks not fired (%d)\n", g_input_events); ok = false; }
    if (g_last_text != "hello") { std::printf("FAIL: textarea value not propagated\n"); ok = false; }
    if (otp.code() != "1234") { std::printf("FAIL: otp buffer mismatch\n"); ok = false; }
    if (g_select_events < 9) { std::printf("FAIL: select/date callbacks not fired (%d)\n", g_select_events); ok = false; }
    if (sel.selected() != "B") { std::printf("FAIL: select index not propagated\n"); ok = false; }
    if (cal.date().empty()) { std::printf("FAIL: calendar date not initialized\n"); ok = false; }
    if (g_nav_events < 5) { std::printf("FAIL: navigation callbacks not fired (%d)\n", g_nav_events); ok = false; }
    if (!nav.selected()) { std::printf("FAIL: nav item selected state not set\n"); ok = false; }
    if (tabs.index() != 1) { std::printf("FAIL: tabs index not propagated\n"); ok = false; }
    if (g_menu_events < 3) { std::printf("FAIL: menu callbacks not fired (%d)\n", g_menu_events); ok = false; }
    if (item.clicks() < 1) { std::printf("FAIL: menu item click not recorded\n"); ok = false; }
    if (g_tour_events < 1) { std::printf("FAIL: tour callback not fired\n"); ok = false; }
    if (!pop->isOpen()) { std::printf("FAIL: popover toggle not applied\n"); ok = false; }
    if (g_feedback_events < 4) { std::printf("FAIL: feedback callbacks not fired (%d)\n", g_feedback_events); ok = false; }
    if (dlg.isOpen() || sheet.isOpen()) { std::printf("FAIL: dialog/sheet close not applied\n"); ok = false; }
    if (toast.actions() < 1 || !alert.dismissed() || banner.clicks() < 1) {
        std::printf("FAIL: toast/alert/banner state not propagated\n"); ok = false;
    }
    if (g_data_events < 6) { std::printf("FAIL: data callbacks not fired (%d)\n", g_data_events); ok = false; }
    if (acc.isOpen()) { std::printf("FAIL: accordion toggle not balanced\n"); ok = false; }
    if (tree.clicks() < 1 || rowItem.clicks() < 1 || brow.clicks() < 1) {
        std::printf("FAIL: tree/list/table row callbacks not fired\n"); ok = false;
    }
    if (table.sortColumn() != 1 || !table.sortDescending()) {
        std::printf("FAIL: table sort state not propagated\n"); ok = false;
    }
    if (heat.clicks() < 1 || treemap.clicks() < 1 || g_chart_events < 2) {
        std::printf("FAIL: chart click callbacks not fired\n"); ok = false;
    }
    if (treemap.lastIndex() != 0 || heat.lastIndex() != 1) {
        std::printf("FAIL: chart clicked index not propagated\n"); ok = false;
    }
    if (ic.position() != 0.4f) { std::printf("FAIL: image compare position not set\n"); ok = false; }
    if (g_tools_events < 8) { std::printf("FAIL: developer-tools callbacks not fired (%d)\n", g_tools_events); ok = false; }
    if (editor.text().empty()) { std::printf("FAIL: code editor buffer empty\n"); ok = false; }
    if (logs->count() < 1) { std::printf("FAIL: log buffer has no lines\n"); ok = false; }
    if (dstats.hunks < 1) { std::printf("FAIL: diff compute found no hunks\n"); ok = false; }
    if (!igroup.isOpen()) { std::printf("FAIL: inspector group not open\n"); ok = false; }
    if (g_ai_events < 9) { std::printf("FAIL: AI callbacks not fired (%d)\n", g_ai_events); ok = false; }
    if (agent.clicked() != 1 || sources.clicked() != 0 || prompts.clicked() != 1) {
        std::printf("FAIL: AI selected indices not propagated\n"); ok = false;
    }
    if (cite.clicks() < 1 || response.clicks() < 1 || models.clicks() < 1 ||
        voice.clicks() < 1 || comment.clicks() < 1) {
        std::printf("FAIL: AI click state not propagated\n"); ok = false;
    }
    if (models.selected() != 1 || composer.events() < 1 || composer.text() != "hello") {
        std::printf("FAIL: composer/model state not propagated\n"); ok = false;
    }
    if (g_grid_events < 7) { std::printf("FAIL: grid/file callbacks not fired (%d)\n", g_grid_events); ok = false; }
    if (grid.sort().column() != 1 || !grid.sort().descending()) {
        std::printf("FAIL: grid sort state not propagated\n"); ok = false;
    }
    if (!grid.selected(0) || grid.rowCount() != 4) {
        std::printf("FAIL: grid selection/row count not propagated\n"); ok = false;
    }
    if (!treeCell.isOpen() || picker.lastPath() != "/tmp/file.txt") {
        std::printf("FAIL: tree cell / file picker state not propagated\n"); ok = false;
    }
    if (g_plan_events < 7) { std::printf("FAIL: planning callbacks not fired (%d)\n", g_plan_events); ok = false; }
    if (kanban.moves() < 1 || kanban.lastMove().toColumn() != 1) {
        std::printf("FAIL: kanban move not propagated\n"); ok = false;
    }
    if (kcol.adds() < 1 || kcard.clicks() < 1 || week.clicks() < 1 ||
        gantt.clicks() < 1 || checklist.actions() < 1 || schedule.changes() < 1) {
        std::printf("FAIL: planning click/change state not propagated\n"); ok = false;
    }
    if (!checklist.steps()[0].done() || counter.value() != 4321.0 || cron_next == 0) {
        std::printf("FAIL: checklist counter / cron state not propagated\n"); ok = false;
    }
    if (g_chrome_events < 6) { std::printf("FAIL: chrome callbacks not fired (%d)\n", g_chrome_events); ok = false; }
    if (tool.clicks() < 1 || !tool.toggled() || statusItem.clicks() < 1 ||
        doctabs.changes() < 1 || dial.clicks() < 1 || themeToggle.clicks() < 1) {
        std::printf("FAIL: chrome click/change state not propagated\n"); ok = false;
    }
    if (themeSwitcher.mode() != 1 || doctabs.tabs().size() != 2 || panel.isOpen()) {
        std::printf("FAIL: chrome retained state not propagated\n"); ok = false;
    }
    if (g_disclosure_events < 8) { std::printf("FAIL: disclosure callbacks not fired (%d)\n", g_disclosure_events); ok = false; }
    if (carousel.changes() < 1 || stack.flicks() < 1 || expandCard.toggles() < 1 ||
        reorder.changes() < 1 || swipe.changes() < 1 || toc.changes() < 1 ||
        confirmPop.confirmed() < 1) {
        std::printf("FAIL: disclosure click/change state not propagated\n"); ok = false;
    }
    // carousel.index / stack.lastFlick are input pointers CUI rewrites each frame
    // (1 slide clamps index to 0, card stack clears flick) - verify the stable
    // retained fields plus the cumulative counts above instead.
    if (swipe.lastAction() != 100 || toc.active() != 0 || splitView.ratio() != 0.6f) {
        std::printf("FAIL: disclosure retained state not propagated\n"); ok = false;
    }
    if (g_inputs_events < 8) { std::printf("FAIL: more-inputs callbacks not fired (%d)\n", g_inputs_events); ok = false; }
    if (wheel.index() != 2 || wheel.changes() < 1 || recorder.changes() < 1 ||
        reactions.changes() < 1 || keymap.clicks() < 1 || dropzone.clicks() < 1) {
        std::printf("FAIL: more-inputs click/change state not propagated\n"); ok = false;
    }
    if (emojiPick.last() != "smile" || key_name.empty() || shortcut_lbl.empty() ||
        !reactions.items()[1].active()) {
        std::printf("FAIL: more-inputs retained state not propagated\n"); ok = false;
    }
    /* CUI culls off-screen nodes, so a canvas deep in a scroll area does not
     * get its deferred paint callback - verify geometry / measurement here;
     * the visible painter callback is exercised by examples/canvas.cpp. */
    if (!in_rect || metrics.width() <= 0.0f) {
        std::printf("FAIL: custom-drawing geometry/metrics (in_rect=%d mw=%.2f)\n",
                    in_rect ? 1 : 0, metrics.width()); ok = false;
    }
    (void)g_canvas_paints;
    if (dotDisplay.text() != "00:01" || canvas.result().rect().w() <= 0.0f) {
        std::printf("FAIL: custom-drawing retained state not propagated\n"); ok = false;
    }
    if (g_nodes_events < 5 || g_created_id <= 0) {
        std::printf("FAIL: node editor callbacks not fired (%d, id=%d)\n",
                    g_nodes_events, g_created_id); ok = false;
    }
    if (graph.linkCreatedCount() < 1 || graph.linkRemovedCount() < 1 ||
        graph.nodeDeletedCount() < 1) {
        std::printf("FAIL: node editor event counts not propagated\n"); ok = false;
    }
    if (graph.links().size() != 1 || graph.links()[0].from() != 202 ||
        graph.view().zoom() <= 0.0f) {
        std::printf("FAIL: node editor wire/view state not propagated\n"); ok = false;
    }
    if (!graph.removeNode(102) || !graph.links().empty() || graph.childCount() != 1) {
        std::printf("FAIL: node removal did not drop attached wires\n"); ok = false;
    }
    if (g_motion_events < 1 || typed.completions() < 1) {
        std::printf("FAIL: typewriter completion callback not fired\n"); ok = false;
    }
    if (shimmer.text() != "done" || reveal.text() != "changed" ||
        roll.text() != "2,345" || gradient.text() != "changed") {
        std::printf("FAIL: motion text state not propagated\n"); ok = false;
    }
    if (rotate.words().size() != 2 || rotate.words()[0] != "A" ||
        loader.options().native().style != CUI_LOADER_GRID) {
        std::printf("FAIL: word rotate / loader state not propagated\n"); ok = false;
    }
    if (animated.target() != 0.5f || animated.value() < 0.49f || animated.value() > 0.51f) {
        std::printf("FAIL: animated value state not propagated (%.3f)\n", animated.value());
        ok = false;
    }
    if (g_media_events < 5) {
        std::printf("FAIL: media callbacks not fired (%d)\n", g_media_events); ok = false;
    }
    if (wave.progress() != 0.75f || gain.value() != -6.0f ||
        storage.used() != 5.0f || readout.value() != "43") {
        std::printf("FAIL: media widget state not propagated\n"); ok = false;
    }
    if (!player.state().playing() ||
        !hasPlayerAction(static_cast<int>(PlayerAction::Seek) |
                         static_cast<int>(PlayerAction::Toggle), PlayerAction::Seek) ||
        hasPlayerAction(static_cast<int>(PlayerAction::Prev), PlayerAction::Seek)) {
        std::printf("FAIL: media player action/state not propagated\n"); ok = false;
    }
    if (levels.levels().size() != 3 || uptime.services()[0].days()[0] != 0.98f) {
        std::printf("FAIL: media arrays not propagated\n"); ok = false;
    }
    if (g_network_events < 2 || decoded_count != 2 || !rebuilt_ok ||
        reason_404 != "Not Found" || method_name != "POST") {
        std::printf("FAIL: network helpers/callbacks (events=%d decoded=%d rebuilt=%d reason=%s method=%s)\n",
                    g_network_events, decoded_count, rebuilt_ok ? 1 : 0,
                    reason_404.c_str(), method_name.c_str()); ok = false;
    }
    if (request.method() != HttpMethod::Post || netStatus.status() != 404 ||
        kv.count() != 2 || kv.pairs()[1].key() != "b") {
        std::printf("FAIL: network widget state not propagated\n"); ok = false;
    }
    if (g_review_events < 4 || problems.diagnostics()[0].message() != "fixed token" ||
        commitsView.selected() != 0 || coverage.files()[0].native().lines_hit != 9) {
        std::printf("FAIL: code review events/state (events=%d)\n", g_review_events);
        ok = false;
    }
    if (g_query_events < 2 || opName != "contains" || querySentence.empty() ||
        !regexHit.found() || regexHit.match().start() != 1 || regex.pattern() != "[0-9]+") {
        std::printf("FAIL: query/regex helpers/state (events=%d hit=%d)\n",
                    g_query_events, regexHit.found() ? 1 : 0);
        ok = false;
    }
    if (g_visual_events < 3 || curveValue < 0.99f || curveValue > 1.01f ||
        rampColor == 0 || timeline.time() != 1.0f) {
        std::printf("FAIL: visual editor events/eval (events=%d curve=%.3f)\n",
                    g_visual_events, curveValue);
        ok = false;
    }
    if (g_devpanels_events < 5 || pipeline.selected() != 1 ||
        graphView.selected() != 1 || apiExplorer.selected() != 0) {
        std::printf("FAIL: dev panels callbacks/selection (events=%d)\n",
                    g_devpanels_events);
        ok = false;
    }
    if (pipeline.jobs().size() != 2 || pipeline.jobs()[0].status() != JobStatus::Passed ||
        graphView.nodes().size() != 2 || graphView.edges()[0].to() != 1 ||
        testExplorer.items().size() != 2 || !featureFlags.flags()[0].on(0) ||
        featureFlags.flags()[0].rollout(1) != 75 ||
        apiExplorer.endpoints()[0].params().size() != 1) {
        std::printf("FAIL: dev panels retained state not propagated\n");
        ok = false;
    }
    if (!foundations_ok || lastFrameCount < 3 || g_foundations_events < 3) {
        std::printf("FAIL: foundations frame/font/theme/locale (ok=%d frames=%llu ev=%d)\n",
                    foundations_ok ? 1 : 0, static_cast<unsigned long long>(lastFrameCount),
                    g_foundations_events);
        ok = false;
    }
    if (!injection_ok) {
        std::printf("FAIL: batch 29 input injection / services\n");
        ok = false;
    }
    if (g_extras_events < 4 || !logRead ||
        smokeTile.on() != true || smokeDock.selected() != 1 ||
        smokeAvatar.clicks() < 1 || dotChart.clicks() < 1) {
        std::printf("FAIL: batch 30 extras callbacks/readback (events=%d log=%d)\n",
                    g_extras_events, logRead ? 1 : 0);
        ok = false;
    }
    if (!embedded_ok) {
        std::printf("FAIL: batch 31 headless context / software renderer\n");
        ok = false;
    }
    if (!rootFillOk) {
        std::printf("FAIL: Window root does not fill viewport\n");
        ok = false;
    }
    if (!propRebindOk) {
        std::printf("FAIL: inspector setValue() did not rebind retained state\n");
        ok = false;
    }
    if (preFrames != frames || postFrames != frames || preFrames > postFrames) {
        std::printf("FAIL: mixed-mode frame hooks (pre=%d post=%d frames=%d)\n",
                    preFrames, postFrames, frames);
        ok = false;
    }
    if (win.childCount() == 0) { std::printf("FAIL: window has no children\n"); ok = false; }
    if (frames < 3) { std::printf("FAIL: fewer than 3 frames rendered\n"); ok = false; }

    std::printf("%s: frames=%d clicks=%d backend=%s\n",
                ok ? "SMOKE PASS" : "SMOKE FAIL", frames, g_button_clicks,
                app.backend() ? app.backend() : "none");
    return ok ? 0 : 1;
}
