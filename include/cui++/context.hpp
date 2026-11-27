/*
 * CUI++ - embedded context and renderers (batch 31)
 * --------------------------------------------------
 * Drive CUI without App: create a cui_ctx yourself, pump frames from a Qt
 * paint event, a game loop or any custom main loop, and render the resulting
 * draw data with the built-in software or OpenGL renderer.
 *
 * Header-only, pure C++11. The C renderer ifaces (cui_renderer_iface,
 * cui_allocator) are plain value structs; any user data they point to must
 * outlive the Context that uses them.
 */
#ifndef CUIPLUS_CONTEXT_HPP
#define CUIPLUS_CONTEXT_HPP

#include "types.hpp"
#include "frame.hpp"
#include "window.hpp"

#include <cui/cui_render.h>

namespace cuiplus {

namespace detail {
inline cui_sw_format to_c(SwFormat v) {
    return v == SwFormat::Bgra ? CUI_SW_BGRA : CUI_SW_RGBA;
}
} // namespace detail

/* --------------------------------------------------------------------- */
/* Context - RAII owner of a headless cui_ctx (cui_create / cui_destroy)   */
/* --------------------------------------------------------------------- */
/* A Context is independent of App. Construct one with a ContextDesc that
 * carries a renderer iface, then call beginFrame/endFrame around your widget
 * tree. Use frame() to obtain a Frame for retained widgets or immediate code. */
class Context {
public:
    explicit Context(const ContextDesc& desc = ContextDesc()) {
        cui_ctx_desc d = desc.native();
        ctx_ = cui_create(&d);
    }
    ~Context() { if (ctx_) cui_destroy(ctx_); }

    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;

    /* Move-only so a Context can be returned from a factory. */
    Context(Context&& other) : ctx_(other.ctx_) { other.ctx_ = nullptr; }
    Context& operator=(Context&& other) {
        if (this != &other) {
            if (ctx_) cui_destroy(ctx_);
            ctx_ = other.ctx_;
            other.ctx_ = nullptr;
        }
        return *this;
    }

    bool valid() const { return ctx_ != nullptr; }
    cui_ctx* native() const { return ctx_; }

    /* ---------- frame lifecycle --------------------------------------- */
    void beginFrame(float dt) { cui_begin_frame(ctx_, dt); }
    void endFrame()           { cui_end_frame(ctx_); }
    Frame frame() const       { return Frame(ctx_); }

    /* Convenience: paint one full frame of a retained widget tree. */
    void paint(Window& window, float dt) {
        cui_begin_frame(ctx_, dt);
        Frame f(ctx_);
        if (onPreFrame_) onPreFrame_(f);
        window.paint(f);
        if (onFrame_) onFrame_(f);
        cui_end_frame(ctx_);
    }

    /* Optional immediate hooks: onPreFrame runs before the retained tree,
     * onFrame after it. Both can be mixed with the tree in the same frame. */
    void onPreFrame(std::function<void(Frame&)> cb) { onPreFrame_ = std::move(cb); }
    void onFrame(std::function<void(Frame&)> cb) { onFrame_ = std::move(cb); }

    /* ---------- renderer / viewport ------------------------------------ */
    void setRenderer(cui_renderer_iface r)      { cui_set_renderer(ctx_, &r); }
    void setViewport(float w, float h, float scale) { cui_set_viewport(ctx_, w, h, scale); }
    cui_vec2 viewportSize() const               { return cui_viewport_size(ctx_); }
    float dpiScale() const                      { return cui_dpi_scale(ctx_); }

    /* ---------- frame queries (mirror Frame, for non-frame code) ------- */
    bool needsRedraw() const     { return cui_needs_redraw(ctx_); }
    float nextWakeup() const     { return cui_next_wakeup(ctx_); }
    void requestRedraw()         { cui_request_redraw(ctx_); }
    void requestWakeup(float s)  { cui_request_wakeup(ctx_, s); }
    const cui_draw_data* drawData() const { return cui_get_draw_data(ctx_); }

private:
    cui_ctx* ctx_ = nullptr;
    std::function<void(Frame&)> onPreFrame_;
    std::function<void(Frame&)> onFrame_;
};

/* --------------------------------------------------------------------- */
/* SoftwareRenderer - render draw data into a 32-bit pixel buffer          */
/* --------------------------------------------------------------------- */
/* Portable, GPU-free renderer: useful for headless tests, screenshots,
 * servers and as a fallback. Feed its iface() into ContextDesc::renderer(). */
class SoftwareRenderer {
public:
    SoftwareRenderer() : r_(cui_sw_create()) {}
    ~SoftwareRenderer() { if (r_) cui_sw_destroy(r_); }

    SoftwareRenderer(const SoftwareRenderer&) = delete;
    SoftwareRenderer& operator=(const SoftwareRenderer&) = delete;

    bool valid() const { return r_ != nullptr; }
    cui_sw_renderer* native() const { return r_; }
    cui_renderer_iface iface() const { return cui_sw_iface(r_); }

    /* Render draw data into a pixel buffer; stride is in bytes. */
    void render(const cui_draw_data* dd, void* pixels, int width, int height,
                int stride, SwFormat format = SwFormat::Rgba) const {
        cui_sw_render(r_, dd, pixels, width, height, stride, detail::to_c(format));
    }

    /* Worker threads (1 = single threaded; default = cores up to 8). */
    void setThreads(int n) const { cui_sw_set_threads(r_, n); }

    /* Incremental rendering: only redraw what changed since last call. */
    void setIncremental(bool on) const { cui_sw_set_incremental(r_, on); }

    /* Damage rectangle from the last incremental render (pixels). */
    bool lastDamage(int& x, int& y, int& w, int& h) const {
        return cui_sw_last_damage(r_, &x, &y, &w, &h);
    }
private:
    cui_sw_renderer* r_;
};

/* --------------------------------------------------------------------- */
/* GlRenderer - OpenGL 3.3 / ES 3.0 renderer for an existing GL context     */
/* --------------------------------------------------------------------- */
/* Construct only after a GL context is current. The loader resolves GL
 * functions (wglGetProcAddress, glXGetProcAddress, glfwGetProcAddress, ...). */
class GlRenderer {
public:
    explicit GlRenderer(cui_gl_loader loader) : r_(cui_gl_create(loader)) {}
    ~GlRenderer() { if (r_) cui_gl_destroy(r_); }

    GlRenderer(const GlRenderer&) = delete;
    GlRenderer& operator=(const GlRenderer&) = delete;

    bool valid() const { return r_ != nullptr; }
    cui_gl_renderer* native() const { return r_; }
    cui_renderer_iface iface() const { return cui_gl_iface(r_); }

    /* Draw into the currently bound framebuffer. Set clear=false to compose
     * the UI on top of your own scene. */
    void render(const cui_draw_data* dd, bool clear = true) const {
        cui_gl_render(r_, dd, clear);
    }
    void readPixels(int width, int height, void* rgba) const {
        cui_gl_read_pixels(r_, width, height, rgba);
    }
    bool isSoftware() const { return cui_gl_is_software(r_); }
private:
    cui_gl_renderer* r_;
};

/* Write an RGBA pixel buffer to a PNG file. Returns false on failure. */
inline bool writePng(const char* path, const void* rgba, int width, int height, int stride) {
    return cui_write_png(path, rgba, width, height, stride);
}

} // namespace cuiplus

#endif // CUIPLUS_CONTEXT_HPP
