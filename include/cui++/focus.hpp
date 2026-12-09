/*
 * CUI++ - Focus manager
 * ---------------------
 * CUI owns the visual focus ring and keyboard handling. This header adds a
 * retained-tree view of focus: traversal order, current widget, semantic
 * callbacks and accessible metadata. It does not take over CUI's focus state.
 */
#ifndef CUIPLUS_FOCUS_HPP
#define CUIPLUS_FOCUS_HPP

#include "widget.hpp"

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace cuiplus {

class FocusManager {
public:
    typedef std::function<void(Widget*, Widget*)> Change;

    FocusManager() : root_(nullptr), index_(nposValue()) {}

    static std::size_t nposValue() { return static_cast<std::size_t>(-1); }

    void attach(Container& root) { root_ = &root; rebuild(); }
    void detach() { clear(); root_ = nullptr; order_.clear(); }

    void rebuild() {
        order_.clear();
        if (root_) root_->collectFocusable(order_);
        clamp();
    }

    std::size_t count() const { return order_.size(); }
    Widget* current() const { return index_ < order_.size() ? order_[index_] : nullptr; }

    Widget* at(std::size_t i) const { return i < order_.size() ? order_[i] : nullptr; }

    /* Focus a widget that is already in the traversal order. */
    bool focus(Widget* w) {
        if (!w) return false;
        if (index_ >= order_.size()) rebuild();
        for (std::size_t i = 0; i < order_.size(); ++i) {
            if (order_[i] == w) { setIndex(i); return true; }
        }
        return false;
    }

    bool focusById(const std::string& id) {
        if (index_ >= order_.size()) rebuild();
        for (std::size_t i = 0; i < order_.size(); ++i) {
            if (order_[i]->id() == id) { setIndex(i); return true; }
        }
        return false;
    }

    void focusNext(bool wrap = true) {
        if (order_.empty()) { rebuild(); if (order_.empty()) return; }
        if (index_ == nposValue()) { setIndex(0); return; }
        if (index_ + 1 < order_.size()) setIndex(index_ + 1);
        else if (wrap) setIndex(0);
        else clear();
    }

    void focusPrev(bool wrap = true) {
        if (order_.empty()) { rebuild(); if (order_.empty()) return; }
        if (index_ == nposValue()) { setIndex(order_.size() - 1); return; }
        if (index_ > 0) setIndex(index_ - 1);
        else if (wrap) setIndex(order_.size() - 1);
        else clear();
    }

    void clear() {
        Widget* old = current();
        if (old) old->setFocused(false);
        index_ = nposValue();
        if (old && onChange_) onChange_(nullptr, old);
    }

    FocusManager& onChange(Change cb) { onChange_ = std::move(cb); return *this; }

private:

    void clamp() {
        if (index_ != nposValue() && index_ >= order_.size()) index_ = nposValue();
    }

    void setIndex(std::size_t i) {
        if (i >= order_.size() || i == index_) return;
        Widget* old = current();
        if (old) old->setFocused(false);
        index_ = i;
        Widget* now = current();
        if (now) { now->setFocused(true); now->requestFocus(); }
        if (onChange_) onChange_(now, old);
    }

    Container* root_;
    std::vector<Widget*> order_;
    std::size_t index_;
    Change onChange_;
};

} // namespace cuiplus

#endif // CUIPLUS_FOCUS_HPP
