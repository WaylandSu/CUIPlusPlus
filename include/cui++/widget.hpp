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

/* Lightweight semantics for keyboard focus and assistive technology.
 * CUI owns the visual focus ring; these flags let CUI++ describe the retained
 * tree without reimplementing CUI's focus handling. */
enum class AccessibleRole {
    None, Button, CheckBox, Radio, TextBox, Slider, ComboBox,
    ListItem, Tab, MenuItem, Link, Generic
};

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
    typedef std::function<void(Widget&, bool)> FocusCallback;

    Widget() : id_("###cpp" + std::to_string(nextWidgetId())),
               visible_(true), enabled_(true), focusable_(false),
               focused_(false), focusRequested_(false),
               role_(AccessibleRole::None), onFocus_() {}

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

    /* ---------- focus / accessibility ---------- */
    Widget& setFocusable(bool v = true) { focusable_ = v; return *this; }
    bool focusable() const              { return focusable_; }
    bool focused() const                { return focused_; }
    void requestFocus()                 { focusRequested_ = true; }
    bool consumeFocusRequest()          { bool v = focusRequested_; focusRequested_ = false; return v; }
    Widget& onFocus(FocusCallback cb)   { onFocus_ = std::move(cb); return *this; }

    Widget& accessibleName(std::string v) { name_ = std::move(v); return *this; }
    const std::string& accessibleName() const { return name_.empty() ? id_ : name_; }
    Widget& accessibleRole(AccessibleRole r) { role_ = r; return *this; }
    AccessibleRole accessibleRole() const { return role_; }

    /* Called only by FocusManager; do not call from application code. */
    void setFocused(bool v) {
        if (focused_ == v) return;
        focused_ = v;
        if (onFocus_) onFocus_(*this, v);
    }

protected:
    /* CUI identity trick: "text###id" displays text but keys state on id,
     * so two widgets with the same label never collide. */
    std::string key(const std::string& text) const { return text + id_; }

    std::string id_;
    bool visible_, enabled_;
    bool focusable_, focused_, focusRequested_;
    std::string name_;
    AccessibleRole role_;
    FocusCallback onFocus_;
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
    Widget* childAt(std::size_t i) { return i < children_.size() ? children_[i].get() : nullptr; }
    const Widget* childAt(std::size_t i) const { return i < children_.size() ? children_[i].get() : nullptr; }
    void clear() { children_.clear(); }

    /* ---------- tree services ---------- */
    Widget* findById(const std::string& id) {
        for (std::size_t i = 0; i < children_.size(); ++i) {
            Widget* c = children_[i].get();
            if (c->id() == id) return c;
            Container* group = dynamic_cast<Container*>(c);
            if (group) { Widget* hit = group->findById(id); if (hit) return hit; }
        }
        return nullptr;
    }

    template <class T>
    T* find(const std::string& id) { return dynamic_cast<T*>(findById(id)); }

    bool remove(Widget* w) {
        if (!w) return false;
        for (std::size_t i = 0; i < children_.size(); ++i) {
            if (children_[i].get() == w) { children_.erase(children_.begin() + i); return true; }
            Container* group = dynamic_cast<Container*>(children_[i].get());
            if (group && group->remove(w)) return true;
        }
        return false;
    }

    bool removeById(const std::string& id) { return remove(findById(id)); }

    bool reparent(Widget* w, Container& to) {
        if (!w || &to == this) return false;
        for (std::size_t i = 0; i < children_.size(); ++i) {
            if (children_[i].get() == w) {
                std::unique_ptr<Widget> p = std::move(children_[i]);
                children_.erase(children_.begin() + i);
                to.adopt(std::move(p));
                return true;
            }
            Container* group = dynamic_cast<Container*>(children_[i].get());
            if (group && group->reparent(w, to)) return true;
        }
        return false;
    }

    void collectFocusable(std::vector<Widget*>& out) {
        for (std::size_t i = 0; i < children_.size(); ++i) {
            Widget* c = children_[i].get();
            if (!c->visible() || !c->enabled()) continue;
            if (c->focusable()) out.push_back(c);
            Container* group = dynamic_cast<Container*>(c);
            if (group) group->collectFocusable(out);
        }
    }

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
