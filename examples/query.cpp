/*
 * CUI++ example - Query builder and regex tester
 * ----------------------------------------------
 * Nested filters with field/operator/value rules, plus a live regular
 * expression tester. Both C APIs edit caller-owned buffers in place; the
 * widgets keep those buffers as members.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Query & Regex")
                .size(820, 760)
                .accent(Accent::Violet));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(10).width(Size::fill()).scrollY(true));

    root.add<Heading>("Query builder & regex tester", 1);
    Label& status = root.add<Label>("Edit the filters or the pattern");

    /* ---- query builder ------------------------------------------------- */
    root.add<Heading>("Issue filters", 3);
    std::vector<QueryField> fields;
    fields.push_back(QueryField("title", QueryType::Text));
    fields.push_back(QueryField("priority", QueryType::Choice,
                                std::vector<std::string>{"low", "normal", "high"}));
    fields.push_back(QueryField("done", QueryType::Bool));

    std::vector<QueryNode> nodes;
    nodes.push_back(QueryNode::group(0, false));          // all of ...
    nodes.push_back(QueryNode::rule(1, 0, 2, "build"));   // title contains "build"
    nodes.push_back(QueryNode::rule(1, 1, 0, "high"));    // priority is high

    QueryBuilder& query = root.add<QueryBuilder>(fields, nodes,
        QueryOptions().width(Size::fill()).maxDepth(3));
    query.onChange([&](QueryBuilder&, const QueryResult&) {
        std::vector<cui_query_field> nf;
        for (std::size_t i = 0; i < query.fields().size(); ++i)
            nf.push_back(query.fields()[i].native());
        std::string text = Frame::queryText(nf.empty() ? nullptr : &nf[0],
            static_cast<int>(nf.size()), &query.nodes()[0].native(), query.count());
        char msg[256];
        std::snprintf(msg, sizeof msg, "Filter: %s", text.c_str());
        status.setText(msg);
    });

    std::vector<std::string> values;
    values.push_back("build UI"); values.push_back("high"); values.push_back("false");
    std::vector<const char*> valuePtrs;
    for (std::size_t i = 0; i < values.size(); ++i) valuePtrs.push_back(values[i].c_str());
    root.add<Button>("Test sample record", ButtonStyle::Secondary).onClick([&](Button&) {
        std::vector<cui_query_field> nf;
        for (std::size_t i = 0; i < query.fields().size(); ++i)
            nf.push_back(query.fields()[i].native());
        bool hit = Frame::queryMatch(nf.empty() ? nullptr : &nf[0],
            static_cast<int>(nf.size()), &query.nodes()[0].native(), query.count(),
            &valuePtrs[0]);
        status.setText(hit ? "Sample record matches" : "Sample record does not match");
    });
    root.add<SecondaryText>(std::string("Text ops: ") + Frame::queryOpName(QueryType::Text, 2) +
                            std::string(" | Number ops: ") + Frame::queryOpName(QueryType::Number, 3));

    /* ---- regex tester -------------------------------------------------- */
    root.add<Heading>("Regular expressions", 3);
    RegexTester& tester = root.add<RegexTester>(
        std::string("(\\w+)@(\\w+)\\.com"),
        std::string("alice@example.com\nbob@example.com\nnot-an-email"),
        RegexTesterOptions().width(Size::fill()).height(160.0f));
    tester.onChange([&](RegexTester&, const RegexTesterResult& r) {
        char msg[160];
        std::snprintf(msg, sizeof msg, "Regex: %s, matches=%d",
                      r.valid() ? "valid" : r.error().c_str(), r.matches());
        status.setText(msg);
    });

    root.add<Button>("Search first match", ButtonStyle::Secondary).onClick([&](Button&) {
        RegexSearchResult r = Frame::regexSearch(tester.pattern().c_str(),
            tester.flags(), tester.text().c_str(), static_cast<int>(tester.text().size()), 0);
        if (!r.found()) { status.setText("No match"); return; }
        char msg[160];
        std::snprintf(msg, sizeof msg, "Match [%d,%d) group1=%s",
                      r.match().start(), r.match().end(),
                      r.match().groups() > 0 ? r.match().groupName(1).c_str() : "-");
        status.setText(msg);
    });

    return app.run();
}
