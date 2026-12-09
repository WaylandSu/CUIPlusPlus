/*
 * CUI++ - layout containers
 * -------------------------
 * Column / Row / Card / ScrollView own children and reproduce CUI's scoped
 * layout with RAII (BoxScope / ScrollScope), so no begin/end can be forgotten.
 */
#ifndef CUIPLUS_LAYOUT_HPP
#define CUIPLUS_LAYOUT_HPP

#include "widget.hpp"

namespace cuiplus {

/* A vertical stack: cui_column(...) { children } */
class Column : public Container {
public:
    explicit Column(BoxStyle style = BoxStyle()) : style_(std::move(style)) {}
    void paint(Frame& f) override {
        BoxScope scope(f.native(), style_.native(), CUI_COLUMN);
        paintChildren(f);
    }
    Column& style(BoxStyle v) { style_ = std::move(v); return *this; }
private:
    BoxStyle style_;
};

/* A horizontal stack: cui_row(...) { children } */
class Row : public Container {
public:
    explicit Row(BoxStyle style = BoxStyle()) : style_(std::move(style)) {}
    void paint(Frame& f) override {
        BoxScope scope(f.native(), style_.native(), CUI_ROW);
        paintChildren(f);
    }
    Row& style(BoxStyle v) { style_ = std::move(v); return *this; }
private:
    BoxStyle style_;
};

/* A generic box; BoxStyle::direction() selects column / row / stack / grid. */
class Box : public Container {
public:
    explicit Box(BoxStyle style = BoxStyle())
        : style_(std::move(style)), dir_(LayoutDirection::Column) {}
    void paint(Frame& f) override {
        BoxScope scope(f.native(), style_.native(), detail::to_c(dir_));
        paintChildren(f);
    }
    Box& direction(LayoutDirection v) { dir_ = v; return *this; }
protected:
    BoxStyle style_;
private:
    LayoutDirection dir_;
};

/* Flex container: a row or column with wrapping and distribution options.
 * Constraints go on BoxStyle (min/max size, width/height Size). */
class Flex : public Box {
public:
    explicit Flex(LayoutDirection dir = LayoutDirection::Row,
                  BoxStyle style = BoxStyle())
        : Box(std::move(style)) { direction(dir); }
};

/* Grid container: fixed column count or CUI's auto-fit min column width. */
class Grid : public Box {
public:
    explicit Grid(int columns, BoxStyle style = BoxStyle())
        : Box(std::move(style)) {
        styleRef().columns(columns);
        direction(LayoutDirection::Grid);
    }
    explicit Grid(float minColumnWidth, BoxStyle style = BoxStyle())
        : Box(std::move(style)) {
        styleRef().minColumnWidth(minColumnWidth);
        direction(LayoutDirection::Grid);
    }
    Grid& gap(float v) { styleRef().gap(v); return *this; }
    Grid& columns(int v) { styleRef().columns(v); return *this; }
    Grid& minColumnWidth(float v) { styleRef().minColumnWidth(v); return *this; }
private:
    BoxStyle& styleRef() { return style_; }
};

/* Overlapping children, painted in insertion order. */
class Stack : public Box {
public:
    explicit Stack(BoxStyle style = BoxStyle()) : Box(std::move(style)) {
        direction(LayoutDirection::Stack);
    }
};

/* A bordered surface card. */
class Card : public Container {
public:
    explicit Card(float pad = 20.0f, bool muted = false, bool selected = false)
        : pad_(pad), muted_(muted), selected_(selected) {}

    void paint(Frame& f) override {
        cui_card_opts o = cui_card_opts();
        o.pad = pad_;
        o.muted = muted_;
        o.selected = selected_;
        cui_card_begin(f.native(), &o);
        paintChildren(f);
        cui_card_end(f.native());
    }

    Card& setPad(float v)      { pad_ = v; return *this; }
    Card& setMuted(bool v)     { muted_ = v; return *this; }
    Card& setSelected(bool v)  { selected_ = v; return *this; }

private:
    float pad_;
    bool muted_, selected_;
};

/* Connected buttons: cui_button_group_begin/end via RAII. Put Buttons
 * (or any button-like widgets) between begin and end. */
class ButtonGroup : public Container {
public:
    void paint(Frame& f) override {
        ButtonGroupScope scope(f.native());
        paintChildren(f);
    }
};

/* A scrollable region. */
class ScrollView : public Container {
public:
    explicit ScrollView(BoxStyle size = BoxStyle()) : size_(std::move(size)) {}

    void paint(Frame& f) override {
        cui_scroll_opts o = cui_scroll_opts();
        o.width = size_.native().width;
        o.height = size_.native().height;
        o.pad = size_.native().pad;
        o.gap = size_.native().gap;
        o.fade_edges = true;
        ScrollScope scope(f.native(), o);
        paintChildren(f);
    }

private:
    BoxStyle size_;
};

} // namespace cuiplus

#endif // CUIPLUS_LAYOUT_HPP
