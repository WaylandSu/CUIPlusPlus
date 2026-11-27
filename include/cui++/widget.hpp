/*
 * CUI++ - Widget base class and container machinery
 * -------------------------------------------------
 * Widgets are retained C++ objects: they keep their own state (labels, toggle
 * values, text buffers, click counts, callbacks). Every frame the App walks
 * the tree and calls paint(Frame&). This is the main value CUI++ adds over
 * plain CUI: no more loose global variables to hold widget state.
 */
#ifndef CUIPLUS_WIDGET_HPP
#define CUIPLUS_WIDGET_HPP

#include "frame.hpp"

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace cuiplus {

class Frame; // defined in frame.hpp

/* --------------------------------------------------------------------- */
/* Allocate a stable, per-widget identity counter                         */
/* --------------------------------------------------------------------- */
inline unsigned nextWidgetId() {
    static unsigned counter = 0;
    return ++counter;
}

/* --------------------------------------------------------------------- */
/* Widget - base class for every control                                  */
/* --------------------------------------------------------------------- */
class Widget {
public:
    Widget() : id_("###cpp" + std::to_string(nextWidgetId())),
               visible_(true), enabled_(true) {}

    virtual ~Widget() {}

    Widget(const Widget&) = delete;
    Widget& operator=(const Widget&) = delete;

    /* Called once per frame by the App (or by a parent container). */
    virtual void paint(Frame& f) = 0;

    /* ---------- common state ---------- */
    const std::string& id() const       { return id_; }
    bool visible() const                { return visible_; }
    bool enabled() const                { return enabled_; }
    void setVisible(bool v)             { visible_ = v; }
    void setEnabled(bool v)             { enabled_ = v; }

protected:
    /* CUI identity trick: "text###id" displays text but keys state on id,
     * so two widgets with the same label never collide. */
    std::string key(const std::string& text) const { return text + id_; }

    std::string id_;
    bool visible_, enabled_;
};

/* --------------------------------------------------------------------- */
/* Container - owns child widgets                                          */
/* --------------------------------------------------------------------- */
class Container : public Widget {
public:
    /* Construct a child of type T in place and return a reference to it. */
    template <typename T, typename... Args>
    T& add(Args&&... args) {
        std::unique_ptr<T> child(new T(std::forward<Args>(args)...));
        T& ref = *child;
        children_.push_back(std::move(child));
        return ref;
    }

    /* Adopt an already-created widget (e.g. make<MyWidget>()). */
    Widget& adopt(std::unique_ptr<Widget> child) {
        Widget& ref = *child;
        children_.push_back(std::move(child));
        return ref;
    }

    std::size_t childCount() const { return children_.size(); }
    void clear() { children_.clear(); }

protected:
    void paintChildren(Frame& f) {
        for (std::size_t i = 0; i < children_.size(); ++i) {
            Widget* c = children_[i].get();
            if (!c->visible()) continue;
            if (!c->enabled()) {
                cui_push_disabled(f.native(), true);
                c->paint(f);
                cui_pop_disabled(f.native());
            } else {
                c->paint(f);
            }
        }
    }

    std::vector<std::unique_ptr<Widget> > children_;
};

/* Convenience factory (C++11 has no std::make_unique). */
template <typename T, typename... Args>
std::unique_ptr<T> make(Args&&... args) {
    return std::unique_ptr<T>(new T(std::forward<Args>(args)...));
}

} // namespace cuiplus

#endif // CUIPLUS_WIDGET_HPP
