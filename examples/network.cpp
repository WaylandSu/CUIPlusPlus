/*
 * CUI++ example - Network / API client tools
 * ------------------------------------------
 * Request bar (method + URL + Send/Cancel), response status, key-value editor
 * for headers, and URL query <-> key-value pairs conversion helpers.
 */
#include <cui++/cui++.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cuiplus;

int main() {
    App app(AppConfig()
                .title("CUI++ - Network tools")
                .size(860, 760)
                .accent(Accent::Blue));

    Window& win = app.window();
    Column& root = win.add<Column>(
        BoxStyle().pad(20).gap(10).width(Size::fill()).scrollY(true));

    root.add<Heading>("Network / API client tools", 1);
    root.add<SecondaryText>(
        "Press Send or Enter in the URL to start a request; toggle loading to Cancel.");
    Label& status = root.add<Label>("No request sent yet");

    /* ---- request bar --------------------------------------------------- */
    root.add<Heading>("Request", 3);
    RequestBar& bar = root.add<RequestBar>(
        "https://api.example.com/v1/items?limit=10&q=hello%20world",
        HttpMethod::Get, 512, RequestBarOptions().width(Size::fill()));
    bar.onRequest([&](RequestBar& b, const RequestResult& r) {
        if (r.cancel()) { status.setText("Request cancelled"); return; }
        if (!r.send()) return;
        char msg[160];
        std::snprintf(msg, sizeof msg, "%s %s",
                      Frame::httpMethodName(static_cast<int>(b.method())).c_str(),
                      b.url().c_str());
        status.setText(msg);
    });

    Row& toggles = root.add<Row>(BoxStyle().gap(8));
    bool loading = false;
    toggles.add<Button>("Toggle loading", ButtonStyle::Outline).onClick([&](Button&) {
        loading = !loading;
        bar.options().loading(loading);
        status.setText(loading ? "Request in flight - button is Cancel"
                               : "Ready to send");
    });

    /* ---- response ------------------------------------------------------ */
    root.add<Heading>("Response", 3);
    ResponseStatus& resp = root.add<ResponseStatus>(0, -1.0, -1.0);
    root.add<Button>("Show 200 OK", ButtonStyle::Outline).onClick([&](Button&) {
        resp.set(200, 0.134, 2048.0);
        status.setText(std::string("200 - ") + Frame::httpReason(200));
    });
    root.add<Button>("Show 404", ButtonStyle::Outline).onClick([&](Button&) {
        resp.set(404, 0.042, 128.0);
        status.setText(std::string("404 - ") + Frame::httpReason(404));
    });

    /* ---- query parameter table ---------------------------------------- */
    root.add<Heading>("Query parameters", 3);
    std::vector<KvPair> params;
    cui_kv_pair native[8];
    int count = Frame::urlParams(bar.url().c_str(), native, 8);
    for (int i = 0; i < count; ++i) {
        KvPair p(native[i].key, native[i].value, native[i].enabled, native[i].secret);
        params.push_back(p);
    }
    KeyValueEditor& editor = root.add<KeyValueEditor>(params,
        KvEditorOptions().keyPlaceholder("param").valuePlaceholder("value"));
    editor.onChange([&](KeyValueEditor&) {
        std::string url = bar.url();
        std::vector<KvPair> rows = editor.pairs();
        std::vector<cui_kv_pair> kv;
        for (std::size_t i = 0; i < rows.size(); ++i)
            kv.push_back(rows[i].nativeRef());
        if (Frame::urlSetParams(url, kv.empty() ? nullptr : &kv[0],
                                static_cast<int>(kv.size()))) {
            bar.setUrl(url);
            status.setText("URL query updated from table");
        } else {
            status.setText("URL too small for all parameters");
        }
    });

    /* ---- headers table ------------------------------------------------- */
    root.add<Heading>("Headers", 3);
    std::vector<KvPair> headers;
    headers.push_back(KvPair("Accept", "application/json"));
    headers.push_back(KvPair("Authorization", "secret-token", true, true));
    root.add<KeyValueEditor>(headers);

    return app.run();
}
