/*
 * CUI++ - App: application + event loop wrapper around cui_app
 * -------------------------------------------------------------
 * Two ways to drive the loop, both supported:
 *
 *  1) Retained object tree (recommended, the CUI++ way):
 *       cuiplus::App app(cuiplus::AppConfig().title("Demo").size(640, 480));
 *       auto& win = app.window();
 *       win.add<cuiplus::Heading>("Hello").level...;
 *       return app.run();
 *
 *  2) Per-frame callback (for porting existing immediate-mode code):
 *       app.onFrame([](cuiplus::Frame& f){ ... });
 *       return app.run();
 *
 * Both styles can be mixed: onPreFrame is invoked before the retained tree
 * (for state that must affect the current frame), onFrame once per frame
 * after the retained tree has painted (for reading back widget state).
 */
#ifndef CUIPLUS_APP_HPP
#define CUIPLUS_APP_HPP

#include "window.hpp"
#include "frame.hpp"
#include "focus.hpp"

#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

namespace cuiplus {

class App {
public:
    typedef std::function<void(Frame&)> FrameCallback;

    explicit App(AppConfig config = AppConfig())
        : config_(std::move(config)), app_(nullptr),
          window_(config_.appTitle()), preFrameCb_(), frameCb_(), running_(false),
          focus_() {
        focus_.attach(window_);
    }

    ~App() { destroy(); }

    App(const App&) = delete;
    App& operator=(const App&) = delete;

    /* ---------------- installation / setup ---------------------------- */
    Window& window() { return window_; }
    const Window& window() const { return window_; }

    /* Retained-tree focus semantics (CUI still owns the visual focus ring). */
    FocusManager& focus() { return focus_; }
    const FocusManager& focus() const { return focus_; }

    /* Immediate hook before the retained tree: use it when the callback must
     * affect what the widgets paint on this very frame. */
    App& onPreFrame(FrameCallback cb) { preFrameCb_ = std::move(cb); return *this; }

    /* Immediate hook after the retained tree: convenient for reading back
     * state written by widgets during paint. */
    App& onFrame(FrameCallback cb) { frameCb_ = std::move(cb); return *this; }

    /* Thread-safe: queue a callback to run on the UI thread next frame,
     * before the retained tree paints. Safe to call from worker threads. */
    typedef FrameCallback DispatchCallback;
    App& dispatch(DispatchCallback cb) {
        std::lock_guard<std::mutex> lock(dispatchMutex_);
        dispatchQueue_.push_back(std::move(cb));
        return *this;
    }

    App& title(std::string v) {
        config_.title(std::move(v));
        window_.setTitle(config_.appTitle());
        if (app_) cui_app_set_title(app_, config_.appTitle().c_str());
        return *this;
    }

    const AppConfig& config() const { return config_; }

    /* --------------------------- run loop ----------------------------- */
    int run() {
        if (running_) return 0;
        cui_app_desc desc = config_.native();
        app_ = cui_app_create(&desc);
        if (!app_) return 1;
        backend_name_ = cui_app_backend(app_) ? cui_app_backend(app_) : "none";
        running_ = true;

        while (cui_app_frame(app_)) {
            Frame frame(cui_app_ui(app_));
            /* Apply localization each frame: CUI keeps the table pointer, so
             * the App-owned Strings object is the natural lifetime owner. */
            frame.setStrings(strings_);
            focus_.rebuild();
            if (frame.keyPressed(detail::to_c(Key::Tab))) {
                if (frame.keyMods() & static_cast<int>(Mod::Shift)) focus_.focusPrev();
                else focus_.focusNext();
            }
            drainDispatch(frame);
            if (preFrameCb_) preFrameCb_(frame); // immediate, before the tree
            window_.paint(frame);                // retained widget tree
            if (frameCb_) frameCb_(frame);       // immediate, after the tree
        }

        running_ = false;
        destroy();
        return 0;
    }

    /* --------------------- runtime controls --------------------------- */
    void quit() { if (app_) cui_app_quit(app_); }
    bool running() const { return running_; }
    cui_app* native() const { return app_; }
    const char* backend() const { return backend_name_.empty() ? "none" : backend_name_.c_str(); }
    void setTheme(Theme t)  { if (app_) cui_set_theme(cui_app_ui(app_), detail::to_c(t)); }
    void setAccent(Accent a){ if (app_) cui_set_accent(cui_app_ui(app_), detail::to_c(a)); }
    Theme themeMode() const {
        return app_ ? detail::theme_from(cui_get_theme_mode(cui_app_ui(app_))) : config_.native().theme
                        == CUI_THEME_DARK ? Theme::Dark : Theme::Light;
    }
    Accent accent() const {
        return app_ ? detail::accent_from(cui_get_accent(cui_app_ui(app_)))
                    : detail::accent_from(config_.native().accent);
    }
    bool isSoftwareRenderer() const { return app_ ? cui_app_is_software(app_) : false; }
    void* nativeWindow() const { return app_ ? cui_app_native_window(app_) : nullptr; }
    void setSize(int w, int h) { if (app_) cui_app_set_size(app_, w, h); }
    /* Current window size in pixels (1x logical units). */
    Vec2 size() const {
        cui_vec2 s = app_ ? cui_app_size(app_) : cui_vec2();
        return Vec2(s.x, s.y);
    }
    void followSystemTheme(bool v) { if (app_) cui_app_follow_system_theme(app_, v); }
    static bool openUrl(const std::string& url) { return cui_app_open_url(url.c_str()); }

    /* Native file dialog (blocks until the user picks or cancels). CUI++
     * copies the path into std::string; returns false on cancel. */
    bool fileDialog(const FileDialogOptions& opts, std::string& out) const {
        if (!app_) return false;
        std::vector<char> buf(1024, '\0');
        bool ok = cui_app_file_dialog(app_, &opts.native(), &buf[0], buf.size());
        if (ok) out.assign(&buf[0]);
        return ok;
    }
    bool screenshot(void* rgba, int w, int h) const {
        return app_ ? cui_app_screenshot(app_, rgba, w, h) : false;
    }

    /* Localization: App owns the table so it stays valid for every frame.
     * Passing an empty table restores English (CUI's default). */
    void setStrings(Strings s) { strings_ = std::move(s); }
    void clearStrings() { strings_ = Strings(); }

    /* Turn all motion effects off/on (they snap to their final state). */
    void setReducedMotion(bool v) {
        if (app_) cui_set_reduced_motion(cui_app_ui(app_), v);
    }

private:
    void drainDispatch(Frame& frame) {
        std::deque<DispatchCallback> local;
        {
            std::lock_guard<std::mutex> lock(dispatchMutex_);
            local.swap(dispatchQueue_);
        }
        while (!local.empty()) {
            DispatchCallback cb = std::move(local.front());
            local.pop_front();
            if (cb) cb(frame);
        }
    }

    void destroy() {
        if (app_) {
            cui_app_destroy(app_);
            app_ = nullptr;
        }
    }

    AppConfig config_;
    cui_app* app_;
    Window window_;
    FrameCallback preFrameCb_;
    FrameCallback frameCb_;
    bool running_;
    std::string backend_name_;
    Strings strings_;
    FocusManager focus_;
    std::deque<DispatchCallback> dispatchQueue_;
    std::mutex dispatchMutex_;
};

/* --------------------------------------------------------------------- */
/* Convenience: run a single App in one expression                        */
/* --------------------------------------------------------------------- */
inline int run(App& app) { return app.run(); }

} // namespace cuiplus

#endif // CUIPLUS_APP_HPP
