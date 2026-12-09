/*
 * CUI++ - concrete leaf widgets
 * ------------------------------
 * Each widget owns its state and exposes a C++ callback. Compare with the C
 * hello.c example, where `int clicks` and `bool notifications` live as loose
 * locals in main(); here they live inside the widget objects.
 */
#ifndef CUIPLUS_WIDGETS_HPP
#define CUIPLUS_WIDGETS_HPP

#include "widget.hpp"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace cuiplus {

namespace detail {
/* cStringArray() lives in types.hpp's detail namespace (shared by options). */

/* Fixed-size, NUL-terminated buffer shared by all text entry widgets. */
inline void setBufferText(std::vector<char>& buf, const std::string& v) {
    if (buf.empty()) return;
    std::size_t n = v.size();
    if (n >= buf.size()) n = buf.size() - 1;
    if (n) std::memcpy(&buf[0], v.data(), n);
    buf[n] = '\0';
}
inline std::string bufferText(const std::vector<char>& buf) {
    if (buf.empty()) return std::string();
    const char* p = &buf[0];
    return std::string(p, p + std::strlen(p));
}
} // namespace detail

/* ------------------------------- Text --------------------------------- */
/* CUI 'Text' section (cui.h 517-547).  All display-only text widgets share
 * TextWidgetBase so setText()/text() have one implementation.             */

class TextWidgetBase : public Widget {
public:
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
protected:
    explicit TextWidgetBase(std::string text) : text_(std::move(text)) {}
    std::string text_;
};

/* Fully configurable text: exposes every field of cui_text_opts via
 * TextStyle.  All the convenience widgets below are shortcuts for common
 * CUI presets (heading/label/secondary/muted/code). */
class Text : public TextWidgetBase {
public:
    explicit Text(std::string text, TextStyle style = TextStyle())
        : TextWidgetBase(std::move(text)), style_(style) {}
    void paint(Frame& f) override { f.text(text_, style_); }
    void setStyle(TextStyle v) { style_ = v; }
    TextStyle& style() { return style_; }
private:
    TextStyle style_;
};

class Heading : public TextWidgetBase {
public:
    explicit Heading(std::string text, int level = 1)
        : TextWidgetBase(std::move(text)), level_(level) {}
    void paint(Frame& f) override { f.heading(text_, level_); }
    void setLevel(int v) { level_ = v; }
private:
    int level_;
};

class Label : public TextWidgetBase {
public:
    explicit Label(std::string text) : TextWidgetBase(std::move(text)) {}
    void paint(Frame& f) override { f.label(text_); }
};

class SecondaryText : public TextWidgetBase {
public:
    explicit SecondaryText(std::string text) : TextWidgetBase(std::move(text)) {}
    void paint(Frame& f) override { f.secondary(text_); }
};

class MutedText : public TextWidgetBase {
public:
    explicit MutedText(std::string text) : TextWidgetBase(std::move(text)) {}
    void paint(Frame& f) override { f.muted(text_); }
};

/* Inline code span (monospace, subtle background). */
class Code : public TextWidgetBase {
public:
    explicit Code(std::string text) : TextWidgetBase(std::move(text)) {}
    void paint(Frame& f) override { f.code(text_); }
};

/* Keyboard keycap, e.g. Kbd("Ctrl K"). */
class Kbd : public TextWidgetBase {
public:
    explicit Kbd(std::string keys) : TextWidgetBase(std::move(keys)) {}
    void paint(Frame& f) override { f.kbd(text_); }
};

/* Clickable link.  Returns true on activation in CUI; here it calls onClick. */
class Link : public TextWidgetBase {
public:
    typedef std::function<void(Link&)> Action;

    explicit Link(std::string text) : TextWidgetBase(std::move(text)), clicks_(0) {}
    void paint(Frame& f) override {
        if (f.link(text_)) trigger();
    }
    Link& onClick(Action a) { action_ = std::move(a); return *this; }
    void trigger() {
        ++clicks_;
        if (action_) action_(*this);
    }
    int clicks() const { return clicks_; }
private:
    Action action_;
    int clicks_;
};

/* Lucide icon by name, e.g. Icon("heart", 20).  Unset color follows theme. */
class Icon : public Widget {
public:
    explicit Icon(std::string name, float size = 16.0f, Color color = Color::unset())
        : name_(std::move(name)), size_(size), color_(color) {}
    void paint(Frame& f) override { f.icon(name_.c_str(), size_, color_); }
    void setName(std::string v) { name_ = std::move(v); }
private:
    std::string name_;
    float size_;
    Color color_;
};

/* A text widget backed by a printf-style format, evaluated every frame. */
class FormattedText : public Widget {
public:
    explicit FormattedText(std::string fmt) : fmt_(std::move(fmt)) {}
    void paint(Frame& f) override { f.textf(fmt_.c_str()); }
    void setFormat(std::string v) { fmt_ = std::move(v); }
private:
    std::string fmt_;
};

class Separator : public Widget {
public:
    void paint(Frame& f) override { f.separator(); }
};

class Spacer : public Widget {
public:
    void paint(Frame& f) override { f.spacer(); }
};

/* ------------------------------ Button -------------------------------- */

class Button : public Widget {
public:
    typedef std::function<void(Button&)> Action;

    /* Original convenience constructor stays source-compatible. */
    explicit Button(std::string label,
                    ButtonStyle style = ButtonStyle::Default,
                    ControlSize size = ControlSize::Medium,
                    const char* icon = nullptr,
                    const char* tooltip = nullptr)
        : label_(std::move(label)), clicks_(0) {
        options_.variant(style).size(size).icon(icon).tooltip(tooltip);
    }
    /* Full options: button loading/fullWidth/width/shortcut/color etc. */
    Button(std::string label, ButtonOptions opts)
        : label_(std::move(label)), options_(opts), clicks_(0) {}

    void paint(Frame& f) override {
        ButtonOptions o = options_;
        o.disabled(!enabled());
        if (f.button(key(label_), o)) {
            trigger();
            f.redraw();
        }
    }

    /* Programmatically fire the click (also useful for tests / hotkeys). */
    void trigger() {
        ++clicks_;
        if (action_) action_(*this);
    }

    Button& onClick(Action a) { action_ = std::move(a); return *this; }
    Button& setLabel(std::string v) { label_ = std::move(v); return *this; }
    Button& setStyle(ButtonStyle v) { options_.variant(v); return *this; }
    Button& setSelected(bool v)     { options_.selected(v); return *this; }
    ButtonOptions& options()        { return options_; }

    int clicks() const              { return clicks_; }
    const std::string& label() const { return label_; }

private:
    std::string label_;
    ButtonOptions options_;
    int clicks_;
    Action action_;
};

class IconButton : public Widget {
public:
    typedef std::function<void(IconButton&)> Action;

    explicit IconButton(const char* icon, const char* tooltip = nullptr,
                        ButtonStyle style = ButtonStyle::Ghost)
        : icon_(icon), clicks_(0) {
        options_.variant(style).tooltip(tooltip);
    }
    IconButton(const char* icon, ButtonOptions opts)
        : icon_(icon), options_(opts), clicks_(0) {}

    void paint(Frame& f) override {
        ButtonOptions o = options_;
        o.disabled(!enabled());
        if (f.iconButton(icon_ ? icon_ : "", o)) trigger();
    }

    void trigger() { ++clicks_; if (action_) action_(*this); }
    IconButton& onClick(Action a) { action_ = std::move(a); return *this; }
    ButtonOptions& options() { return options_; }
    int clicks() const { return clicks_; }

private:
    const char* icon_;
    ButtonOptions options_;
    int clicks_;
    Action action_;
};

/* --------------------------- More buttons ----------------------------- */

/* Segmented control: a row of options with a gliding highlight. Index is
 * owned by the widget; onChange fires when the user picks a different item. */
class Segmented : public Widget {
public:
    typedef std::function<void(Segmented&, int)> Change;

    Segmented(std::vector<std::string> items, int initial = 0)
        : items_(std::move(items)), index_(initial) {}

    void paint(Frame& f) override {
        std::vector<const char*> ptrs = detail::cStringArray(items_);
        if (f.segmented(key("segmented").c_str(),
                        ptrs.empty() ? nullptr : &ptrs[0],
                        static_cast<int>(items_.size()), index_,
                        size_, full_, icons_.empty() ? nullptr : &icons_[0]) && change_)
            change_(*this, index_);
    }

    Segmented& onChange(Change c)   { change_ = std::move(c); return *this; }
    Segmented& size(ControlSize v)  { size_ = v; return *this; }
    Segmented& fullWidth(bool v)    { full_ = v; return *this; }
    Segmented& icons(std::vector<const char*> v) { icons_ = std::move(v); return *this; }
    Segmented& setIndex(int v)      { index_ = v; return *this; }
    Segmented& setItems(std::vector<std::string> v) {
        items_ = std::move(v);
        if (index_ >= static_cast<int>(items_.size())) index_ = 0;
        return *this;
    }

    int index() const { return index_; }
    const std::vector<std::string>& items() const { return items_; }

private:
    std::vector<std::string> items_;
    std::vector<const char*> icons_;
    int index_;
    ControlSize size_ = ControlSize::Medium;
    bool full_ = false;
    Change change_;
};

/* Hold-to-confirm destructive button. Fires once when the hold completes. */
class HoldButton : public Widget {
public:
    typedef std::function<void(HoldButton&)> Action;

    explicit HoldButton(std::string label, float duration = 1.2f,
                        const char* icon = nullptr, ButtonStyle style = ButtonStyle::Secondary)
        : label_(std::move(label)), duration_(duration), icon_(icon), style_(style), clicks_(0) {}

    void paint(Frame& f) override {
        if (f.holdButton(key(label_), duration_, icon_, style_)) trigger();
    }
    void trigger() { ++clicks_; if (action_) action_(*this); }
    HoldButton& onClick(Action a) { action_ = std::move(a); return *this; }
    int clicks() const { return clicks_; }

private:
    std::string label_;
    float duration_;
    const char* icon_;
    ButtonStyle style_;
    int clicks_;
    Action action_;
};

/* Split button: main action + a menu of related actions on the chevron.
 * onAction receives 0 for the main part, 1+i for menu item i. */
class SplitButton : public Widget {
public:
    typedef std::function<void(SplitButton&, int)> Action;

    SplitButton(std::string label, std::vector<std::string> items)
        : label_(std::move(label)), items_(std::move(items)) {}

    void paint(Frame& f) override {
        std::vector<const char*> ptrs = detail::cStringArray(items_);
        int r = f.splitButton(key(label_), ptrs.empty() ? nullptr : &ptrs[0],
                              static_cast<int>(items_.size()), style_, size_,
                              icon_, !enabled(), nullptr);
        if (r >= 0 && action_) action_(*this, r);
    }

    /* Programmatic action: 0 = main, 1+i = menu item i. */
    void trigger(int r = 0) { if (action_) action_(*this, r); }
    SplitButton& onAction(Action a) { action_ = std::move(a); return *this; }
    SplitButton& style(ButtonStyle v) { style_ = v; return *this; }
    SplitButton& size(ControlSize v)  { size_ = v; return *this; }
    SplitButton& icon(const char* v)  { icon_ = v; return *this; }

private:
    std::string label_;
    std::vector<std::string> items_;
    ButtonStyle style_ = ButtonStyle::Primary;
    ControlSize size_ = ControlSize::Medium;
    const char* icon_ = nullptr;
    Action action_;
};

/* Toggle group: a row of independent or exclusive toggles (bold/italic...).
 * Values are owned by the widget as std::vector<bool>. */
class ToggleGroup : public Widget {
public:
    typedef std::function<void(ToggleGroup&, int, bool)> Change;

    ToggleGroup(std::vector<std::string> labels, std::vector<bool> initial)
        : labels_(std::move(labels)), values_(std::move(initial)) {
        if (values_.size() < labels_.size()) values_.resize(labels_.size(), false);
    }

    void paint(Frame& f) override {
        /* CUI wants bool*; std::vector<bool> is bit-packed, so stage in a
         * real bool array (unique_ptr<bool[]>) and copy changes back. */
        std::unique_ptr<bool[]> stage(new bool[values_.size()]);
        for (std::size_t i = 0; i < values_.size(); ++i) stage[i] = values_[i];
        std::vector<const char*> ptrs = detail::cStringArray(labels_);
        bool changed = f.toggleGroup(key("togglegroup").c_str(),
                                     ptrs.empty() ? nullptr : &ptrs[0],
                                     static_cast<int>(labels_.size()),
                                     stage.get(),
                                     icons_.empty() ? nullptr : &icons_[0],
                                     exclusive_, iconOnly_, size_);
        if (changed) {
            /* Report every value that actually flipped, with its new value.
             * Independent groups can flip one; exclusive groups flip many. */
            for (std::size_t i = 0; i < values_.size(); ++i) {
                bool now = stage[i];
                bool was = values_[i];
                values_[i] = now;
                if (change_ && now != was) change_(*this, static_cast<int>(i), now);
            }
        }
    }

    ToggleGroup& onChange(Change c) { change_ = std::move(c); return *this; }
    ToggleGroup& exclusive(bool v)  { exclusive_ = v; return *this; }
    ToggleGroup& iconOnly(bool v)   { iconOnly_ = v; return *this; }
    ToggleGroup& size(ControlSize v){ size_ = v; return *this; }
    ToggleGroup& icons(std::vector<const char*> v) { icons_ = std::move(v); return *this; }
    ToggleGroup& setLabels(std::vector<std::string> v) {
        labels_ = std::move(v);
        values_.resize(labels_.size(), false);
        return *this;
    }
    const std::vector<std::string>& labels() const { return labels_; }

    bool value(int i) const { return i >= 0 && static_cast<std::size_t>(i) < values_.size() && values_[i]; }

private:
    std::vector<std::string> labels_;
    std::vector<bool> values_;
    std::vector<const char*> icons_;
    bool exclusive_ = false;
    bool iconOnly_ = false;
    ControlSize size_ = ControlSize::Medium;
    Change change_;
};

/* Two-step destructive button: first click arms, second confirms. */
class ConfirmButton : public Widget {
public:
    typedef std::function<void(ConfirmButton&)> Action;

    explicit ConfirmButton(std::string label, const char* confirmLabel = nullptr,
                           float timeout = 3.0f)
        : label_(std::move(label)), confirmLabel_(confirmLabel), timeout_(timeout), clicks_(0) {}

    void paint(Frame& f) override {
        if (f.confirmButton(key(label_), confirmLabel_, icon_, style_, size_, timeout_)) trigger();
    }
    void trigger() { ++clicks_; if (action_) action_(*this); }
    ConfirmButton& onClick(Action a) { action_ = std::move(a); return *this; }
    ConfirmButton& icon(const char* v) { icon_ = v; return *this; }
    ConfirmButton& style(ButtonStyle v) { style_ = v; return *this; }
    int clicks() const { return clicks_; }

private:
    std::string label_;
    const char* confirmLabel_;
    float timeout_;
    const char* icon_ = nullptr;
    ButtonStyle style_ = ButtonStyle::Secondary;
    ControlSize size_ = ControlSize::Medium;
    int clicks_;
    Action action_;
};

/* Status button: idle -> busy -> success/error, driven by setStatus(). */
class StatusButton : public Widget {
public:
    typedef std::function<void(StatusButton&)> Action;

    explicit StatusButton(std::string label, Status status = Status::Idle)
        : label_(std::move(label)), status_(status), clicks_(0) {}

    void paint(Frame& f) override {
        if (f.statusButton(key(label_), status_, busyLabel_, successLabel_,
                           errorLabel_, icon_, style_, size_)) trigger();
    }
    void trigger() { ++clicks_; if (action_) action_(*this); }
    StatusButton& onClick(Action a) { action_ = std::move(a); return *this; }
    StatusButton& setStatus(Status v) { status_ = v; return *this; }
    StatusButton& labels(const char* busy, const char* success, const char* error) {
        busyLabel_ = busy; successLabel_ = success; errorLabel_ = error; return *this;
    }
    StatusButton& icon(const char* v) { icon_ = v; return *this; }
    Status status() const { return status_; }
    int clicks() const { return clicks_; }

private:
    std::string label_;
    Status status_;
    const char* busyLabel_ = nullptr;
    const char* successLabel_ = nullptr;
    const char* errorLabel_ = nullptr;
    const char* icon_ = nullptr;
    ButtonStyle style_ = ButtonStyle::Primary;
    ControlSize size_ = ControlSize::Medium;
    int clicks_;
    Action action_;
};

/* Icon button that copies text to the clipboard and confirms with a check. */
class CopyButton : public Widget {
public:
    typedef std::function<void(CopyButton&)> Action;

    CopyButton(std::string id, std::string text)
        : id_(std::move(id)), text_(std::move(text)), clicks_(0) {}

    void paint(Frame& f) override {
        if (f.copyButton(id_.c_str(), text_.c_str())) trigger();
    }
    void trigger() { ++clicks_; if (action_) action_(*this); }
    CopyButton& onClick(Action a) { action_ = std::move(a); return *this; }
    CopyButton& setText(std::string v) { text_ = std::move(v); return *this; }
    int clicks() const { return clicks_; }

private:
    std::string id_, text_;
    int clicks_;
    Action action_;
};

/* ------------------------- Selection controls ------------------------- */

class CheckBox : public Widget {
public:
    typedef std::function<void(CheckBox&, bool)> Change;

    explicit CheckBox(std::string label, bool initial = false)
        : label_(std::move(label)), value_(initial) {}
    CheckBox(std::string label, bool initial, CheckOptions opts)
        : label_(std::move(label)), value_(initial), options_(opts) {}

    void paint(Frame& f) override {
        CheckOptions o = options_;
        if (!enabled()) o.disabled(true);
        if (f.checkBox(key(label_), value_, o) && change_) change_(*this, value_);
    }

    CheckBox& onChange(Change c)  { change_ = std::move(c); return *this; }
    CheckBox& setValue(bool v)    { value_ = v; return *this; }
    CheckOptions& options()       { return options_; }
    bool value() const            { return value_; }
    operator bool() const         { return value_; }

private:
    std::string label_;
    bool value_;
    CheckOptions options_;
    Change change_;
};

class Toggle : public Widget {
public:
    typedef std::function<void(Toggle&, bool)> Change;

    explicit Toggle(std::string label, bool initial = false)
        : label_(std::move(label)), value_(initial) {}
    Toggle(std::string label, bool initial, CheckOptions opts)
        : label_(std::move(label)), value_(initial), options_(opts) {}

    void paint(Frame& f) override {
        CheckOptions o = options_;
        if (!enabled()) o.disabled(true);
        if (f.toggle(key(label_), value_, o) && change_) change_(*this, value_);
    }

    Toggle& onChange(Change c) { change_ = std::move(c); return *this; }
    Toggle& setValue(bool v)   { value_ = v; return *this; }
    CheckOptions& options()    { return options_; }
    bool value() const         { return value_; }
    operator bool() const      { return value_; }

private:
    std::string label_;
    bool value_;
    CheckOptions options_;
    Change change_;
};

class Slider : public Widget {
public:
    typedef std::function<void(Slider&, float)> Change;

    explicit Slider(std::string label, float initial, float min, float max,
                    float step = 0.0f, bool show_value = true)
        : label_(std::move(label)), value_(initial), min_(min), max_(max) {
        options_.step(step).showValue(show_value);
    }
    Slider(std::string label, float initial, float min, float max, SliderOptions opts)
        : label_(std::move(label)), value_(initial), min_(min), max_(max), options_(opts) {}

    void paint(Frame& f) override {
        SliderOptions o = options_;
        if (!enabled()) o.disabled(true);
        if (f.slider(key(label_), value_, min_, max_, o) && change_) change_(*this, value_);
    }

    Slider& onChange(Change c)  { change_ = std::move(c); return *this; }
    Slider& setValue(float v)   { value_ = v; return *this; }
    SliderOptions& options()    { return options_; }
    float value() const         { return value_; }

private:
    std::string label_;
    float value_, min_, max_;
    SliderOptions options_;
    Change change_;
};

/* ------------------------- More selection widgets --------------------- */

/* Radio button: one option of a group. `value` is shared via a referenced
 * int owned by RadioGroup, or you can use standalone Radio with an int. */
class Radio : public Widget {
public:
    typedef std::function<void(Radio&, bool)> Change;

    /* The group value is owned by the widget - no dangling external refs.
     * An int variable passed here is copied, not bound by reference. */
    Radio(std::string label, int initial, int option)
        : label_(std::move(label)), value_(initial), option_(option) {}

    void paint(Frame& f) override {
        CheckOptions o;
        if (!enabled()) o.disabled(true);
        bool was = value_ == option_;
        if (f.radio(key(label_), value_, option_, o) && change_ && (value_ == option_) != was)
            change_(*this, value_ == option_);
    }
    void trigger() { value_ = option_; if (change_) change_(*this, true); }
    Radio& onChange(Change c) { change_ = std::move(c); return *this; }
    Radio& setValue(int v)    { value_ = v; return *this; }
    int value() const         { return value_; }
    bool selected() const     { return value_ == option_; }

private:
    std::string label_;
    int value_;   /* owned, was int& - no lifetime hazard */
    int option_;
    Change change_;
};

/* Radio group: a row of mutually exclusive items; index owned by widget. */
class RadioGroup : public Widget {
public:
    typedef std::function<void(RadioGroup&, int)> Change;

    RadioGroup(std::vector<std::string> items, int initial = 0)
        : items_(std::move(items)), index_(initial) {}

    void paint(Frame& f) override {
        std::vector<const char*> ptrs = detail::cStringArray(items_);
        if (f.radioGroup(key("radiogroup").c_str(),
                         ptrs.empty() ? nullptr : &ptrs[0],
                         static_cast<int>(items_.size()), index_) && change_)
            change_(*this, index_);
    }
    void trigger(int i = 0) { index_ = i; if (change_) change_(*this, index_); }
    RadioGroup& onChange(Change c) { change_ = std::move(c); return *this; }
    RadioGroup& setIndex(int v)    { index_ = v; return *this; }
    RadioGroup& setItems(std::vector<std::string> v) {
        items_ = std::move(v);
        if (index_ >= static_cast<int>(items_.size())) index_ = 0;
        return *this;
    }
    const std::vector<std::string>& items() const { return items_; }
    int index() const { return index_; }

private:
    std::vector<std::string> items_;
    int index_;
    Change change_;
};

/* Radio cards: large selectable cards with title / description / icon. */
class RadioCards : public Widget {
public:
    typedef std::function<void(RadioCards&, int)> Change;

    RadioCards(std::vector<Choice> choices, int initial = 0)
        : choices_(std::move(choices)), index_(initial) {}

    void paint(Frame& f) override {
        std::vector<cui_choice> native;
        native.reserve(choices_.size());
        for (std::size_t i = 0; i < choices_.size(); ++i) native.push_back(choices_[i].native());
        if (f.radioCards(key("radiocards").c_str(),
                         native.empty() ? nullptr : &native[0],
                         static_cast<int>(native.size()), index_, columns_) && change_)
            change_(*this, index_);
    }
    void trigger(int i = 0) { index_ = i; if (change_) change_(*this, index_); }
    RadioCards& onChange(Change c) { change_ = std::move(c); return *this; }
    RadioCards& columns(int v)     { columns_ = v; return *this; }
    int index() const { return index_; }

private:
    std::vector<Choice> choices_;
    int index_;
    int columns_ = 0;
    Change change_;
};

/* Chip: a small pill-shaped toggle with an optional icon. */
class Chip : public Widget {
public:
    typedef std::function<void(Chip&, bool)> Change;

    Chip(std::string label, bool initial = false, const char* icon = nullptr)
        : label_(std::move(label)), value_(initial), icon_(icon) {}

    void paint(Frame& f) override {
        if (f.chip(key(label_), value_, icon_, !enabled()) && change_) change_(*this, value_);
    }
    void trigger(bool v = true) { value_ = v; if (change_) change_(*this, value_); }
    Chip& onChange(Change c) { change_ = std::move(c); return *this; }
    bool value() const { return value_; }

private:
    std::string label_;
    bool value_;
    const char* icon_;
    Change change_;
};

/* Range slider with two non-crossing thumbs; values owned by the widget. */
class RangeSlider : public Widget {
public:
    typedef std::function<void(RangeSlider&, float, float)> Change;

    RangeSlider(std::string label, float lo, float hi, float min, float max)
        : label_(std::move(label)), lo_(lo), hi_(hi), min_(min), max_(max) {}

    void paint(Frame& f) override {
        if (f.rangeSlider(key(label_), lo_, hi_, min_, max_) && change_)
            change_(*this, lo_, hi_);
    }
    void trigger(float lo, float hi) { lo_ = lo; hi_ = hi; if (change_) change_(*this, lo_, hi_); }
    RangeSlider& onChange(Change c) { change_ = std::move(c); return *this; }
    float low() const  { return lo_; }
    float high() const { return hi_; }

private:
    std::string label_;
    float lo_, hi_, min_, max_;
    Change change_;
};

/* Star rating: 0..max, value owned by the widget. */
class Rating : public Widget {
public:
    typedef std::function<void(Rating&, int)> Change;

    Rating(int initial = 0, int max = 5) : value_(initial), max_(max) {}

    void paint(Frame& f) override {
        if (f.rating(key("rating").c_str(), value_, max_) && change_) change_(*this, value_);
    }
    void trigger(int v = 1) { value_ = v; if (change_) change_(*this, value_); }
    Rating& onChange(Change c) { change_ = std::move(c); return *this; }
    int value() const { return value_; }

private:
    int value_, max_;
    Change change_;
};

/* Ruler slider: tape-measure style with snapping / momentum. */
class RulerSlider : public Widget {
public:
    typedef std::function<void(RulerSlider&, float)> Change;

    RulerSlider(std::string label, float initial, float min, float max)
        : label_(std::move(label)), value_(initial), min_(min), max_(max) {}

    void paint(Frame& f) override {
        if (f.rulerSlider(key(label_), value_, min_, max_, step_, majorEvery_,
                          spacing_, format_, unit_, width_) && change_)
            change_(*this, value_);
    }
    void trigger(float v) { value_ = v; if (change_) change_(*this, value_); }
    RulerSlider& onChange(Change c)      { change_ = std::move(c); return *this; }
    RulerSlider& step(float v)           { step_ = v; return *this; }
    RulerSlider& majorEvery(int v)       { majorEvery_ = v; return *this; }
    RulerSlider& spacing(float v)        { spacing_ = v; return *this; }
    RulerSlider& format(const char* v)   { format_ = v; return *this; }
    RulerSlider& unit(const char* v)     { unit_ = v; return *this; }
    RulerSlider& width(Size v)           { width_ = v; return *this; }
    float value() const { return value_; }

private:
    std::string label_;
    float value_, min_, max_;
    float step_ = 0.0f, spacing_ = 0.0f;
    int majorEvery_ = 10;
    const char* format_ = nullptr, *unit_ = nullptr;
    Size width_;
    Change change_;
};

/* Histogram slider: range selection over a histogram of bins. */
class HistogramSlider : public Widget {
public:
    typedef std::function<void(HistogramSlider&, float, float)> Change;

    HistogramSlider(std::string label, std::vector<float> bins,
                    float lo, float hi, float min, float max)
        : label_(std::move(label)), bins_(std::move(bins)),
          lo_(lo), hi_(hi), min_(min), max_(max) {}

    void paint(Frame& f) override {
        if (f.histogramSlider(key(label_), bins_.empty() ? nullptr : &bins_[0],
                              static_cast<int>(bins_.size()), lo_, hi_, min_, max_,
                              height_, format_) && change_)
            change_(*this, lo_, hi_);
    }
    void trigger(float lo, float hi) { lo_ = lo; hi_ = hi; if (change_) change_(*this, lo_, hi_); }
    HistogramSlider& onChange(Change c)    { change_ = std::move(c); return *this; }
    HistogramSlider& height(float v)       { height_ = v; return *this; }
    HistogramSlider& format(const char* v) { format_ = v; return *this; }
    float low() const  { return lo_; }
    float high() const { return hi_; }

private:
    std::string label_;
    std::vector<float> bins_;
    float lo_, hi_, min_, max_, height_ = 0.0f;
    const char* format_ = nullptr;
    Change change_;
};

/* Knob: rotary control, with fluent options staged in a cui_knob_opts. */
class Knob : public Widget {
public:
    typedef std::function<void(Knob&, float)> Change;

    Knob(std::string id, float initial, float min, float max)
        : id_(std::move(id)), value_(initial), min_(min), max_(max) {}

    void paint(Frame& f) override {
        if (!enabled()) o_.disabled = true;
        if (f.knob(key(id_).c_str(), value_, min_, max_, o_) && change_) change_(*this, value_);
    }
    void trigger(float v) { value_ = v; if (change_) change_(*this, value_); }
    Knob& onChange(Change c)       { change_ = std::move(c); return *this; }
    Knob& label(const char* v)     { o_.label = v; return *this; }
    Knob& format(const char* v)    { o_.format = v; return *this; }
    Knob& unit(const char* v)      { o_.unit = v; return *this; }
    Knob& size(float v)            { o_.size = v; return *this; }
    Knob& step(float v)            { o_.step = v; return *this; }
    Knob& reset(float v)           { o_.reset = v; return *this; }
    Knob& bipolar(bool v=true)     { o_.bipolar = v; return *this; }
    Knob& logScale(bool v=true)    { o_.log_scale = v; return *this; }
    Knob& hideValue(bool v=true)   { o_.hide_value = v; return *this; }
    float value() const { return value_; }

private:
    std::string id_;
    float value_, min_, max_;
    cui_knob_opts o_ = cui_knob_opts();
    Change change_;
};

/* Fader: vertical (default) or horizontal mixer fader. */
class Fader : public Widget {
public:
    typedef std::function<void(Fader&, float)> Change;

    Fader(std::string id, float initial, float min, float max)
        : id_(std::move(id)), value_(initial), min_(min), max_(max) {}

    void paint(Frame& f) override {
        if (!enabled()) o_.disabled = true;
        if (f.fader(key(id_).c_str(), value_, min_, max_, o_) && change_) change_(*this, value_);
    }
    void trigger(float v) { value_ = v; if (change_) change_(*this, value_); }
    Fader& onChange(Change c)       { change_ = std::move(c); return *this; }
    Fader& label(const char* v)     { o_.label = v; return *this; }
    Fader& format(const char* v)    { o_.format = v; return *this; }
    Fader& unit(const char* v)      { o_.unit = v; return *this; }
    Fader& length(float v)          { o_.length = v; return *this; }
    Fader& horizontal(bool v=true)  { o_.horizontal = v; return *this; }
    Fader& step(float v)            { o_.step = v; return *this; }
    Fader& reset(float v)           { o_.reset = v; return *this; }
    Fader& hideValue(bool v=true)   { o_.hide_value = v; return *this; }
    float value() const { return value_; }

private:
    std::string id_;
    float value_, min_, max_;
    cui_fader_opts o_ = cui_fader_opts();
    Change change_;
};

/* Multi-select: field with chips + checkbox list; bits owned by the widget. */
class MultiSelect : public Widget {
public:
    typedef std::function<void(MultiSelect&)> Change;

    MultiSelect(std::vector<std::string> items, std::vector<bool> initial)
        : items_(std::move(items)), selected_(std::move(initial)) {
        if (selected_.size() < items_.size()) selected_.resize(items_.size(), false);
    }

    void paint(Frame& f) override {
        std::unique_ptr<bool[]> stage(new bool[selected_.size()]);
        for (std::size_t i = 0; i < selected_.size(); ++i) stage[i] = selected_[i];
        std::vector<const char*> ptrs = detail::cStringArray(items_);
        if (f.multiSelect(key("multiselect").c_str(),
                          ptrs.empty() ? nullptr : &ptrs[0],
                          static_cast<int>(items_.size()), stage.get(), o_)) {
            for (std::size_t i = 0; i < selected_.size(); ++i) selected_[i] = stage[i];
            if (change_) change_(*this);
        }
    }
    void trigger() { if (change_) change_(*this); }
    MultiSelect& onChange(Change c)      { change_ = std::move(c); return *this; }
    MultiSelect& label(const char* v)    { o_.label = v; return *this; }
    MultiSelect& placeholder(const char* v){ o_.placeholder = v; return *this; }
    MultiSelect& searchable(bool v=true) { o_.searchable = v; return *this; }
    MultiSelect& maxChips(int v)         { o_.max_chips = v; return *this; }
    bool selected(int i) const { return i >= 0 && static_cast<std::size_t>(i) < selected_.size() && selected_[i]; }

private:
    std::vector<std::string> items_;
    std::vector<bool> selected_;
    cui_multi_select_opts o_ = cui_multi_select_opts();
    Change change_;
};

/* ------------------------------- Input -------------------------------- */

/* Shared NUL-terminated buffer for the string-entry widgets. */
class TextBufferBase : public Widget {
public:
    void setText(std::string v) { detail::setBufferText(buffer_, v); }
    std::string text() const    { return detail::bufferText(buffer_); }
protected:
    explicit TextBufferBase(std::string initial, std::size_t capacity)
        : buffer_(capacity ? capacity : 256, '\0') {
        detail::setBufferText(buffer_, initial);
    }
    char* data() { return &buffer_[0]; }
    std::size_t size() const { return buffer_.size(); }
private:
    std::vector<char> buffer_;
};

class TextInput : public TextBufferBase {
public:
    typedef std::function<void(TextInput&, const std::string&)> Change;
    typedef std::function<void(TextInput&, const std::string&)> Submit;

    explicit TextInput(const char* placeholder = nullptr, std::string initial = "",
                       std::size_t capacity = 256)
        : TextBufferBase(std::move(initial), capacity) {
        if (placeholder) o_.placeholder(placeholder);
    }

    void paint(Frame& f) override {
        InputOptions opts = o_;
        if (consumeFocusRequest()) opts.autofocus(true);
        InputResult r = f.input(id_.c_str(), data(), size(), opts);
        if (r.changed() && change_)   change_(*this, text());
        if (r.submitted() && submit_) submit_(*this, text());
    }

    TextInput& onChange(Change c) { change_ = std::move(c); return *this; }
    TextInput& onSubmit(Submit c) { submit_ = std::move(c); return *this; }
    InputOptions& options() { return o_; }
    /* Programmatically fire callbacks (tests / hotkeys / auto-fill). */
    void trigger() { if (change_) change_(*this, text()); if (submit_) submit_(*this, text()); }

private:
    InputOptions o_;
    Change change_;
    Submit submit_;
};

class TextArea : public TextBufferBase {
public:
    typedef std::function<void(TextArea&, const std::string&)> Change;
    typedef std::function<void(TextArea&, const std::string&)> Submit;

    explicit TextArea(std::string initial = "", std::size_t capacity = 1024)
        : TextBufferBase(std::move(initial), capacity) {}

    void paint(Frame& f) override {
        InputOptions opts = o_;
        if (consumeFocusRequest()) opts.autofocus(true);
        InputResult r = f.textArea(id_.c_str(), data(), size(), opts);
        if (r.changed() && change_)   change_(*this, text());
        if (r.submitted() && submit_) submit_(*this, text());
    }

    TextArea& onChange(Change c) { change_ = std::move(c); return *this; }
    TextArea& onSubmit(Submit c) { submit_ = std::move(c); return *this; }
    InputOptions& options() { return o_; }
    void trigger() { if (change_) change_(*this, text()); if (submit_) submit_(*this, text()); }

private:
    InputOptions o_;
    Change change_;
    Submit submit_;
};

class SearchInput : public TextBufferBase {
public:
    typedef std::function<void(SearchInput&, const std::string&)> Change;
    typedef std::function<void(SearchInput&, const std::string&)> Submit;

    explicit SearchInput(const char* placeholder = nullptr, std::string initial = "",
                         std::size_t capacity = 256)
        : TextBufferBase(std::move(initial), capacity) {
        if (placeholder) o_.placeholder(placeholder);
    }

    void paint(Frame& f) override {
        InputOptions opts = o_;
        if (consumeFocusRequest()) opts.autofocus(true);
        InputResult r = f.search(id_.c_str(), data(), size(), opts);
        if (r.changed() && change_)   change_(*this, text());
        if (r.submitted() && submit_) submit_(*this, text());
    }

    SearchInput& onChange(Change c) { change_ = std::move(c); return *this; }
    SearchInput& onSubmit(Submit c) { submit_ = std::move(c); return *this; }
    InputOptions& options() { return o_; }
    void trigger() { if (change_) change_(*this, text()); if (submit_) submit_(*this, text()); }

private:
    InputOptions o_;
    Change change_;
    Submit submit_;
};

class NumberInput : public Widget {
public:
    typedef std::function<void(NumberInput&, double)> Change;

    explicit NumberInput(double initial = 0.0, double min = 0.0, double max = 100.0)
        : value_(initial), min_(min), max_(max) {}

    void paint(Frame& f) override {
        if (f.number(id_.c_str(), value_, min_, max_, o_) && change_) change_(*this, value_);
    }

    NumberInput& onChange(Change c)  { change_ = std::move(c); return *this; }
    NumberInput& setValue(double v)  { value_ = v; return *this; }
    NumberInput& range(double lo, double hi) { min_ = lo; max_ = hi; return *this; }
    double value() const { return value_; }
    NumberOptions& options() { return o_; }
    void trigger() { if (change_) change_(*this, value_); }

private:
    double value_, min_, max_;
    NumberOptions o_;
    Change change_;
};

class TagInput : public TextBufferBase {
public:
    typedef std::function<void(TagInput&, const std::string&)> Change;

    explicit TagInput(std::string initial = "", std::size_t capacity = 512)
        : TextBufferBase(std::move(initial), capacity) {}

    void paint(Frame& f) override {
        if (f.tagInput(id_.c_str(), data(), size(), o_) && change_) change_(*this, text());
    }

    TagInput& onChange(Change c) { change_ = std::move(c); return *this; }
    TagOptions& options() { return o_; }
    void trigger() { if (change_) change_(*this, text()); }

private:
    TagOptions o_;
    Change change_;
};

class OtpInput : public Widget {
public:
    typedef std::function<void(OtpInput&, const std::string&)> Change;

    explicit OtpInput(int length = 6) : code_(length + 1, '\0'), length_(length) {}

    void paint(Frame& f) override {
        if (f.otpInput(id_.c_str(), &code_[0], length_) && change_)
            change_(*this, detail::bufferText(code_));
    }

    OtpInput& onChange(Change c) { change_ = std::move(c); return *this; }
    OtpInput& setCode(const std::string& v) { detail::setBufferText(code_, v); return *this; }
    std::string code() const { return detail::bufferText(code_); }
    int length() const { return length_; }
    void trigger() { if (change_) change_(*this, code()); }

private:
    std::vector<char> code_;
    int length_;
    Change change_;
};

class MoneyInput : public Widget {
public:
    typedef std::function<void(MoneyInput&, double)> Change;

    explicit MoneyInput(double initial = 0.0) : value_(initial) {}

    void paint(Frame& f) override {
        if (f.moneyInput(id_.c_str(), value_, o_) && change_) change_(*this, value_);
    }

    MoneyInput& onChange(Change c) { change_ = std::move(c); return *this; }
    MoneyInput& setValue(double v) { value_ = v; return *this; }
    double value() const { return value_; }
    MoneyOptions& options() { return o_; }
    void trigger() { if (change_) change_(*this, value_); }

private:
    double value_;
    MoneyOptions o_;
    Change change_;
};

/* ------------------- Select / Combo / Date / Time ---------------------- */
/* CUI 'Select, combobox, date picker' section + date/time extras.         */

/* Dropdown / combobox: index is owned by the widget. */
class Select : public Widget {
public:
    typedef std::function<void(Select&, int)> Change;

    explicit Select(std::vector<std::string> items, int initial = 0)
        : items_(std::move(items)), index_(initial) {}

    void paint(Frame& f) override {
        std::vector<const char*> ptrs = detail::cStringArray(items_);
        if (f.select(id_.c_str(), ptrs.empty() ? nullptr : &ptrs[0],
                     static_cast<int>(items_.size()), index_, o_) && change_)
            change_(*this, index_);
    }

    Select& onChange(Change c) { change_ = std::move(c); return *this; }
    Select& setIndex(int v)    { index_ = v; return *this; }
    Select& setItems(std::vector<std::string> v) {
        items_ = std::move(v);
        if (index_ >= static_cast<int>(items_.size())) index_ = 0;
        return *this;
    }
    const std::vector<std::string>& items() const { return items_; }
    int index() const          { return index_; }
    std::string selected() const {
        return (index_ >= 0 && index_ < static_cast<int>(items_.size()))
                   ? items_[index_] : std::string();
    }
    SelectOptions& options() { return o_; }
    void trigger(int i = 0)  { index_ = i; if (change_) change_(*this, index_); }

private:
    std::vector<std::string> items_;
    int index_;
    SelectOptions o_;
    Change change_;
};

class Calendar : public Widget {
public:
    typedef std::function<void(Calendar&, Date)> Change;

    explicit Calendar(Date initial = Date())
        : value_(initial.empty() ? Date::today() : initial) {}

    void paint(Frame& f) override {
        if (f.calendar(id_.c_str(), value_) && change_) change_(*this, value_);
    }
    Calendar& onChange(Change c) { change_ = std::move(c); return *this; }
    Calendar& setDate(Date v)    { value_ = v; return *this; }
    Date date() const            { return value_; }
    void trigger() { if (change_) change_(*this, value_); }

private:
    Date value_;
    Change change_;
};

class DatePicker : public Widget {
public:
    typedef std::function<void(DatePicker&, Date)> Change;

    explicit DatePicker(Date initial = Date())
        : value_(initial.empty() ? Date::today() : initial) {}

    void paint(Frame& f) override {
        if (f.datePicker(id_.c_str(), value_, o_) && change_) change_(*this, value_);
    }
    DatePicker& onChange(Change c) { change_ = std::move(c); return *this; }
    DatePicker& setDate(Date v)    { value_ = v; return *this; }
    Date date() const              { return value_; }
    DateOptions& options()         { return o_; }
    void trigger() { if (change_) change_(*this, value_); }

private:
    Date value_;
    DateOptions o_;
    Change change_;
};

class ColorPicker : public Widget {
public:
    typedef std::function<void(ColorPicker&, Color)> Change;

    explicit ColorPicker(Color initial = Color::accent()) : value_(initial) {}

    void paint(Frame& f) override {
        if (f.colorPicker(id_.c_str(), value_) && change_) change_(*this, value_);
    }
    ColorPicker& onChange(Change c) { change_ = std::move(c); return *this; }
    ColorPicker& setColor(Color v)  { value_ = v; return *this; }
    Color color() const             { return value_; }
    void trigger() { if (change_) change_(*this, value_); }

private:
    Color value_;
    Change change_;
};

/* Full month view with events. The clicked day lands in selected(). */
class MonthCalendar : public Widget {
public:
    typedef std::function<void(MonthCalendar&, const MonthResult&)> Change;

    explicit MonthCalendar(Date month = Date(),
                           std::vector<MonthEvent> events = std::vector<MonthEvent>())
        : month_(month.empty() ? Date::today() : month),
          selected_(Date::today()), events_(std::move(events)) {
        o_.selected(&selected_);
    }

    void paint(Frame& f) override {
        std::vector<cui_month_event> native;
        native.reserve(events_.size());
        for (std::size_t i = 0; i < events_.size(); ++i)
            native.push_back(events_[i].native());
        MonthResult r = f.monthCalendar(id_.c_str(), month_,
            native.empty() ? nullptr : &native[0],
            static_cast<int>(native.size()), o_);
        if (r.any() && change_) change_(*this, r);
    }

    MonthCalendar& onChange(Change c) { change_ = std::move(c); return *this; }
    MonthCalendar& setMonth(Date v)   { month_ = v; return *this; }
    Date month() const                { return month_; }
    Date selected() const             { return selected_; }
    MonthOptions& options()           { return o_; }
    void trigger() {
        if (change_) change_(*this, MonthResult(-1, true, false, false));
    }

private:
    Date month_, selected_;
    std::vector<MonthEvent> events_;
    MonthOptions o_;
    Change change_;
};

class RangeCalendar : public Widget {
public:
    typedef std::function<void(RangeCalendar&, DateRange)> Change;

    explicit RangeCalendar(DateRange initial = DateRange(), int months = 1)
        : range_(initial), months_(months) {}

    void paint(Frame& f) override {
        if (f.rangeCalendar(id_.c_str(), range_, months_) && change_)
            change_(*this, range_);
    }
    RangeCalendar& onChange(Change c) { change_ = std::move(c); return *this; }
    RangeCalendar& setRange(DateRange v) { range_ = v; return *this; }
    DateRange range() const { return range_; }
    void trigger() { if (change_) change_(*this, range_); }

private:
    DateRange range_;
    int months_;
    Change change_;
};

class DateRangePicker : public Widget {
public:
    typedef std::function<void(DateRangePicker&, DateRange)> Change;

    explicit DateRangePicker(DateRange initial = DateRange()) : range_(initial) {}

    void paint(Frame& f) override {
        if (f.dateRangePicker(id_.c_str(), range_, o_) && change_) change_(*this, range_);
    }
    DateRangePicker& onChange(Change c) { change_ = std::move(c); return *this; }
    DateRangePicker& setRange(DateRange v) { range_ = v; return *this; }
    DateRange range() const { return range_; }
    DateRangeOptions& options() { return o_; }
    void trigger() { if (change_) change_(*this, range_); }

private:
    DateRange range_;
    DateRangeOptions o_;
    Change change_;
};

class TimePicker : public Widget {
public:
    typedef std::function<void(TimePicker&, int, int)> Change;

    explicit TimePicker(int hour = 9, int minute = 30) : hour_(hour), minute_(minute) {}

    void paint(Frame& f) override {
        if (f.timePicker(id_.c_str(), hour_, minute_, o_) && change_)
            change_(*this, hour_, minute_);
    }
    TimePicker& onChange(Change c) { change_ = std::move(c); return *this; }
    TimePicker& setTime(int h, int m) { hour_ = h; minute_ = m; return *this; }
    int hour() const   { return hour_; }
    int minute() const { return minute_; }
    TimeOptions& options() { return o_; }
    void trigger() { if (change_) change_(*this, hour_, minute_); }

private:
    int hour_, minute_;
    TimeOptions o_;
    Change change_;
};

class TimeDial : public Widget {
public:
    typedef std::function<void(TimeDial&, int, int)> Change;

    explicit TimeDial(int hour = 9, int minute = 30, float size = 160.0f)
        : hour_(hour), minute_(minute), size_(size) {}

    void paint(Frame& f) override {
        if (f.timeDial(id_.c_str(), hour_, minute_, size_) && change_)
            change_(*this, hour_, minute_);
    }
    TimeDial& onChange(Change c) { change_ = std::move(c); return *this; }
    TimeDial& setTime(int h, int m) { hour_ = h; minute_ = m; return *this; }
    TimeDial& size(float v) { size_ = v; return *this; }
    int hour() const   { return hour_; }
    int minute() const { return minute_; }
    void trigger() { if (change_) change_(*this, hour_, minute_); }

private:
    int hour_, minute_;
    float size_;
    Change change_;
};

/* ------------------------------- Navigation --------------------------- */
/* CUI 'Navigation' section + the bottom TabBar from 'More components'.   */

class Tabs : public Widget {
public:
    typedef std::function<void(Tabs&, int)> Change;

    explicit Tabs(std::vector<std::string> items, int initial = 0)
        : items_(std::move(items)), index_(initial) {}

    void paint(Frame& f) override {
        std::vector<const char*> ptrs = detail::cStringArray(items_);
        if (f.tabs(id_.c_str(), ptrs.empty() ? nullptr : &ptrs[0],
                   static_cast<int>(items_.size()), index_, o_) && change_)
            change_(*this, index_);
    }
    Tabs& onChange(Change c) { change_ = std::move(c); return *this; }
    Tabs& setIndex(int v)    { index_ = v; return *this; }
    int index() const        { return index_; }
    TabsVariant variant() const {
        return o_.native().variant == CUI_TABS_PILL ? TabsVariant::Pill
                                                    : TabsVariant::Underline;
    }
    TabsOptions& options() { return o_; }
    void trigger(int i = 0) { index_ = i; if (change_) change_(*this, index_); }

private:
    std::vector<std::string> items_;
    int index_;
    TabsOptions o_;
    Change change_;
};

/* Sidebar item. Items sharing a group name share one gliding highlight. */
class NavItem : public Widget {
public:
    typedef std::function<void(NavItem&)> Action;

    explicit NavItem(std::string label, bool selected = false)
        : label_(std::move(label)), selected_(selected) {}

    void paint(Frame& f) override {
        o_.selected(selected_);
        if (f.navItem(key(label_).c_str(), o_)) {
            selected_ = true;
            if (action_) action_(*this);
        }
    }
    NavItem& onClick(Action a) { action_ = std::move(a); return *this; }
    NavItem& setSelected(bool v) { selected_ = v; return *this; }
    bool selected() const { return selected_; }
    NavOptions& options() { return o_; }
    void trigger() { selected_ = true; if (action_) action_(*this); }

private:
    std::string label_;
    bool selected_;
    NavOptions o_;
    Action action_;
};

/* Static section heading in a sidebar. */
class NavSection : public Widget {
public:
    explicit NavSection(std::string title) : title_(std::move(title)) {}
    void paint(Frame& f) override { f.navSection(title_.c_str()); }
    void setTitle(std::string v) { title_ = std::move(v); }
    const std::string& title() const { return title_; }
private:
    std::string title_;
};

/* Breadcrumb trail; clicking a crumb reports its zero-based index. */
class Breadcrumb : public Widget {
public:
    typedef std::function<void(Breadcrumb&, int)> Action;

    explicit Breadcrumb(std::vector<std::string> items)
        : items_(std::move(items)) {}

    void paint(Frame& f) override {
        std::vector<const char*> ptrs = detail::cStringArray(items_);
        int clicked = f.breadcrumb(ptrs.empty() ? nullptr : &ptrs[0],
                                   static_cast<int>(items_.size()));
        if (clicked >= 0 && action_) action_(*this, clicked);
    }
    Breadcrumb& onClick(Action a) { action_ = std::move(a); return *this; }
    void trigger(int i = 0) { if (action_) action_(*this, i); }
    std::size_t count() const { return items_.size(); }

private:
    std::vector<std::string> items_;
    Action action_;
};

class Pagination : public Widget {
public:
    typedef std::function<void(Pagination&, int)> Change;

    explicit Pagination(int pageCount, int initial = 0)
        : page_(initial), pageCount_(pageCount) {}

    void paint(Frame& f) override {
        if (f.pagination(id_.c_str(), page_, pageCount_) && change_)
            change_(*this, page_);
    }
    Pagination& onChange(Change c) { change_ = std::move(c); return *this; }
    Pagination& setPage(int v)     { page_ = v; return *this; }
    int page() const               { return page_; }
    int pageCount() const          { return pageCount_; }
    void trigger(int p = 0) { page_ = p; if (change_) change_(*this, page_); }

private:
    int page_, pageCount_;
    Change change_;
};

/* Process steps (display-only in CUI; the host owns `current`). */
class Stepper : public Widget {
public:
    explicit Stepper(std::vector<std::string> steps, int current = 0)
        : steps_(std::move(steps)), current_(current) {}

    void paint(Frame& f) override {
        std::vector<const char*> ptrs = detail::cStringArray(steps_);
        f.stepper(ptrs.empty() ? nullptr : &ptrs[0],
                  static_cast<int>(steps_.size()), current_);
    }
    Stepper& setCurrent(int v) { current_ = v; return *this; }
    int current() const        { return current_; }
    std::size_t count() const  { return steps_.size(); }

private:
    std::vector<std::string> steps_;
    int current_;
};

/* Bottom tab bar with a gliding pill; index owned by the widget. */
class TabBar : public Widget {
public:
    typedef std::function<void(TabBar&, int)> Change;

    explicit TabBar(std::vector<TabBarItem> items, int initial = 0)
        : items_(std::move(items)), selected_(initial) {}

    void paint(Frame& f) override {
        std::vector<cui_tab_bar_item> native;
        native.reserve(items_.size());
        for (std::size_t i = 0; i < items_.size(); ++i)
            native.push_back(items_[i].native());
        if (f.tabBar(id_.c_str(), native.empty() ? nullptr : &native[0],
                     static_cast<int>(native.size()), selected_, o_) && change_)
            change_(*this, selected_);
    }
    TabBar& onChange(Change c) { change_ = std::move(c); return *this; }
    TabBar& setSelected(int v) { selected_ = v; return *this; }
    int selected() const       { return selected_; }
    TabBarOptions& options()   { return o_; }
    void trigger(int i = 0) { selected_ = i; if (change_) change_(*this, selected_); }

private:
    std::vector<TabBarItem> items_;
    int selected_;
    TabBarOptions o_;
    Change change_;
};

/* --------------------------- Menus & popovers -------------------------- */
/* CUI 'Menus and popovers' section + the menu bar from 'App chrome'.       */

/* One selectable row inside a Menu / ContextMenu / MenuBarMenu. */
class MenuItem : public Widget {
public:
    typedef std::function<void(MenuItem&)> Action;

    explicit MenuItem(std::string label, MenuItemOptions opts = MenuItemOptions())
        : label_(std::move(label)), options_(opts), clicks_(0) {}

    void paint(Frame& f) override {
        MenuItemOptions o = options_;
        if (!enabled()) o.disabled(true);
        if (f.menuItem(key(label_), o)) trigger();
    }
    void trigger() { ++clicks_; if (action_) action_(*this); }

    MenuItem& onClick(Action a) { action_ = std::move(a); return *this; }
    MenuItemOptions& options()  { return options_; }
    int clicks() const          { return clicks_; }
    const std::string& label() const { return label_; }

private:
    std::string label_;
    MenuItemOptions options_;
    int clicks_;
    Action action_;
};

class MenuSeparator : public Widget {
public:
    void paint(Frame& f) override { f.menuSeparator(); }
};

/* Non-selectable heading inside a menu (handy for grouping commands). */
class MenuLabel : public Widget {
public:
    explicit MenuLabel(std::string text) : text_(std::move(text)) {}
    void paint(Frame& f) override { f.menuLabel(text_); }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
private:
    std::string text_;
};

/* Dropdown menu: a button that opens a popup of MenuItem children. */
class Menu : public Container {
public:
    explicit Menu(std::string label, MenuOptions opts = MenuOptions())
        : label_(std::move(label)), popupId_(key(label_)), options_(opts) {}

    void paint(Frame& f) override {
        MenuScope scope(f.native(), popupId_.c_str(), options_.native());
        if (scope.open()) paintChildren(f);
    }

    MenuOptions& options() { return options_; }

private:
    std::string label_, popupId_;
    MenuOptions options_;
};

/* Right-click menu. Put it directly after the widget it belongs to: CUI
 * anchors a context menu to the previously painted component. */
class ContextMenu : public Container {
public:
    explicit ContextMenu(std::string label = "context")
        : label_(std::move(label)), popupId_(key(label_)) {}

    void paint(Frame& f) override {
        ContextMenuScope scope(f.native(), popupId_.c_str());
        if (scope.open()) paintChildren(f);
    }

private:
    std::string label_, popupId_;
};

/* Popover anchored to the previous component. `open()` / `close()` /
 * `toggle()` queue an action; it is applied at the next paint, so a Button's
 * onClick callback can drive it without needing a Frame. */
class Popover : public Container {
public:
    enum class Action { None, Open, Close, Toggle };

    explicit Popover(std::string label = "popover", PopoverOptions opts = PopoverOptions())
        : label_(std::move(label)), popupId_(key(label_)), options_(opts),
          pending_(Action::None), open_(false) {}

    void paint(Frame& f) override {
        if (pending_ != Action::None) {
            switch (pending_) {
                case Action::Open:   f.popoverOpen(popupId_.c_str());   break;
                case Action::Close:  f.popoverClose(popupId_.c_str());  break;
                case Action::Toggle: f.popoverToggle(popupId_.c_str()); break;
                default: break;
            }
            pending_ = Action::None;
        }
        PopoverScope scope(f.native(), popupId_.c_str(), options_.native());
        open_ = scope.open();
        if (open_) paintChildren(f);
    }

    void open()   { pending_ = Action::Open; }
    void close()  { pending_ = Action::Close; }
    void toggle() { pending_ = Action::Toggle; }
    bool isOpen() const { return open_; }

    PopoverOptions& options() { return options_; }

private:
    std::string label_, popupId_;
    PopoverOptions options_;
    Action pending_;
    bool open_;
};

/* Application menu bar: holds MenuBarMenu children, one per top-level menu. */
class MenuBar : public Container {
public:
    explicit MenuBar(MenuBarOptions opts = MenuBarOptions())
        : options_(opts), barId_(key("menubar")) {}

    void paint(Frame& f) override {
        MenuBarScope scope(f.native(), barId_.c_str(), options_.native());
        paintChildren(f);
    }
    MenuBarOptions& options() { return options_; }

private:
    MenuBarOptions options_;
    std::string barId_;
};

/* One File/Edit/... menu inside a MenuBar; children are built when open. */
class MenuBarMenu : public Container {
public:
    explicit MenuBarMenu(std::string label, MenuBarMenuOptions opts = MenuBarMenuOptions())
        : label_(std::move(label)), menuId_(key(label_)), options_(opts) {}

    void paint(Frame& f) override {
        MenuBarMenuScope scope(f.native(), menuId_.c_str(), options_.native());
        if (scope.open()) paintChildren(f);
    }
    MenuBarMenuOptions& options() { return options_; }

private:
    std::string label_, menuId_;
    MenuBarMenuOptions options_;
};

/* Tooltip for the component painted just before this widget. */
class Tooltip : public Widget {
public:
    explicit Tooltip(std::string text) : text_(std::move(text)) {}
    void paint(Frame& f) override { f.tooltip(text_); }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
private:
    std::string text_;
};

/* Guided tour / onboarding overlay. Call after the controls it highlights;
 * a step's `target` is captured with Frame::lastId() after painting a control.
 * `step()` becomes -1 when the tour ends. */
class Tour : public Widget {
public:
    typedef std::function<void(Tour&, TourEvent)> Event;

    explicit Tour(std::vector<TourStep> steps, int initial = 0)
        : steps_(std::move(steps)), step_(initial), events_(0), tourId_(key("tour")) {}

    void paint(Frame& f) override {
        if (step_ < 0) return;
        std::vector<cui_tour_step> native;
        native.reserve(steps_.size());
        for (std::size_t i = 0; i < steps_.size(); ++i) native.push_back(steps_[i].native());
        TourEvent ev = f.tour(tourId_.c_str(),
            native.empty() ? nullptr : &native[0], static_cast<int>(native.size()),
            step_, options_);
        if (ev != TourEvent::None) {
            ++events_;
            if (event_) event_(*this, ev);
        }
    }

    Tour& onEvent(Event e)   { event_ = std::move(e); return *this; }
    Tour& options(TourOptions v) { options_ = v; return *this; }
    TourOptions& options()   { return options_; }
    Tour& start(int step = 0) { step_ = step; return *this; }
    Tour& stop()             { step_ = -1; return *this; }
    int step() const         { return step_; }
    int events() const       { return events_; }
    std::size_t count() const { return steps_.size(); }
    TourStep& stepAt(int i)  { return steps_[static_cast<std::size_t>(i)]; }

    /* Programmatic event (tests / custom navigation). */
    void trigger(TourEvent ev = TourEvent::Next) {
        ++events_;
        if (event_) event_(*this, ev);
    }

private:
    std::vector<TourStep> steps_;
    int step_, events_;
    std::string tourId_;
    TourOptions options_;
    Event event_;
};

/* -------------------------- Dialogs & feedback ------------------------- */
/* CUI 'Dialogs, sheets, toasts, alerts' + 'Feedback and display' sections. */

/* Modal dialog. `open()/close()` are state changes, not draw calls: CUI may
 * also set the flag to false when the user presses Esc or clicks outside. */
class Dialog : public Container {
public:
    typedef std::function<void(Dialog&)> StateCallback;

    explicit Dialog(std::string title, DialogOptions opts = DialogOptions(),
                    bool initiallyOpen = false)
        : title_(std::move(title)), dialogId_(key(title_)), options_(opts),
          open_(initiallyOpen) {}

    void paint(Frame& f) override {
        bool wasOpen = open_;
        DialogScope scope(f.native(), dialogId_.c_str(), &open_, options_.native());
        if (wasOpen && !open_ && onClose_) onClose_(*this);
        if (scope.open()) paintChildren(f);
    }

    void open() {
        if (open_) return;
        open_ = true;
        if (onOpen_) onOpen_(*this);
    }
    void close() {
        if (!open_) return;
        open_ = false;
        if (onClose_) onClose_(*this);
    }
    void toggle() { if (open_) close(); else open(); }

    Dialog& onOpen(StateCallback cb)  { onOpen_ = std::move(cb); return *this; }
    Dialog& onClose(StateCallback cb) { onClose_ = std::move(cb); return *this; }
    bool isOpen() const { return open_; }
    DialogOptions& options() { return options_; }

private:
    std::string title_, dialogId_;
    DialogOptions options_;
    bool open_;
    StateCallback onOpen_, onClose_;
};

/* Right-aligned row of dialog actions (OK / Cancel). */
class DialogFooter : public Container {
public:
    void paint(Frame& f) override {
        DialogFooterScope scope(f.native());
        paintChildren(f);
    }
};

/* Side sheet, sliding in from Right / Left / Bottom / Top. */
class Sheet : public Container {
public:
    typedef std::function<void(Sheet&)> StateCallback;

    explicit Sheet(std::string title, SheetOptions opts = SheetOptions(),
                   bool initiallyOpen = false)
        : title_(std::move(title)), sheetId_(key(title_)), options_(opts),
          open_(initiallyOpen) {}

    void paint(Frame& f) override {
        bool wasOpen = open_;
        SheetScope scope(f.native(), sheetId_.c_str(), &open_, options_.native());
        if (wasOpen && !open_ && onClose_) onClose_(*this);
        if (scope.open()) paintChildren(f);
    }

    void open() {
        if (open_) return;
        open_ = true;
        if (onOpen_) onOpen_(*this);
    }
    void close() {
        if (!open_) return;
        open_ = false;
        if (onClose_) onClose_(*this);
    }
    void toggle() { if (open_) close(); else open(); }

    Sheet& onOpen(StateCallback cb)  { onOpen_ = std::move(cb); return *this; }
    Sheet& onClose(StateCallback cb) { onClose_ = std::move(cb); return *this; }
    bool isOpen() const { return open_; }
    SheetOptions& options() { return options_; }

private:
    std::string title_, sheetId_;
    SheetOptions options_;
    bool open_;
    StateCallback onOpen_, onClose_;
};

/* Toast notification. `show()` queues one toast; the action callback fires
 * when CUI reports that its action button was clicked on a later frame. */
class Toast : public Widget {
public:
    typedef std::function<void(Toast&)> Action;

    explicit Toast(std::string title, ToastOptions opts = ToastOptions())
        : title_(std::move(title)), options_(opts), handle_(-1),
          pending_(false), actions_(0) {}

    void paint(Frame& f) override {
        if (handle_ >= 0 && f.toastActionClicked(handle_)) trigger();
        if (pending_) {
            handle_ = f.toast(title_, options_);
            pending_ = false;
        }
    }

    void show() { pending_ = true; }
    void dismiss(Frame& f) { if (handle_ >= 0) f.toastDismiss(handle_); }
    void trigger() { ++actions_; if (action_) action_(*this); }

    Toast& onAction(Action a) { action_ = std::move(a); return *this; }
    int handle() const   { return handle_; }
    int actions() const  { return actions_; }
    const std::string& title() const { return title_; }
    ToastOptions& options() { return options_; }

private:
    std::string title_;
    ToastOptions options_;
    int handle_;
    bool pending_;
    int actions_;
    Action action_;
};

/* Inline alert; disappears when the user dismisses it (if dismissible). */
class Alert : public Widget {
public:
    typedef std::function<void(Alert&)> Dismissed;

    explicit Alert(std::string title, AlertOptions opts = AlertOptions())
        : title_(std::move(title)), options_(opts), dismissed_(false) {}

    void paint(Frame& f) override {
        if (dismissed_) return;
        if (!f.alert(title_, options_)) {
            dismissed_ = true;
            if (onDismiss_) onDismiss_(*this);
        }
    }

    Alert& onDismiss(Dismissed cb) { onDismiss_ = std::move(cb); return *this; }
    void reset()  { dismissed_ = false; }
    void trigger() { dismissed_ = true; if (onDismiss_) onDismiss_(*this); }
    bool dismissed() const { return dismissed_; }
    AlertOptions& options() { return options_; }

private:
    std::string title_;
    AlertOptions options_;
    bool dismissed_;
    Dismissed onDismiss_;
};

class Badge : public Widget {
public:
    explicit Badge(std::string text, BadgeOptions opts = BadgeOptions())
        : text_(std::move(text)), options_(opts) {}
    void paint(Frame& f) override { f.badge(text_, options_); }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
    BadgeOptions& options() { return options_; }
private:
    std::string text_;
    BadgeOptions options_;
};

class Progress : public Widget {
public:
    explicit Progress(float value = 0.0f, ProgressOptions opts = ProgressOptions())
        : value_(value), options_(opts) {}
    void paint(Frame& f) override { f.progress(value_, options_); }
    void setValue(float v) { value_ = v; }
    float value() const { return value_; }
    ProgressOptions& options() { return options_; }
private:
    float value_;
    ProgressOptions options_;
};

class ProgressRing : public Widget {
public:
    explicit ProgressRing(std::string label, float value = 0.0f, float size = 72.0f)
        : label_(std::move(label)), value_(value), size_(size) {}
    void paint(Frame& f) override { f.progressRing(label_, value_, size_); }
    void setValue(float v) { value_ = v; }
    float value() const { return value_; }
private:
    std::string label_;
    float value_, size_;
};

class Spinner : public Widget {
public:
    explicit Spinner(float size = 20.0f) : size_(size) {}
    void paint(Frame& f) override { f.spinner(size_); }
private:
    float size_;
};

/* Grey placeholder block used while content is loading. */
class Skeleton : public Widget {
public:
    explicit Skeleton(Size width = Size::fill(), float height = 14.0f)
        : width_(width), height_(height) {}
    void paint(Frame& f) override { f.skeleton(width_, height_); }
private:
    Size width_;
    float height_;
};

/* Announcement banner across the top of a view, with optional action. */
class Banner : public Widget {
public:
    typedef std::function<void(Banner&)> Action;

    explicit Banner(std::string text, BannerOptions opts = BannerOptions(),
                    bool initiallyOpen = true)
        : text_(std::move(text)), options_(opts), open_(initiallyOpen), clicks_(0) {}

    void paint(Frame& f) override {
        if (!open_) return;
        if (f.banner(text_, open_, options_)) trigger();
    }
    void trigger() { ++clicks_; if (action_) action_(*this); }

    Banner& onAction(Action a) { action_ = std::move(a); return *this; }
    void show() { open_ = true; }
    void hide() { open_ = false; }
    bool isOpen() const { return open_; }
    int clicks() const { return clicks_; }
    BannerOptions& options() { return options_; }

private:
    std::string text_;
    BannerOptions options_;
    bool open_;
    int clicks_;
    Action action_;
};

/* ----------------------------- Data display ---------------------------- */
/* CUI 'Data display' section (accordion / tree / list / virtual list /
 * table) plus the small display components from 'More components'.        */

/* Collapsible section. The open flag lives in the widget; CUI writes it
 * when the header is clicked. */
class Accordion : public Container {
public:
    typedef std::function<void(Accordion&, bool)> Toggle;

    explicit Accordion(std::string title, bool initiallyOpen = false)
        : title_(std::move(title)), accordionId_(key(title_)), open_(initiallyOpen) {}

    void paint(Frame& f) override {
        bool wasOpen = open_;
        AccordionScope scope(f.native(), accordionId_.c_str(), &open_);
        if (wasOpen != open_ && onToggle_) onToggle_(*this, open_);
        if (scope.open()) paintChildren(f);
    }

    void open() {
        if (open_) return;
        open_ = true;
        if (onToggle_) onToggle_(*this, true);
    }
    void close() {
        if (!open_) return;
        open_ = false;
        if (onToggle_) onToggle_(*this, false);
    }
    void toggle() { if (open_) close(); else open(); }
    bool isOpen() const { return open_; }
    Accordion& onToggle(Toggle cb) { onToggle_ = std::move(cb); return *this; }

private:
    std::string title_, accordionId_;
    bool open_;
    Toggle onToggle_;
};

/* Tree node with child nodes nested inside it. */
class TreeNode : public Container {
public:
    typedef std::function<void(TreeNode&)> Click;
    typedef std::function<void(TreeNode&, bool)> Toggle;

    explicit TreeNode(std::string label, bool initiallyOpen = false,
                      TreeOptions opts = TreeOptions())
        : label_(std::move(label)), nodeId_(key(label_)), options_(opts),
          open_(initiallyOpen), clicks_(0) {}

    void paint(Frame& f) override {
        bool wasOpen = open_;
        TreeScope scope(f.native(), nodeId_.c_str(), &open_, options_.native());
        /* Consume this before painting children: nested trees overwrite CUI's
         * one-frame "tree was clicked" flag. */
        if (f.treeClicked()) trigger();
        if (wasOpen != open_ && onToggle_) onToggle_(*this, open_);
        if (scope.open()) paintChildren(f);
    }

    void trigger() { ++clicks_; if (onClick_) onClick_(*this); }
    void expand() {
        if (open_) return;
        open_ = true;
        if (onToggle_) onToggle_(*this, true);
    }
    void collapse() {
        if (!open_) return;
        open_ = false;
        if (onToggle_) onToggle_(*this, false);
    }
    bool isOpen() const { return open_; }
    int clicks() const { return clicks_; }
    TreeNode& onClick(Click cb)  { onClick_ = std::move(cb); return *this; }
    TreeNode& onToggle(Toggle cb){ onToggle_ = std::move(cb); return *this; }
    TreeOptions& options() { return options_; }

private:
    std::string label_, nodeId_;
    TreeOptions options_;
    bool open_;
    int clicks_;
    Click onClick_;
    Toggle onToggle_;
};

/* Selectable row with icon / subtitle / trailing text. */
class ListItem : public Widget {
public:
    typedef std::function<void(ListItem&)> Select;

    explicit ListItem(std::string title, ListItemOptions opts = ListItemOptions())
        : title_(std::move(title)), options_(opts), clicks_(0) {}

    void paint(Frame& f) override {
        if (f.listItem(key(title_), options_)) trigger();
    }
    void trigger() { ++clicks_; if (onSelect_) onSelect_(*this); }

    ListItem& onSelect(Select cb) { onSelect_ = std::move(cb); return *this; }
    void setSelected(bool v) { options_.selected(v); }
    bool selected() const { return options_.native().selected; }
    int clicks() const { return clicks_; }
    ListItemOptions& options() { return options_; }

private:
    std::string title_;
    ListItemOptions options_;
    int clicks_;
    Select onSelect_;
};

/* Virtual list: only rows in [first(), last()) are built, via a callback.
 * Good for very large lists without creating thousands of widgets. */
class VirtualList : public Widget {
public:
    typedef std::function<void(Frame&, int)> RowBuilder;

    explicit VirtualList(std::string id, int count, float rowHeight = 36.0f,
                         Size height = Size::fill())
        : id_(std::move(id)), listId_(key(id_)), count_(count), rowHeight_(rowHeight),
          height_(height), first_(0), last_(0) {}

    void paint(Frame& f) override {
        VirtualListScope scope(f.native(), listId_.c_str(), count_, rowHeight_,
                               height_, first_, last_);
        if (onBuild_) {
            for (int i = first_; i < last_; ++i) onBuild_(f, i);
        }
    }

    VirtualList& onBuild(RowBuilder cb) { onBuild_ = std::move(cb); return *this; }
    int count() const { return count_; }
    void setCount(int v) { count_ = v; }
    int first() const { return first_; }
    int last() const { return last_; }

private:
    std::string id_, listId_;
    int count_;
    float rowHeight_;
    Size height_;
    int first_, last_;
    RowBuilder onBuild_;
};

/* One cell of a TableRow: text only, or an RAII cell containing widgets. */
class TableCell : public Container {
public:
    explicit TableCell(std::string text = std::string()) : text_(std::move(text)) {}
    void paint(Frame& f) override {
        if (text_.empty()) {
            f.tableCell();
            paintChildren(f);
        } else {
            f.tableCellText(text_);
        }
    }
    void setText(std::string v) { text_ = std::move(v); }
private:
    std::string text_;
};

class TableRow : public Container {
public:
    typedef std::function<void(TableRow&)> Click;

    explicit TableRow(bool selected = false) : selected_(selected), clicks_(0) {}
    void paint(Frame& f) override {
        if (f.tableRow(selected_)) trigger();
        paintChildren(f);
    }
    void trigger() { ++clicks_; if (onClick_) onClick_(*this); }

    TableCell& cell(std::string text) { return add<TableCell>(std::move(text)); }
    /* Add a custom widget inside its own table cell. */
    template <typename T, typename... Args>
    T& cellWidget(Args&&... args) {
        TableCell& c = add<TableCell>();
        return c.add<T>(std::forward<Args>(args)...);
    }

    TableRow& onClick(Click cb) { onClick_ = std::move(cb); return *this; }
    void setSelected(bool v) { selected_ = v; }
    bool selected() const { return selected_; }
    int clicks() const { return clicks_; }

private:
    bool selected_;
    int clicks_;
    Click onClick_;
};

/* Table with sortable headers and TableRow children. */
class Table : public Container {
public:
    typedef std::function<void(Table&, int, bool)> SortCallback;

    explicit Table(std::string id, std::vector<TableColumn> columns,
                   TableOptions opts = TableOptions(),
                   int sortColumn = -1, bool descending = false)
        : id_(std::move(id)), tableId_(key(id_)), columns_(std::move(columns)),
          options_(opts), sort_() {
        sort_.column = sortColumn;
        sort_.descending = descending;
    }

    void paint(Frame& f) override {
        std::vector<cui_table_column> native;
        native.reserve(columns_.size());
        for (std::size_t i = 0; i < columns_.size(); ++i) native.push_back(columns_[i].native());

        int oldColumn = sort_.column;
        bool oldDescending = sort_.descending;
        cui_table_opts opts = options_.native();
        opts.sort = &sort_;
        TableScope scope(f.native(), tableId_.c_str(),
                         native.empty() ? nullptr : &native[0],
                         static_cast<int>(native.size()), opts);
        if ((oldColumn != sort_.column || oldDescending != sort_.descending) && onSort_) {
            onSort_(*this, sort_.column, sort_.descending);
        }
        if (scope.open()) paintChildren(f);
    }

    Table& onSort(SortCallback cb) { onSort_ = std::move(cb); return *this; }
    int sortColumn() const { return sort_.column; }
    bool sortDescending() const { return sort_.descending; }
    void setSort(int column, bool descending) {
        sort_.column = column; sort_.descending = descending;
    }
    TableOptions& options() { return options_; }

private:
    std::string id_, tableId_;
    std::vector<TableColumn> columns_;
    TableOptions options_;
    cui_table_sort sort_;
    SortCallback onSort_;
};

/* Empty state with an optional action button. */
class EmptyState : public Widget {
public:
    typedef std::function<void(EmptyState&)> Action;

    explicit EmptyState(std::string title, EmptyOptions opts = EmptyOptions())
        : title_(std::move(title)), options_(opts), clicks_(0) {}

    void paint(Frame& f) override {
        if (f.emptyState(key(title_), options_)) trigger();
    }
    void trigger() { ++clicks_; if (action_) action_(*this); }
    EmptyState& onAction(Action a) { action_ = std::move(a); return *this; }
    int clicks() const { return clicks_; }
private:
    std::string title_;
    EmptyOptions options_;
    int clicks_;
    Action action_;
};

/* Activity timeline row. */
class TimelineItem : public Widget {
public:
    explicit TimelineItem(std::string title, TimelineOptions opts = TimelineOptions())
        : title_(std::move(title)), options_(opts) {}
    void paint(Frame& f) override { f.timelineItem(key(title_), options_); }
    TimelineOptions& options() { return options_; }
private:
    std::string title_;
    TimelineOptions options_;
};

/* --------------------------------------------------------------------- */
/* Charts & images                                                         */
/* --------------------------------------------------------------------- */
namespace detail {
inline std::vector<cui_series> nativeSeries(const std::vector<Series>& v) {
    std::vector<cui_series> out;
    out.reserve(v.size());
    for (std::size_t i = 0; i < v.size(); ++i) out.push_back(v[i].native());
    return out;
}
inline std::vector<cui_viz_item> nativeViz(const std::vector<VizItem>& v) {
    std::vector<cui_viz_item> out;
    out.reserve(v.size());
    for (std::size_t i = 0; i < v.size(); ++i) out.push_back(v[i].native());
    return out;
}
inline std::vector<cui_scatter_series> nativeScatter(const std::vector<ScatterSeries>& v) {
    std::vector<cui_scatter_series> out;
    out.reserve(v.size());
    for (std::size_t i = 0; i < v.size(); ++i) out.push_back(v[i].native());
    return out;
}
inline std::vector<cui_candle> nativeCandles(const std::vector<Candle>& v) {
    std::vector<cui_candle> out;
    out.reserve(v.size());
    for (std::size_t i = 0; i < v.size(); ++i) out.push_back(v[i].native());
    return out;
}
inline std::vector<cui_sankey_link> nativeLinks(const std::vector<SankeyLink>& v) {
    std::vector<cui_sankey_link> out;
    out.reserve(v.size());
    for (std::size_t i = 0; i < v.size(); ++i) out.push_back(v[i].native());
    return out;
}
} // namespace detail

/* Shared base for chart widgets whose C API returns the clicked mark index.
 * Keeps onClick()/lastIndex()/clicks() uniform across all chart types. */
template <typename Derived>
class ChartClickBase : public Widget {
public:
    typedef std::function<void(Derived&, int)> Click;

    void paint(Frame& f) override {
        int hit = static_cast<Derived*>(this)->draw(f);
        if (hit >= 0) trigger(hit);
    }
    void trigger(int index) {
        ++clicks_;
        last_index_ = index;
        if (onClick_) onClick_(static_cast<Derived&>(*this), index);
    }
    Derived& onClick(Click cb) { onClick_ = std::move(cb); return static_cast<Derived&>(*this); }
    int clicks() const     { return clicks_; }
    int lastIndex() const  { return last_index_; }
protected:
    ChartClickBase() : clicks_(0), last_index_(-1) {}
private:
    int clicks_, last_index_;
    Click onClick_;
};

class LineChart : public ChartClickBase<LineChart> {
public:
    LineChart(std::string id, std::vector<Series> series, ChartOptions opts = ChartOptions())
        : series_(std::move(series)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        std::vector<cui_series> ns = detail::nativeSeries(series_);
        f.lineChart(id_.c_str(), ns.empty() ? nullptr : &ns[0], (int)ns.size(), options_);
        return -1; /* line/bar/donut do not report clicks in CUI */
    }
    std::vector<Series>& series() { return series_; }
    ChartOptions& options() { return options_; }
private:
    std::vector<Series> series_;
    ChartOptions options_;
};

class BarChart : public ChartClickBase<BarChart> {
public:
    BarChart(std::string id, std::vector<Series> series, ChartOptions opts = ChartOptions())
        : series_(std::move(series)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        std::vector<cui_series> ns = detail::nativeSeries(series_);
        f.barChart(id_.c_str(), ns.empty() ? nullptr : &ns[0], (int)ns.size(), options_);
        return -1;
    }
    std::vector<Series>& series() { return series_; }
    ChartOptions& options() { return options_; }
private:
    std::vector<Series> series_;
    ChartOptions options_;
};

class DonutChart : public ChartClickBase<DonutChart> {
public:
    DonutChart(std::string id, std::vector<float> values, std::vector<std::string> labels,
               ChartOptions opts = ChartOptions())
        : values_(std::move(values)), labels_(std::move(labels)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        std::vector<const char*> lbl = detail::cStringArray(labels_);
        f.donutChart(id_.c_str(), values_.empty() ? nullptr : &values_[0],
                     lbl.empty() ? nullptr : &lbl[0], (int)values_.size(), options_);
        return -1;
    }
    std::vector<float>& values() { return values_; }
    ChartOptions& options() { return options_; }
private:
    std::vector<float> values_;
    std::vector<std::string> labels_;
    ChartOptions options_;
};

/* Minimal, non-interactive charts: sparkline / gauge / radial gauge. */
class Sparkline : public Widget {
public:
    Sparkline(std::vector<float> values, Size width = Size::px(120), float height = 32.0f,
              Color color = Color())
        : values_(std::move(values)), width_(width), height_(height), color_(color) {}
    void paint(Frame& f) override {
        f.sparkline(values_.empty() ? nullptr : &values_[0], (int)values_.size(),
                    width_, height_, color_);
    }
    std::vector<float>& values() { return values_; }
private:
    std::vector<float> values_;
    Size width_;
    float height_;
    Color color_;
};

class Gauge : public Widget {
public:
    Gauge(std::string label, float value, float size = 120.0f)
        : label_(std::move(label)), value_(value), size_(size) {}
    void paint(Frame& f) override { f.gauge(label_.c_str(), value_, size_); }
    void setValue(float v) { value_ = v; }
    float value() const { return value_; }
private:
    std::string label_;
    float value_, size_;
};

class RadialGauge : public Widget {
public:
    RadialGauge(std::string id, float value, float min, float max,
                RadialGaugeOptions opts = RadialGaugeOptions())
        : value_(value), min_(min), max_(max), options_(opts) { (void)id; }
    void paint(Frame& f) override {
        f.radialGauge(id_.c_str(), value_, min_, max_, options_);
    }
    void setValue(float v) { value_ = v; }
    float value() const { return value_; }
    RadialGaugeOptions& options() { return options_; }
private:
    float value_, min_, max_;
    RadialGaugeOptions options_;
};

/* Heatmap (matrix) with click reporting. */
class Heatmap : public ChartClickBase<Heatmap> {
public:
    Heatmap(std::string id, std::vector<float> values, int rows, int cols,
            HeatmapOptions opts = HeatmapOptions())
        : values_(std::move(values)), rows_(rows), cols_(cols), options_(opts) { (void)id; }
    int draw(Frame& f) {
        return f.heatmap(id_.c_str(), values_.empty() ? nullptr : &values_[0],
                         rows_, cols_, options_);
    }
private:
    std::vector<float> values_;
    int rows_, cols_;
    HeatmapOptions options_;
};

class CalendarHeatmap : public ChartClickBase<CalendarHeatmap> {
public:
    CalendarHeatmap(std::string id, Date start, std::vector<float> values,
                    CalendarHeatmapOptions opts = CalendarHeatmapOptions())
        : start_(start.native()), values_(std::move(values)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        return f.calendarHeatmap(id_.c_str(), start_,
                                 values_.empty() ? nullptr : &values_[0],
                                 (int)values_.size(), options_);
    }
private:
    cui_date start_;
    std::vector<float> values_;
    CalendarHeatmapOptions options_;
};

class Treemap : public ChartClickBase<Treemap> {
public:
    Treemap(std::string id, std::vector<VizItem> items, TreemapOptions opts = TreemapOptions())
        : items_(std::move(items)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        std::vector<cui_viz_item> ni = detail::nativeViz(items_);
        return f.treemap(id_.c_str(), ni.empty() ? nullptr : &ni[0], (int)ni.size(), options_);
    }
private:
    std::vector<VizItem> items_;
    TreemapOptions options_;
};

class RadarChart : public ChartClickBase<RadarChart> {
public:
    RadarChart(std::string id, std::vector<Series> series, std::vector<std::string> axes,
               RadarOptions opts = RadarOptions())
        : series_(std::move(series)), axes_(std::move(axes)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        std::vector<cui_series> ns = detail::nativeSeries(series_);
        std::vector<const char*> ax = detail::cStringArray(axes_);
        return f.radarChart(id_.c_str(), ns.empty() ? nullptr : &ns[0], (int)ns.size(),
                            ax.empty() ? nullptr : &ax[0], (int)ax.size(), options_);
    }
private:
    std::vector<Series> series_;
    std::vector<std::string> axes_;
    RadarOptions options_;
};

class Funnel : public ChartClickBase<Funnel> {
public:
    Funnel(std::string id, std::vector<VizItem> stages, FunnelOptions opts = FunnelOptions())
        : stages_(std::move(stages)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        std::vector<cui_viz_item> ni = detail::nativeViz(stages_);
        return f.funnel(id_.c_str(), ni.empty() ? nullptr : &ni[0], (int)ni.size(), options_);
    }
private:
    std::vector<VizItem> stages_;
    FunnelOptions options_;
};

class Sankey : public ChartClickBase<Sankey> {
public:
    Sankey(std::string id, std::vector<std::string> nodes, std::vector<SankeyLink> links,
           SankeyOptions opts = SankeyOptions())
        : nodes_(std::move(nodes)), links_(std::move(links)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        std::vector<const char*> nn = detail::cStringArray(nodes_);
        std::vector<cui_sankey_link> nl = detail::nativeLinks(links_);
        return f.sankey(id_.c_str(), nn.empty() ? nullptr : &nn[0], (int)nn.size(),
                        nl.empty() ? nullptr : &nl[0], (int)nl.size(), options_);
    }
private:
    std::vector<std::string> nodes_;
    std::vector<SankeyLink> links_;
    SankeyOptions options_;
};

class Waffle : public ChartClickBase<Waffle> {
public:
    Waffle(std::string id, std::vector<VizItem> items, WaffleOptions opts = WaffleOptions())
        : items_(std::move(items)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        std::vector<cui_viz_item> ni = detail::nativeViz(items_);
        return f.waffle(id_.c_str(), ni.empty() ? nullptr : &ni[0], (int)ni.size(), options_);
    }
private:
    std::vector<VizItem> items_;
    WaffleOptions options_;
};

class SplitBar : public ChartClickBase<SplitBar> {
public:
    SplitBar(std::string id, std::vector<VizItem> items, SplitBarOptions opts = SplitBarOptions())
        : items_(std::move(items)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        std::vector<cui_viz_item> ni = detail::nativeViz(items_);
        return f.splitBar(id_.c_str(), ni.empty() ? nullptr : &ni[0], (int)ni.size(), options_);
    }
private:
    std::vector<VizItem> items_;
    SplitBarOptions options_;
};

class BarList : public ChartClickBase<BarList> {
public:
    BarList(std::string id, std::vector<VizItem> items, BarListOptions opts = BarListOptions())
        : items_(std::move(items)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        std::vector<cui_viz_item> ni = detail::nativeViz(items_);
        return f.barList(id_.c_str(), ni.empty() ? nullptr : &ni[0], (int)ni.size(), options_);
    }
private:
    std::vector<VizItem> items_;
    BarListOptions options_;
};

class ActivityRings : public ChartClickBase<ActivityRings> {
public:
    ActivityRings(std::string id, std::vector<VizItem> rings, RingsOptions opts = RingsOptions())
        : rings_(std::move(rings)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        std::vector<cui_viz_item> ni = detail::nativeViz(rings_);
        return f.activityRings(id_.c_str(), ni.empty() ? nullptr : &ni[0], (int)ni.size(), options_);
    }
private:
    std::vector<VizItem> rings_;
    RingsOptions options_;
};

class ScatterChart : public ChartClickBase<ScatterChart> {
public:
    ScatterChart(std::string id, std::vector<ScatterSeries> series,
                 ScatterOptions opts = ScatterOptions())
        : series_(std::move(series)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        std::vector<cui_scatter_series> ns = detail::nativeScatter(series_);
        return f.scatterChart(id_.c_str(), ns.empty() ? nullptr : &ns[0],
                              (int)ns.size(), options_);
    }
private:
    std::vector<ScatterSeries> series_;
    ScatterOptions options_;
};

class Candlestick : public ChartClickBase<Candlestick> {
public:
    Candlestick(std::string id, std::vector<Candle> candles,
                CandlestickOptions opts = CandlestickOptions())
        : candles_(std::move(candles)), options_(opts) { (void)id; }
    int draw(Frame& f) {
        std::vector<cui_candle> nc = detail::nativeCandles(candles_);
        return f.candlestick(id_.c_str(), nc.empty() ? nullptr : &nc[0],
                             (int)nc.size(), options_);
    }
private:
    std::vector<Candle> candles_;
    CandlestickOptions options_;
};

/* Image widget: loads a path lazily on first paint, or takes an existing
 * Texture. Textures belong to the CUI context and need no manual destroy. */
class Image : public Widget {
public:
    explicit Image(std::string path, ImageOptions opts = ImageOptions())
        : path_(std::move(path)), options_(opts), loaded_(false) {}
    explicit Image(Texture tex, ImageOptions opts = ImageOptions())
        : tex_(tex), options_(opts), loaded_(tex.valid()) {}
    void paint(Frame& f) override {
        if (!loaded_ && !path_.empty()) {
            tex_ = f.imageLoad(path_.c_str());
            loaded_ = true;
        }
        if (tex_.valid()) f.image(tex_.native(), options_);
    }
    Texture& texture() { return tex_; }
    ImageOptions& options() { return options_; }
private:
    std::string path_;
    Texture tex_;
    ImageOptions options_;
    bool loaded_;
};

/* Shared lazy texture loader for the interactive image widgets. */
class ImageWidgetBase : public Widget {
public:
    explicit ImageWidgetBase(Texture tex, std::string path)
        : tex_(tex), path_(std::move(path)), loaded_(tex.valid()) {}
protected:
    void ensureLoaded(Frame& f) {
        if (!loaded_ && !path_.empty()) {
            tex_ = f.imageLoad(path_.c_str());
            loaded_ = true;
        }
    }
    Texture tex_;
    std::string path_;
    bool loaded_;
};

class ImageView : public ImageWidgetBase {
public:
    typedef std::function<void(ImageView&)> Change;
    ImageView(Texture tex, ImageViewOptions opts = ImageViewOptions())
        : ImageWidgetBase(tex, std::string()), options_(opts) {}
    explicit ImageView(std::string path, ImageViewOptions opts = ImageViewOptions())
        : ImageWidgetBase(Texture(), std::move(path)), options_(opts) {}
    void paint(Frame& f) override {
        ensureLoaded(f);
        if (!tex_.valid()) return;
        cui_image_view& v = view_.nativeRef();
        if (f.imageViewer(id_.c_str(), tex_.native(), tex_.width(), tex_.height(), v, options_)) {
            view_.sync();
            if (onChange_) onChange_(*this);
        }
    }
    ImageView& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    ImageViewOptions& options() { return options_; }
    float zoom() const { return view_.zoom(); }
private:
    ImageViewOptions options_;
    ImageViewState view_;
    Change onChange_;
};

class ImageCompare : public ImageWidgetBase {
public:
    typedef std::function<void(ImageCompare&)> Change;
    ImageCompare(Texture before, Texture after, CompareOptions opts = CompareOptions())
        : ImageWidgetBase(before, std::string()), after_(after), pos_(0.5f), options_(opts) {}
    ImageCompare(std::string before_path, std::string after_path,
                 CompareOptions opts = CompareOptions())
        : ImageWidgetBase(Texture(), std::move(before_path)),
          after_path_(std::move(after_path)), pos_(0.5f), options_(opts) {}
    void paint(Frame& f) override {
        ensureLoaded(f);
        if (!after_path_.empty() && !after_.valid()) {
            after_ = f.imageLoad(after_path_.c_str());
        }
        if (!tex_.valid() || !after_.valid()) return;
        if (f.imageCompare(id_.c_str(), tex_.native(), after_.native(), pos_, options_)) {
            if (onChange_) onChange_(*this);
        }
    }
    ImageCompare& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void setPosition(float v) { pos_ = v; }
    float position() const { return pos_; }
    CompareOptions& options() { return options_; }
private:
    Texture after_;
    std::string after_path_;
    float pos_;
    CompareOptions options_;
    Change onChange_;
};

class Cropper : public ImageWidgetBase {
public:
    typedef std::function<void(Cropper&)> Change;
    Cropper(Texture tex, CropperOptions opts = CropperOptions())
        : ImageWidgetBase(tex, std::string()), options_(opts), crop_(cui_rect()) {}
    explicit Cropper(std::string path, CropperOptions opts = CropperOptions())
        : ImageWidgetBase(Texture(), std::move(path)), options_(opts), crop_(cui_rect()) {}
    void paint(Frame& f) override {
        ensureLoaded(f);
        if (!tex_.valid()) return;
        if (f.cropper(id_.c_str(), tex_.native(), tex_.width(), tex_.height(), crop_, options_)) {
            if (onChange_) onChange_(*this);
        }
    }
    Cropper& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    CropperOptions& options() { return options_; }
    cui_rect& crop() { return crop_; }
private:
    CropperOptions options_;
    cui_rect crop_;
    Change onChange_;
};

class Avatar : public Widget {
public:
    explicit Avatar(std::string name, AvatarOptions opts = AvatarOptions())
        : name_(std::move(name)), options_(opts) {}
    void paint(Frame& f) override { f.avatar(name_.c_str(), options_); }
    const std::string& name() const { return name_; }
    AvatarOptions& options() { return options_; }
private:
    std::string name_;
    AvatarOptions options_;
};

class AvatarGroup : public Widget {
public:
    AvatarGroup(std::vector<std::string> names, int max_visible = 4, float size = 28.0f)
        : names_(std::move(names)), max_visible_(max_visible), size_(size) {}
    void paint(Frame& f) override {
        std::vector<const char*> np = detail::cStringArray(names_);
        f.avatarGroup(np.empty() ? nullptr : &np[0], (int)np.size(), max_visible_, size_);
    }
private:
    std::vector<std::string> names_;
    int max_visible_;
    float size_;
};

/* --------------------------------------------------------------------- */
/* Developer tools                                                         */
/* --------------------------------------------------------------------- */

/* Spotlight-style command palette. Open state is owned; onChange reports the
 * chosen command index (or -1 when dismissed). */
class CommandPalette : public Widget {
public:
    typedef std::function<void(CommandPalette&, int)> Change;
    CommandPalette(std::vector<Command> commands, bool initially_open = false)
        : commands_(std::move(commands)), open_(initially_open), chosen_(-1) {}
    void paint(Frame& f) override {
        std::vector<cui_command> nc;
        nc.reserve(commands_.size());
        for (std::size_t i = 0; i < commands_.size(); ++i) nc.push_back(commands_[i].native());
        int idx = f.commandPalette(open_, nc.empty() ? nullptr : &nc[0], (int)nc.size());
        if (idx >= 0) { chosen_ = idx; if (onChange_) onChange_(*this, idx); }
    }
    CommandPalette& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void setOpen(bool v) { open_ = v; }
    bool isOpen() const { return open_; }
    int chosen() const { return chosen_; }
    void trigger(int index = 0) { chosen_ = index; if (onChange_) onChange_(*this, index); }
private:
    std::vector<Command> commands_;
    bool open_;
    int chosen_;
    Change onChange_;
};

/* Read-only syntax-highlighted code block. */
class CodeBlock : public Widget {
public:
    CodeBlock(std::string code, CodeOptions opts = CodeOptions())
        : code_(std::move(code)), options_(opts) {}
    void paint(Frame& f) override { f.codeBlock(id_.c_str(), code_.c_str(), options_); }
    void setCode(std::string v) { code_ = std::move(v); }
    CodeOptions& options() { return options_; }
private:
    std::string code_;
    CodeOptions options_;
};

/* Collapsible JSON tree; onValid reports whether the text parsed. */
class JsonView : public Widget {
public:
    typedef std::function<void(JsonView&, bool)> ValidChanged;
    JsonView(std::string json, JsonOptions opts = JsonOptions())
        : json_(std::move(json)), options_(opts), last_valid_(true) {}
    void paint(Frame& f) override {
        bool valid = f.jsonView(id_.c_str(), json_.c_str(), options_);
        if (valid != last_valid_) {
            last_valid_ = valid;
            if (onValidChanged_) onValidChanged_(*this, valid);
        }
    }
    void setJson(std::string v) { json_ = std::move(v); }
    JsonView& onValidChanged(ValidChanged cb) { onValidChanged_ = std::move(cb); return *this; }
    bool isValid() const { return last_valid_; }
    JsonOptions& options() { return options_; }
private:
    std::string json_;
    JsonOptions options_;
    bool last_valid_;
    ValidChanged onValidChanged_;
};

/* Markdown view. Copies frame-memory strings from the result, fires onLink
 * /onTask, and applies a task toggle back into the owned text. */
class Markdown : public Widget {
public:
    typedef std::function<void(Markdown&, const std::string&)> LinkAction;
    typedef std::function<void(Markdown&, int, bool)> TaskAction;
    Markdown(std::string text, MarkdownOptions opts = MarkdownOptions())
        : text_(std::move(text)), options_(opts) {}
    void paint(Frame& f) override {
        MarkdownResult r = f.markdown(id_.c_str(), text_.c_str(), options_);
        result_ = r;
        if (r.hasLink() && onLink_) onLink_(*this, r.link());
        if (r.hasTask()) {
            if (onTask_) onTask_(*this, r.taskOffset(), r.taskChecked());
            if (!text_.empty()) Frame::markdownApplyTask(text_, r);
        }
    }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
    Markdown& onLink(LinkAction cb) { onLink_ = std::move(cb); return *this; }
    Markdown& onTask(TaskAction cb) { onTask_ = std::move(cb); return *this; }
    const MarkdownResult& result() const { return result_; }
    MarkdownOptions& options() { return options_; }
    void triggerLink(std::string url) { if (onLink_) onLink_(*this, url); }
private:
    std::string text_;
    MarkdownOptions options_;
    MarkdownResult result_;
    LinkAction onLink_;
    TaskAction onTask_;
};

/* Editable code editor with its own NUL-terminated buffer. */
class CodeEditor : public Widget {
public:
    typedef std::function<void(CodeEditor&, const CodeEditorResult&)> Change;
    CodeEditor(std::string initial, CodeEditorOptions opts = CodeEditorOptions())
        : options_(opts) {
            setText(std::move(initial));
        }
    void paint(Frame& f) override {
        applyActions(f);
        CodeEditorResult r = f.codeEditor(id_.c_str(), &buf_[0], buf_.size(), options_);
        result_ = r;
        if (r.changed && onChange_) onChange_(*this, r);
    }
    void setText(std::string v) {
        buf_.assign(v.begin(), v.end());
        buf_.push_back('\0');
    }
    std::string text() const {
        if (buf_.empty()) return std::string();
        return std::string(&buf_[0], buf_.size() - 1);
    }
    void gotoLine(int line, int column = 1) { pending_action_ = Goto; goto_line_ = line; goto_col_ = column; }
    void selectBytes(int anchor, int cursor) { pending_action_ = Select; sel_anchor_ = anchor; sel_cursor_ = cursor; }
    void find(const std::string& query) { pending_action_ = Find; find_query_ = query; }
    CodeEditor& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    const CodeEditorResult& result() const { return result_; }
    CodeEditorOptions& options() { return options_; }
    void trigger() { if (onChange_) onChange_(*this, result_); }
protected:
    /* Pending programmatic actions are applied in applyActions(f). */
    void applyActions(Frame& f) {
        switch (pending_action_) {
            case Goto:   f.codeEditorGoto(id_.c_str(), goto_line_, goto_col_); break;
            case Select: f.codeEditorSelect(id_.c_str(), sel_anchor_, sel_cursor_); break;
            case Find:   f.codeEditorFind(id_.c_str(), find_query_.c_str()); break;
            default: break;
        }
        pending_action_ = None;
    }
private:
    enum Action { None, Goto, Select, Find };
    std::vector<char> buf_;
    CodeEditorOptions options_;
    CodeEditorResult result_;
    Change onChange_;
    Action pending_action_;
    int goto_line_, goto_col_, sel_anchor_, sel_cursor_;
    std::string find_query_;
};

/* Line diff view. The selected change index is owned and exposed. */
class DiffView : public Widget {
public:
    typedef std::function<void(DiffView&, int)> Change;
    DiffView(std::string old_text, std::string new_text, DiffOptions opts = DiffOptions())
        : old_(std::move(old_text)), new_(std::move(new_text)), options_(opts), current_(-1) {}
    void paint(Frame& f) override {
        DiffResult r = f.diffView(id_.c_str(), old_.c_str(), new_.c_str(), current_, options_);
        result_ = r;
        if (r.current_changed && onChange_) onChange_(*this, r.current);
    }
    void setOld(std::string v) { old_ = std::move(v); }
    void setNew(std::string v) { new_ = std::move(v); }
    void selectChange(int index) { current_ = index; }
    DiffView& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    int current() const { return current_; }
    const DiffResult& result() const { return result_; }
    DiffOptions& options() { return options_; }
    void trigger(int index) { if (onChange_) onChange_(*this, index); }
private:
    std::string old_, new_;
    DiffOptions options_;
    int current_;
    DiffResult result_;
    Change onChange_;
};

/* Inspector scope: builds children only when the scope is open. */
class InspectorScope {
public:
    InspectorScope(cui_ctx* ctx, const char* id, const cui_inspector_opts& opts)
        : ctx_(cui_inspector_begin_ex(ctx, id, &opts) ? ctx : nullptr) {}
    ~InspectorScope() { if (ctx_) cui_inspector_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    InspectorScope(const InspectorScope&) = delete;
    InspectorScope& operator=(const InspectorScope&) = delete;
private:
    cui_ctx* ctx_;
};

class Inspector : public Container {
public:
    explicit Inspector(InspectorOptions opts = InspectorOptions()) : options_(opts) {}
    void paint(Frame& f) override {
        InspectorScope scope(f.native(), id_.c_str(), options_.native());
        if (scope.open()) paintChildren(f);
    }
    InspectorOptions& options() { return options_; }
private:
    InspectorOptions options_;
};

/* Folding group inside an Inspector. */
class InspectorGroup : public Container {
public:
    explicit InspectorGroup(std::string title, bool initially_open = true)
        : title_(std::move(title)), open_(initially_open) {}
    void paint(Frame& f) override {
        if (f.inspectorGroup(title_.c_str(), open_)) paintChildren(f);
    }
    void setOpen(bool v) { open_ = v; }
    bool isOpen() const { return open_; }
private:
    std::string title_;
    bool open_;
};

/* Property rows: each holds its value and fires onChange when edited. */
class PropFloat : public Widget {
public:
    typedef std::function<void(PropFloat&, float)> Change;
    PropFloat(std::string label, float value, PropOptions opts = PropOptions())
        : label_(std::move(label)), value_(value), options_(opts) {}
    void paint(Frame& f) override {
        if (f.propFloat(label_.c_str(), value_, options_) && onChange_) onChange_(*this, value_);
    }
    PropFloat& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void setValue(float v) { value_ = v; }
    float value() const { return value_; }
    void trigger() { if (onChange_) onChange_(*this, value_); }
private:
    std::string label_; float value_; PropOptions options_; Change onChange_;
};

class PropInt : public Widget {
public:
    typedef std::function<void(PropInt&, int)> Change;
    PropInt(std::string label, int value, PropOptions opts = PropOptions())
        : label_(std::move(label)), value_(value), options_(opts) {}
    void paint(Frame& f) override {
        if (f.propInt(label_.c_str(), value_, options_) && onChange_) onChange_(*this, value_);
    }
    PropInt& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void setValue(int v) { value_ = v; }
    int value() const { return value_; }
    void trigger() { if (onChange_) onChange_(*this, value_); }
private:
    std::string label_; int value_; PropOptions options_; Change onChange_;
};

class PropBool : public Widget {
public:
    typedef std::function<void(PropBool&, bool)> Change;
    PropBool(std::string label, bool value, PropOptions opts = PropOptions())
        : label_(std::move(label)), value_(value), options_(opts) {}
    void paint(Frame& f) override {
        if (f.propBool(label_.c_str(), value_, options_) && onChange_) onChange_(*this, value_);
    }
    PropBool& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void setValue(bool v) { value_ = v; }
    bool value() const { return value_; }
    void trigger() { if (onChange_) onChange_(*this, value_); }
private:
    std::string label_; bool value_; PropOptions options_; Change onChange_;
};

class PropText : public Widget {
public:
    typedef std::function<void(PropText&, const std::string&)> Change;
    PropText(std::string label, std::string value, PropOptions opts = PropOptions())
        : label_(std::move(label)), options_(opts) {
            buf_.assign(value.begin(), value.end());
            buf_.push_back('\0');
        }
    void paint(Frame& f) override {
        if (f.propText(label_.c_str(), &buf_[0], buf_.size(), options_) && onChange_)
            onChange_(*this, text());
    }
    PropText& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    std::string text() const {
        return buf_.empty() ? std::string() : std::string(&buf_[0], buf_.size() - 1);
    }
    void trigger() { if (onChange_) onChange_(*this, text()); }
private:
    std::string label_; std::vector<char> buf_; PropOptions options_; Change onChange_;
};

class PropEnum : public Widget {
public:
    typedef std::function<void(PropEnum&, int)> Change;
    PropEnum(std::string label, std::vector<std::string> items, int index = 0,
             PropOptions opts = PropOptions())
        : label_(std::move(label)), items_(std::move(items)), index_(index), options_(opts) {}
    void paint(Frame& f) override {
        std::vector<const char*> ni = detail::cStringArray(items_);
        if (f.propEnum(label_.c_str(), ni.empty() ? nullptr : &ni[0], (int)ni.size(),
                       index_, options_) && onChange_) onChange_(*this, index_);
    }
    PropEnum& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    /* Rebind the displayed index, e.g. when the inspected object changes. */
    void setValue(int v) { index_ = v; }
    int index() const { return index_; }
    void trigger() { if (onChange_) onChange_(*this, index_); }
private:
    std::string label_; std::vector<std::string> items_; int index_;
    PropOptions options_; Change onChange_;
};

class PropColor : public Widget {
public:
    typedef std::function<void(PropColor&, Color)> Change;
    PropColor(std::string label, Color value, PropOptions opts = PropOptions())
        : label_(std::move(label)), value_(value), options_(opts) {}
    void paint(Frame& f) override {
        cui_color c = value_.native();
        if (f.propColor(label_.c_str(), c, options_)) {
            value_ = Color::fromNative(c);
            if (onChange_) onChange_(*this, value_);
        }
    }
    PropColor& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void setValue(Color v) { value_ = v; }
    Color value() const { return value_; }
    void trigger() { if (onChange_) onChange_(*this, value_); }
private:
    std::string label_; Color value_; PropOptions options_; Change onChange_;
};

class PropVec : public Widget {
public:
    typedef std::function<void(PropVec&, const std::vector<float>&)> Change;
    PropVec(std::string label, std::vector<float> value, PropOptions opts = PropOptions())
        : label_(std::move(label)), value_(std::move(value)), options_(opts) {}
    void paint(Frame& f) override {
        if (f.propVec(label_.c_str(), value_.empty() ? nullptr : &value_[0],
                      (int)value_.size(), options_) && onChange_) onChange_(*this, value_);
    }
    PropVec& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void setValue(const std::vector<float>& v) { value_ = v; }
    const std::vector<float>& value() const { return value_; }
    void trigger() { if (onChange_) onChange_(*this, value_); }
private:
    std::string label_; std::vector<float> value_; PropOptions options_; Change onChange_;
};

/* App-owned ring buffers for log/terminal. Storage is allocated once and
 * never resized, so the pointers handed to CUI stay valid for the buffers'
 * lifetime. */
class LogBuffer {
public:
    explicit LogBuffer(int line_cap = 4096, std::size_t text_cap = 256 * 1024)
        : lines_(line_cap), text_(text_cap) {
            cui_log_init(&buf_, lines_.empty() ? nullptr : &lines_[0], (int)lines_.size(),
                         text_.empty() ? nullptr : &text_[0], text_.size());
        }
    void append(LogLevel level, const std::string& message) {
        cui_log_append(&buf_, detail::to_c(level), "%s", message.c_str());
    }
    void appendText(LogLevel level, double time, const std::string& message) {
        cui_log_append_text(&buf_, detail::to_c(level), time, message.c_str(), (int)message.size());
    }
    void clear() { cui_log_clear(&buf_); }
    int count() const { return buf_.count; }
    /* Read a line (0 = oldest). Returns false when out of range. The text is
     * copied into an owned std::string, so it stays valid after further appends. */
    bool get(int i, LogLine& out) const {
        const char* text = nullptr;
        const cui_log_line* line = cui_log_get(&buf_, i, &text);
        if (!line || !text) return false;
        out = LogLine(detail::log_level_from(static_cast<cui_log_level>(line->level)),
                      line->time, std::string(text, line->len));
        return true;
    }
    /* Read all lines oldest-first. */
    std::vector<LogLine> lines() const {
        std::vector<LogLine> out;
        out.reserve(static_cast<std::size_t>(buf_.count));
        for (int i = 0; i < buf_.count; ++i) {
            LogLine ln(LogLevel::Info, 0.0, std::string());
            if (get(i, ln)) out.push_back(ln);
        }
        return out;
    }
    cui_log_buffer& native() { return buf_; }
private:
    std::vector<cui_log_line> lines_;
    std::vector<char> text_;
    cui_log_buffer buf_;
};

class LogView : public Widget {
public:
    explicit LogView(LogOptions opts = LogOptions())
        : opts_(opts), owns_(true), buffer_(new LogBuffer()) {}
    explicit LogView(std::shared_ptr<LogBuffer> buffer, LogOptions opts = LogOptions())
        : opts_(opts), owns_(false), buffer_(buffer.get()), holder_(buffer) {
            if (!buffer_) { holder_ = std::shared_ptr<LogBuffer>(new LogBuffer()); buffer_ = holder_.get(); owns_ = true; }
        }
    void paint(Frame& f) override { f.logView(id_.c_str(), &buffer_->native(), opts_); }
    LogBuffer& buffer() { return *buffer_; }
    LogOptions& options() { return opts_; }
private:
    LogOptions opts_;
    bool owns_;
    LogBuffer* buffer_;
    std::shared_ptr<LogBuffer> holder_;
};

class TerminalBuffer {
public:
    explicit TerminalBuffer(std::size_t text_cap = 512 * 1024, int line_cap = 8192)
        : text_(text_cap), lines_(line_cap) {
            cui_terminal_init(&buf_, text_.empty() ? nullptr : &text_[0], text_.size(),
                              lines_.empty() ? nullptr : &lines_[0], (int)lines_.size());
        }
    void write(const std::string& data) {
        cui_terminal_write(&buf_, data.c_str(), (int)data.size());
    }
    void print(const std::string& text) {
        cui_terminal_printf(&buf_, "%s", text.c_str());
    }
    void clear() { cui_terminal_clear(&buf_); }
    cui_terminal_buffer& native() { return buf_; }
private:
    std::vector<char> text_;
    std::vector<cui_terminal_line> lines_;
    cui_terminal_buffer buf_;
};

class Terminal : public Widget {
public:
    typedef std::function<void(Terminal&, const std::string&)> CommandAction;
    explicit Terminal(TerminalOptions opts = TerminalOptions())
        : opts_(opts), owns_(true), buffer_(new TerminalBuffer()) {}
    explicit Terminal(std::shared_ptr<TerminalBuffer> buffer, TerminalOptions opts = TerminalOptions())
        : opts_(opts), owns_(false), buffer_(buffer.get()), holder_(buffer) {
            if (!buffer_) { holder_ = std::shared_ptr<TerminalBuffer>(new TerminalBuffer()); buffer_ = holder_.get(); owns_ = true; }
        }
    void paint(Frame& f) override {
        TerminalResult r = f.terminal(id_.c_str(), &buffer_->native(), opts_);
        result_ = r;
        if (r.hasCommand() && onCommand_) onCommand_(*this, r.command());
    }
    Terminal& onCommand(CommandAction cb) { onCommand_ = std::move(cb); return *this; }
    TerminalBuffer& buffer() { return *buffer_; }
    const TerminalResult& result() const { return result_; }
    TerminalOptions& options() { return opts_; }
    void triggerCommand(std::string cmd) { if (onCommand_) onCommand_(*this, cmd); }
private:
    TerminalOptions opts_;
    bool owns_;
    TerminalBuffer* buffer_;
    std::shared_ptr<TerminalBuffer> holder_;
    TerminalResult result_;
    CommandAction onCommand_;
};

/* Hex viewer over owned bytes; selection state is retained. */
class HexView : public Widget {
public:
    typedef std::function<void(HexView&, const HexResult&)> Change;
    HexView(std::vector<uint8_t> data, HexOptions opts = HexOptions())
        : data_(std::move(data)), options_(opts) {}
    void paint(Frame& f) override {
        applyGoto(f);
        cui_hex_selection& sel = selection_.nativeRef();
        HexResult r = f.hexView(id_.c_str(), data_.empty() ? nullptr : &data_[0],
                                data_.size(), &sel, options_);
        selection_.sync();
        result_ = r;
        if ((r.selectionChanged() || r.edited()) && onChange_) onChange_(*this, r);
    }
    HexView& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    std::vector<uint8_t>& data() { return data_; }
    void gotoOffset(std::size_t offset) { pending_goto_ = static_cast<long long>(offset); has_goto_ = true; }
    HexOptions& options() { return options_; }
    const HexResult& result() const { return result_; }
    void trigger() { if (onChange_) onChange_(*this, result_); }
protected:
    void applyGoto(Frame& f) {
        if (has_goto_) { f.hexViewGoto(id_.c_str(), static_cast<std::size_t>(pending_goto_)); has_goto_ = false; }
    }
private:
    std::vector<uint8_t> data_;
    HexOptions options_;
    HexSelection selection_;
    HexResult result_;
    Change onChange_;
    long long pending_goto_;
    bool has_goto_;
};

/* --------------------------------------------------------------------- */
/* Conversation / AI widgets                                              */
/* --------------------------------------------------------------------- */

/* Chat message bubble. Set a MarkdownResult to read back links/tasks from
 * a message rendered with markdown(). */
class ChatMessage : public Widget {
public:
    explicit ChatMessage(std::string text, ChatOptions opts = ChatOptions())
        : text_(std::move(text)), options_(opts), result_(nullptr) {}
    void paint(Frame& f) override {
        if (result_) options_.result(result_);
        f.chatMessage(text_.c_str(), options_);
        if (result_) result_->sync();
    }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
    void bind(MarkdownResult& r) { result_ = &r; }
    ChatOptions& options() { return options_; }
private:
    std::string text_;
    ChatOptions options_;
    MarkdownResult* result_;
};

class ChatDivider : public Widget {
public:
    explicit ChatDivider(std::string label) : label_(std::move(label)) {}
    void paint(Frame& f) override { f.chatDivider(label_.c_str()); }
    void setText(std::string v) { label_ = std::move(v); }
    const std::string& text() const { return label_; }
private:
    std::string label_;
};

class TypingIndicator : public Widget {
public:
    explicit TypingIndicator(std::string name) : name_(std::move(name)) {}
    void paint(Frame& f) override { f.typingIndicator(name_.c_str()); }
    void setName(std::string v) { name_ = std::move(v); }
    const std::string& name() const { return name_; }
private:
    std::string name_;
};

/* Comment with replies. Owns the like count/state so no external variables
 * are needed; onClick reports like/reply. */
class Comment : public Widget {
public:
    typedef std::function<void(Comment&, CommentAction)> Click;
    Comment(std::string author, std::string text, CommentOptions opts = CommentOptions())
        : author_(std::move(author)), text_(std::move(text)), options_(opts),
          likes_(0), liked_(false), clicks_(0), action_(CommentAction::None) {
        options_.likes(&likes_).liked(&liked_);
    }
    void paint(Frame& f) override {
        CommentAction a = f.comment(key(text_).c_str(), author_.c_str(), text_.c_str(), options_);
        if (a != CommentAction::None) trigger(a);
    }
    void trigger(CommentAction a = CommentAction::Like) {
        ++clicks_; action_ = a;
        if (onClick_) onClick_(*this, a);
    }
    Comment& onClick(Click cb) { onClick_ = std::move(cb); return *this; }
    int likes() const { return likes_; }
    bool liked() const { return liked_; }
    void setLiked(bool v) { liked_ = v; }
    int clicks() const { return clicks_; }
    CommentAction action() const { return action_; }
    CommentOptions& options() { return options_; }
private:
    std::string author_, text_;
    CommentOptions options_;
    int likes_;
    bool liked_;
    int clicks_;
    CommentAction action_;
    Click onClick_;
};

/* Overlapping presence avatars. */
class Presence : public Widget {
public:
    Presence(std::vector<PresenceUser> users, int max_visible = 5, float size = 32.0f)
        : users_(std::move(users)), max_visible_(max_visible), size_(size) {}
    void paint(Frame& f) override {
        natives_.clear();
        for (std::size_t i = 0; i < users_.size(); ++i) natives_.push_back(users_[i].native());
        f.presence(id_.c_str(), natives_.empty() ? nullptr : &natives_[0],
                   static_cast<int>(natives_.size()), max_visible_, size_);
    }
    void setUsers(std::vector<PresenceUser> v) { users_ = std::move(v); }
    std::size_t count() const { return users_.size(); }
private:
    std::vector<PresenceUser> users_;
    mutable std::vector<cui_presence_user> natives_;
    int max_visible_;
    float size_;
};

/* Reasoning panel. Put the reasoning text inside as children; the body is
 * only painted while CUI reports the panel open. */
class Reasoning : public Container {
public:
    explicit Reasoning(std::string id, ReasoningOptions opts = ReasoningOptions())
        : options_(opts), panelId_(key(id)), open_(false) {}
    void paint(Frame& f) override {
        ReasoningScope scope(f.native(), panelId_.c_str(), options_.native());
        open_ = scope.open();
        if (open_) paintChildren(f);
    }
    bool isOpen() const { return open_; }
    ReasoningOptions& options() { return options_; }
private:
    ReasoningOptions options_;
    std::string panelId_;
    bool open_;
};

class ToolCall : public Widget {
public:
    ToolCall(std::string name, ToolCallOptions opts = ToolCallOptions())
        : name_(std::move(name)), callId_(key(name_)), options_(opts) {}
    void paint(Frame& f) override { f.toolCall(callId_.c_str(), name_.c_str(), options_); }
    void setName(std::string v) { name_ = std::move(v); }
    const std::string& name() const { return name_; }
    ToolCallOptions& options() { return options_; }
private:
    std::string name_, callId_;
    ToolCallOptions options_;
};

/* Agent plan: steps with status on a rail. */
class AgentPlan : public Widget {
public:
    AgentPlan(std::vector<PlanStep> steps, AgentPlanOptions opts = AgentPlanOptions())
        : steps_(std::move(steps)), options_(opts), planId_(key("plan")), clicked_(-1) {}
    void paint(Frame& f) override {
        natives_.clear();
        for (std::size_t i = 0; i < steps_.size(); ++i) natives_.push_back(steps_[i].native());
        int r = f.agentPlan(planId_.c_str(), natives_.empty() ? nullptr : &natives_[0],
                           static_cast<int>(natives_.size()), options_);
        if (r >= 0) { clicked_ = r; if (onClick_) onClick_(*this, r); }
    }
    AgentPlan& onClick(std::function<void(AgentPlan&, int)> cb) { onClick_ = std::move(cb); return *this; }
    void trigger(int index) { clicked_ = index; if (onClick_) onClick_(*this, index); }
    int clicked() const { return clicked_; }
    AgentPlanOptions& options() { return options_; }
private:
    std::vector<PlanStep> steps_;
    mutable std::vector<cui_plan_step> natives_;
    AgentPlanOptions options_;
    std::string planId_;
    int clicked_;
    std::function<void(AgentPlan&, int)> onClick_;
};

class AgentStatus : public Widget {
public:
    AgentStatus(std::string text, AgentStatusOptions opts = AgentStatusOptions())
        : text_(std::move(text)), options_(opts) {}
    void paint(Frame& f) override { f.agentStatus(text_.c_str(), options_); }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
    AgentStatusOptions& options() { return options_; }
private:
    std::string text_;
    AgentStatusOptions options_;
};

/* Source cards used by an answer; clicking reports the source index. */
class SourceList : public Widget {
public:
    SourceList(std::vector<Source> sources)
        : sources_(std::move(sources)), listId_(key("sources")), clicked_(-1) {}
    void paint(Frame& f) override {
        natives_.clear();
        for (std::size_t i = 0; i < sources_.size(); ++i) natives_.push_back(sources_[i].native());
        int r = f.sourceList(listId_.c_str(), natives_.empty() ? nullptr : &natives_[0],
                             static_cast<int>(natives_.size()));
        if (r >= 0) { clicked_ = r; if (onClick_) onClick_(*this, r); }
    }
    SourceList& onClick(std::function<void(SourceList&, int)> cb) { onClick_ = std::move(cb); return *this; }
    void trigger(int index) { clicked_ = index; if (onClick_) onClick_(*this, index); }
    int clicked() const { return clicked_; }
    void setSources(std::vector<Source> v) { sources_ = std::move(v); }
private:
    std::vector<Source> sources_;
    mutable std::vector<cui_source> natives_;
    std::string listId_;
    int clicked_;
    std::function<void(SourceList&, int)> onClick_;
};

class Citation : public Widget {
public:
    explicit Citation(int number, Source source)
        : number_(number), source_(source), clicks_(0) {}
    void paint(Frame& f) override {
        cui_source native = source_.native();
        if (f.citation(number_, native)) trigger();
    }
    void trigger() { ++clicks_; if (onClick_) onClick_(*this); }
    Citation& onClick(std::function<void(Citation&)> cb) { onClick_ = std::move(cb); return *this; }
    int clicks() const { return clicks_; }
    int number() const { return number_; }
private:
    int number_;
    Source source_;
    int clicks_;
    std::function<void(Citation&)> onClick_;
};

class ContextMeter : public Widget {
public:
    ContextMeter(float used, float limit, ContextOptions opts = ContextOptions())
        : used_(used), limit_(limit), options_(opts), meterId_(key("context")) {}
    void paint(Frame& f) override { f.contextMeter(meterId_.c_str(), used_, limit_, options_); }
    void set(float used, float limit) { used_ = used; limit_ = limit; }
    float used() const { return used_; }
    float limit() const { return limit_; }
    ContextOptions& options() { return options_; }
private:
    float used_, limit_;
    ContextOptions options_;
    std::string meterId_;
};

/* Copy / regenerate / vote / share actions under an answer. */
class ResponseActions : public Widget {
public:
    explicit ResponseActions(ResponseActionsOptions opts = ResponseActionsOptions())
        : options_(opts), actionId_(key("response")), vote_(0), clicks_(0), last_(ResponseAction::None) {
        options_.vote(&vote_);
    }
    void paint(Frame& f) override {
        ResponseAction a = f.responseActions(actionId_.c_str(), options_);
        if (a != ResponseAction::None) trigger(a);
    }
    void trigger(ResponseAction a = ResponseAction::Copy) {
        ++clicks_; last_ = a; if (onClick_) onClick_(*this, a);
    }
    ResponseActions& onClick(std::function<void(ResponseActions&, ResponseAction)> cb) {
        onClick_ = std::move(cb); return *this;
    }
    int clicks() const { return clicks_; }
    ResponseAction action() const { return last_; }
    int vote() const { return vote_; }
    void setVote(int v) { vote_ = v; }
    ResponseActionsOptions& options() { return options_; }
private:
    ResponseActionsOptions options_;
    std::string actionId_;
    int vote_, clicks_;
    ResponseAction last_;
    std::function<void(ResponseActions&, ResponseAction)> onClick_;
};

class PromptSuggestions : public Widget {
public:
    PromptSuggestions(std::vector<PromptSuggestion> items,
                      PromptSuggestionsOptions opts = PromptSuggestionsOptions())
        : items_(std::move(items)), options_(opts), listId_(key("prompts")), clicked_(-1) {}
    void paint(Frame& f) override {
        natives_.clear();
        for (std::size_t i = 0; i < items_.size(); ++i) natives_.push_back(items_[i].native());
        int r = f.promptSuggestions(listId_.c_str(), natives_.empty() ? nullptr : &natives_[0],
                                    static_cast<int>(natives_.size()), options_);
        if (r >= 0) { clicked_ = r; if (onClick_) onClick_(*this, r); }
    }
    PromptSuggestions& onClick(std::function<void(PromptSuggestions&, int)> cb) {
        onClick_ = std::move(cb); return *this;
    }
    void trigger(int index) { clicked_ = index; if (onClick_) onClick_(*this, index); }
    int clicked() const { return clicked_; }
private:
    std::vector<PromptSuggestion> items_;
    mutable std::vector<cui_prompt_suggestion> natives_;
    PromptSuggestionsOptions options_;
    std::string listId_;
    int clicked_;
    std::function<void(PromptSuggestions&, int)> onClick_;
};

/* Model picker button. Owns the selected index. */
class ModelPicker : public Widget {
public:
    ModelPicker(std::vector<Model> models, ModelPickerOptions opts = ModelPickerOptions())
        : models_(std::move(models)), options_(opts), pickerId_(key("model")), selected_(0), clicks_(0) {}
    void paint(Frame& f) override {
        natives_.clear();
        for (std::size_t i = 0; i < models_.size(); ++i) natives_.push_back(models_[i].native());
        if (f.modelPicker(pickerId_.c_str(), natives_.empty() ? nullptr : &natives_[0],
                          static_cast<int>(natives_.size()), selected_, options_)) {
            ++clicks_; if (onClick_) onClick_(*this, selected_);
        }
    }
    ModelPicker& onClick(std::function<void(ModelPicker&, int)> cb) { onClick_ = std::move(cb); return *this; }
    void trigger(int index) { selected_ = index; ++clicks_; if (onClick_) onClick_(*this, index); }
    int selected() const { return selected_; }
    int clicks() const { return clicks_; }
    ModelPickerOptions& options() { return options_; }
private:
    std::vector<Model> models_;
    mutable std::vector<cui_model> natives_;
    ModelPickerOptions options_;
    std::string pickerId_;
    int selected_, clicks_;
    std::function<void(ModelPicker&, int)> onClick_;
};

/* Growing chat composer with attachments and a model picker. Text is held in
 * a stable buffer; text(), setText() and attachments() are always safe. */
class ChatComposer : public Widget {
public:
    ChatComposer(std::string id, ComposerOptions opts = ComposerOptions())
        : options_(opts), composerId_(key(id)), buffer_(), last_(ComposerAction::None),
          events_(0), removed_(-1) {}
    void paint(Frame& f) override {
        ComposerAction a = f.chatComposer(composerId_.c_str(), buffer_.data(),
                                          buffer_.capacity(), options_, &buffer_);
        if (a != ComposerAction::None) {
            ++events_; last_ = a;
            if (buffer_.removed() >= 0 && a == ComposerAction::Remove) removed_ = buffer_.removed();
            if (onAction_) onAction_(*this, a);
        }
    }
    ChatComposer& onAction(std::function<void(ChatComposer&, ComposerAction)> cb) {
        onAction_ = std::move(cb); return *this;
    }
    void trigger(ComposerAction a = ComposerAction::Send) {
        ++events_; last_ = a; if (onAction_) onAction_(*this, a);
    }
    std::string text() const { return buffer_.text(); }
    void setText(const std::string& v) { buffer_.setText(v); }
    int removed() const { return removed_; }
    int model() const { return buffer_.model(); }
    void setModel(int v) { buffer_.setModel(v); }
    int events() const { return events_; }
    ComposerAction action() const { return last_; }
    ComposerOptions& options() { return options_; }
private:
    ComposerOptions options_;
    std::string composerId_;
    ComposerBuffer buffer_;
    ComposerAction last_;
    int events_, removed_;
    std::function<void(ChatComposer&, ComposerAction)> onAction_;
};

/* Voice orb. */
class VoiceOrb : public Widget {
public:
    VoiceOrb(VoiceState state = VoiceState::Idle, float level = 0.0f,
             VoiceOrbOptions opts = VoiceOrbOptions())
        : state_(state), level_(level), options_(opts), orbId_(key("voice")), clicks_(0) {}
    void paint(Frame& f) override {
        if (f.voiceOrb(orbId_.c_str(), state_, level_, options_)) {
            ++clicks_; if (onClick_) onClick_(*this);
        }
    }
    VoiceOrb& onClick(std::function<void(VoiceOrb&)> cb) { onClick_ = std::move(cb); return *this; }
    void trigger() { ++clicks_; if (onClick_) onClick_(*this); }
    int clicks() const { return clicks_; }
    void set(VoiceState state, float level) { state_ = state; level_ = level; }
    VoiceState state() const { return state_; }
    VoiceOrbOptions& options() { return options_; }
private:
    VoiceState state_;
    float level_;
    VoiceOrbOptions options_;
    std::string orbId_;
    int clicks_;
    std::function<void(VoiceOrb&)> onClick_;
};

/* --------------------------------------------------------------------- */
/* Data grid & file dialogs widgets                                       */
/* --------------------------------------------------------------------- */

/* Virtualized data grid. You own the rows; onBuild is called for each
 * visible row with the Frame, so you can fill cells there:
 *   grid.onBuild([](DataGrid&, Frame& f, int row) {
 *       f.dataGridCellText(names[row].c_str());
 *   });
 */
class DataGrid : public Widget {
public:
    typedef std::function<void(DataGrid&, Frame&, int row)> Build;
    typedef std::function<void(DataGrid&, int row)> RowClick;
    typedef std::function<void(DataGrid&, const SortState&)> SortChange;

    DataGrid(std::string id, std::vector<GridColumn> columns, int row_count,
             GridOptions opts = GridOptions())
        : columns_(std::move(columns)), options_(opts), gridId_(key(id)),
          row_count_(row_count), first_(0), last_(0), sort_(),
          selected_count_(0), cursor_(-1), anchor_(-1),
          sort_enabled_(true), sort_changed_(false), row_clicks_(0) {}

    void paint(Frame& f) override {
        natives_.clear();
        for (std::size_t i = 0; i < columns_.size(); ++i) natives_.push_back(columns_[i].native());
        first_ = 0; last_ = 0;
        sort_native_ = sort_.native();
        {
            /* Wire optional state through a local copy: callers never see C structs. */
            cui_grid_opts o = options_.native();
            o.sort = sort_enabled_ ? &sort_native_ : nullptr;
            o.cursor = &cursor_;
            o.anchor = &anchor_;
            o.selected = selected_.get();
            DataGridScope scope(f.native(), gridId_.c_str(),
                                natives_.empty() ? nullptr : &natives_[0],
                                static_cast<int>(natives_.size()), row_count_,
                                &first_, &last_, o);
            if (scope.open()) {
                for (int r = first_; r < last_; ++r) {
                    if (f.dataGridRow(r)) {
                        ++row_clicks_;
                        cursor_ = r;
                        if (onRowClick_) onRowClick_(*this, r);
                    }
                    if (onBuild_) onBuild_(*this, f, r);
                }
            }
        }
        if (sort_enabled_) {
            SortState after = SortState(sort_native_);
            if (after.column() != sort_.column() || after.descending() != sort_.descending()) {
                sort_ = after;
                sort_changed_ = true;
                if (onSort_) onSort_(*this, sort_);
            }
        }
    }

    DataGrid& onBuild(Build cb)       { onBuild_ = std::move(cb); return *this; }
    DataGrid& onRowClick(RowClick cb) { onRowClick_ = std::move(cb); return *this; }
    DataGrid& onSort(SortChange cb)   { onSort_ = std::move(cb); return *this; }
    DataGrid& sortable(bool v = true) { sort_enabled_ = v; return *this; }
    DataGrid& selectable(int rows) {
        selected_count_ = rows > 0 ? rows : 0;
        selected_.reset(selected_count_ > 0 ? new bool[selected_count_]() : nullptr);
        return *this;
    }
    void setRowCount(int n) { row_count_ = n; }
    int rowCount() const { return row_count_; }
    int first() const { return first_; }
    int last() const { return last_; }
    const SortState& sort() const { return sort_; }
    bool sortChanged() const { return sort_changed_; }
    int rowClicks() const { return row_clicks_; }
    int cursor() const { return cursor_; }
    void setCursor(int row) { cursor_ = row; }
    bool selected(int row) const {
        return row >= 0 && row < selected_count_ && selected_[row];
    }
    void setSelected(int row, bool v) {
        if (row >= 0 && row < selected_count_) selected_[row] = v;
    }
    void triggerSort(int column, bool descending = false) {
        sort_.set(column, descending);
        sort_changed_ = true;
        if (onSort_) onSort_(*this, sort_);
    }
    GridOptions& options() { return options_; }

private:
    std::vector<GridColumn> columns_;
    mutable std::vector<cui_grid_column> natives_;
    GridOptions options_;
    std::string gridId_;
    int row_count_, first_, last_;
    SortState sort_;
    cui_table_sort sort_native_;
    std::unique_ptr<bool[]> selected_;
    int selected_count_, cursor_, anchor_;
    bool sort_enabled_, sort_changed_;
    int row_clicks_;
    Build onBuild_;
    RowClick onRowClick_;
    SortChange onSort_;
};

/* Flat, index-linked tree table. onBuild is called for each visible node;
 * call treeTableName(f, node, icon) first, then f.dataGridCell()/... */
class TreeTable : public Widget {
public:
    typedef std::function<void(TreeTable&, Frame&, int node)> Build;
    typedef std::function<void(TreeTable&, const TreeTableEvents&)> Events;

    TreeTable(std::string id, std::vector<GridColumn> columns,
              std::vector<TreeTableNode> nodes, TreeTableOptions opts = TreeTableOptions())
        : columns_(std::move(columns)), nodes_(std::move(nodes)), options_(opts),
          tableId_(key(id)), sort_(), cursor_(-1), last_events_() {}

    void paint(Frame& f) override {
        natives_.clear();
        node_natives_.clear();
        for (std::size_t i = 0; i < columns_.size(); ++i) natives_.push_back(columns_[i].native());
        for (std::size_t i = 0; i < nodes_.size(); ++i) node_natives_.push_back(nodes_[i].native());

        cui_tree_table_opts o = options_.native();
        o.sort = sort_enabled_ ? &sort_native_ : nullptr;
        o.cursor = &cursor_;
        sort_native_ = sort_.native();
        cui_tree_table_events raw_events = cui_tree_table_events();
        {
            TreeTableScope scope(f.native(), tableId_.c_str(),
                                 natives_.empty() ? nullptr : &natives_[0],
                                 static_cast<int>(natives_.size()),
                                 node_natives_.empty() ? nullptr : &node_natives_[0],
                                 static_cast<int>(node_natives_.size()), o, &raw_events);
            int n = -1;
            while ((n = f.treeTableRow()) >= 0) {
                if (onBuild_) onBuild_(*this, f, n);
            }
        }
        TreeTableEvents ev = TreeTableEvents::from(raw_events);
        /* Copy node flags back so open/selected state survives the frame. */
        for (std::size_t i = 0; i < nodes_.size() && i < node_natives_.size(); ++i) {
            nodes_[i] = TreeTableNode(node_natives_[i]);
        }
        if (!load().empty() || ev.activated() >= 0 || ev.expanded() >= 0 ||
            ev.collapsed() >= 0 || ev.selectionChanged() || ev.sortChanged()) {
            last_events_ = ev;
            if (onEvents_) onEvents_(*this, last_events_);
        }
        if (sort_enabled_) {
            SortState after = SortState(sort_native_);
            if (after.column() != sort_.column() || after.descending() != sort_.descending()) {
                sort_ = after;
                if (onSort_) onSort_(*this, sort_);
            }
        }
    }

    /* Call inside onBuild as the first cell. */
    void treeTableName(Frame& f, int node, const std::string& label,
                       const std::string& icon = std::string()) {
        (void)node;
        f.treeTableName(label.c_str(), icon.empty() ? nullptr : icon.c_str());
    }

    TreeTable& onBuild(Build cb)   { onBuild_ = std::move(cb); return *this; }
    TreeTable& onEvents(Events cb) { onEvents_ = std::move(cb); return *this; }
    TreeTable& onSort(std::function<void(TreeTable&, const SortState&)> cb) {
        onSort_ = std::move(cb); return *this;
    }
    TreeTable& sortable(bool v = true) { sort_enabled_ = v; return *this; }
    void setNodes(std::vector<TreeTableNode> v) { nodes_ = std::move(v); }
    const std::vector<TreeTableNode>& nodes() const { return nodes_; }
    const TreeTableEvents& events() const { return last_events_; }
    const std::vector<int>& load() const { return last_events_.load(); }
    TreeTableOptions& options() { return options_; }

private:
    std::vector<GridColumn> columns_;
    std::vector<TreeTableNode> nodes_;
    mutable std::vector<cui_grid_column> natives_;
    mutable std::vector<cui_tree_node> node_natives_;
    TreeTableOptions options_;
    std::string tableId_;
    SortState sort_;
    cui_table_sort sort_native_;
    int cursor_;
    bool sort_enabled_;
    TreeTableEvents last_events_;
    Build onBuild_;
    Events onEvents_;
    std::function<void(TreeTable&, const SortState&)> onSort_;
};

/* Indented tree cell for use inside a Table/DataGrid cell (anchors to the
 * previous component, as CUI requires). */
class TreeCell : public Widget {
public:
    TreeCell(std::string label, int depth, bool has_children, bool initially_open = false,
             TreeCellOptions opts = TreeCellOptions())
        : label_(std::move(label)), depth_(depth), has_children_(has_children),
          open_(initially_open), options_(opts), clicks_(0) {}
    void paint(Frame& f) override {
        if (f.treeCell(label_.c_str(), depth_, has_children_, open_, options_.icon())) {
            ++clicks_;
            if (onClick_) onClick_(*this, open_);
        }
    }
    TreeCell& onClick(std::function<void(TreeCell&, bool)> cb) { onClick_ = std::move(cb); return *this; }
    void trigger() { open_ = !open_; ++clicks_; if (onClick_) onClick_(*this, open_); }
    bool isOpen() const { return open_; }
    int clicks() const { return clicks_; }
    TreeCellOptions& options() { return options_; }
private:
    std::string label_;
    int depth_;
    bool has_children_, open_;
    TreeCellOptions options_;
    int clicks_;
    std::function<void(TreeCell&, bool)> onClick_;
};

/* Filter bar: search field + filter chips with multi-option masks. */
class FilterBar : public Widget {
public:
    typedef std::function<void(FilterBar&)> Change;
    FilterBar(std::vector<FilterField> fields, std::string id = "filter", int search_cap = 256)
        : fields_(std::move(fields)), filterId_(key(id)), cap_(search_cap > 1 ? search_cap : 256),
          search_(cap_, 0), masks_(fields_.size(), 0), changes_(0) {}
    void paint(Frame& f) override {
        natives_.clear();
        for (std::size_t i = 0; i < fields_.size(); ++i) natives_.push_back(fields_[i].native());
        if (f.filterBar(filterId_.c_str(), natives_.empty() ? nullptr : &natives_[0],
                        static_cast<int>(natives_.size()), masks_.empty() ? nullptr : &masks_[0],
                        &search_[0], search_.size())) {
            ++changes_;
            if (onChange_) onChange_(*this);
        }
    }
    FilterBar& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void trigger() { ++changes_; if (onChange_) onChange_(*this); }
    std::string search() const { return std::string(&search_[0]); }
    void setSearch(const std::string& v) {
        std::size_t n = v.size() < cap_ - 1 ? v.size() : cap_ - 1;
        std::copy(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(n), search_.begin());
        search_[n] = 0;
    }
    uint32_t mask(int field) const {
        return field >= 0 && static_cast<std::size_t>(field) < masks_.size() ? masks_[field] : 0;
    }
    void setMask(int field, uint32_t v) {
        if (field >= 0 && static_cast<std::size_t>(field) < masks_.size()) masks_[field] = v;
    }
    int changes() const { return changes_; }
private:
    std::vector<FilterField> fields_;
    mutable std::vector<cui_filter_field> natives_;
    std::string filterId_;
    std::size_t cap_;
    std::vector<char> search_;
    std::vector<uint32_t> masks_;
    int changes_;
    Change onChange_;
};

/* Path bar breadcrumb. Add PathBarMenu children for per-segment menus. */
class PathBar : public Container {
public:
    typedef std::function<void(PathBar&, const PathBarResult&)> Change;
    PathBar(std::vector<std::string> segments, PathBarOptions opts = PathBarOptions())
        : segments_(std::move(segments)), options_(opts), pathId_(key("path")),
          submitted_(), clicked_(-1), changes_(0) {}
    void paint(Frame& f) override {
        ptrs_ = detail::cStringArray(segments_);
        PathBarResult r = f.pathBar(pathId_.c_str(), ptrs_.empty() ? nullptr : &ptrs_[0],
                                    static_cast<int>(ptrs_.size()), options_);
        if (r.clicked() >= 0 || r.hasSubmitted()) {
            ++changes_;
            clicked_ = r.clicked();
            submitted_ = r.submitted();
            if (onClick_) onClick_(*this, r);
        }
        paintChildren(f);
    }
    PathBar& onClick(Change cb) { onClick_ = std::move(cb); return *this; }
    void trigger(int segment = 0) {
        ++changes_; clicked_ = segment;
        PathBarResult r;
        if (onClick_) onClick_(*this, r);
    }
    void setSegments(std::vector<std::string> v) { segments_ = std::move(v); }
    const std::vector<std::string>& segments() const { return segments_; }
    int clicked() const { return clicked_; }
    int changes() const { return changes_; }
    const std::string& submitted() const { return submitted_; }
    PathBarOptions& options() { return options_; }
private:
    std::vector<std::string> segments_;
    mutable std::vector<const char*> ptrs_;
    PathBarOptions options_;
    std::string pathId_, submitted_;
    int clicked_, changes_;
    Change onClick_;
};

/* Menu attached to one path-bar segment; fill it with MenuItem children. */
class PathBarMenu : public Container {
public:
    explicit PathBarMenu(int segment) : segment_(segment) {}
    void paint(Frame& f) override {
        PathBarMenuScope scope(f.native(), nullptr, &segment_);
        if (scope.open()) paintChildren(f);
    }
    int segment() const { return segment_; }
    void setSegment(int v) { segment_ = v; }
private:
    int segment_;
};

/* CUI-drawn file browser (not the OS dialog). */
class FileBrowser : public Widget {
public:
    typedef std::function<void(FileBrowser&, const FileBrowserResult&)> Change;
    explicit FileBrowser(std::string initial_path, FileBrowserOptions opts = FileBrowserOptions(),
                         std::size_t path_cap = 512)
        : path_(path_cap, 0), options_(opts), browserId_(key("browser")), changes_(0) {
        std::size_t n = initial_path.size() < path_cap - 1 ? initial_path.size() : path_cap - 1;
        std::copy(initial_path.begin(), initial_path.begin() + static_cast<std::ptrdiff_t>(n), path_.begin());
        path_[n] = 0;
    }
    void paint(Frame& f) override {
        FileBrowserResult r = f.fileBrowser(browserId_.c_str(), &path_[0], path_.size(), options_);
        if (r.hasPicked() || r.navigated() || r.error() || r.hasSelected()) {
            ++changes_; last_ = r;
            if (onChange_) onChange_(*this, r);
        }
    }
    FileBrowser& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void trigger() {
        ++changes_;
        if (onChange_) onChange_(*this, last_);
    }
    std::string path() const { return std::string(&path_[0]); }
    void setPath(const std::string& v) {
        std::size_t n = v.size() < path_.size() - 1 ? v.size() : path_.size() - 1;
        std::copy(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(n), path_.begin());
        path_[n] = 0;
    }
    int changes() const { return changes_; }
    const FileBrowserResult& result() const { return last_; }
    FileBrowserOptions& options() { return options_; }
private:
    std::vector<char> path_;
    FileBrowserOptions options_;
    std::string browserId_;
    FileBrowserResult last_;
    int changes_;
    Change onChange_;
};

/* CUI-drawn open/save/folder picker. */
class FilePicker : public Widget {
public:
    typedef std::function<void(FilePicker&, const std::string&)> Pick;
    explicit FilePicker(FilePickerOptions opts = FilePickerOptions(), std::size_t out_cap = 512)
        : options_(opts), pickerId_(key("picker")), out_(out_cap, 0),
          open_(false), picks_(0), last_path_() {}
    void paint(Frame& f) override {
        if (f.filePicker(pickerId_.c_str(), open_, &out_[0], out_.size(), options_)) {
            ++picks_;
            last_path_ = std::string(&out_[0]);
            if (onPick_) onPick_(*this, last_path_);
        }
    }
    void openDialog()  { open_ = true; }
    void closeDialog() { open_ = false; }
    bool isOpen() const { return open_; }
    FilePicker& onPick(Pick cb) { onPick_ = std::move(cb); return *this; }
    void trigger(const std::string& path = std::string()) {
        ++picks_; last_path_ = path;
        if (onPick_) onPick_(*this, last_path_);
    }
    int picks() const { return picks_; }
    const std::string& lastPath() const { return last_path_; }
    FilePickerOptions& options() { return options_; }
private:
    FilePickerOptions options_;
    std::string pickerId_;
    std::vector<char> out_;
    bool open_;
    int picks_;
    std::string last_path_;
    Pick onPick_;
};

/* --------------------------------------------------------------------- */
/* Planning & scheduling widgets (batch 14)                               */
/* --------------------------------------------------------------------- */

/* Kanban board. Add KanbanColumn children (each owning KanbanCard children).
 * Dropping a card reports a KanbanMove; the app then rearranges its own data. */
class Kanban : public Container {
public:
    typedef std::function<void(Kanban&, const KanbanMove&)> Move;
    explicit Kanban(std::string id) : boardId_(key(id)), moves_(0) {}

    void paint(Frame& f) override {
        bool moved = false;
        KanbanMove mv;
        {
            /* cui_kanban_end runs when the scope leaves this block, so the
             * outputs are already filled when we check them below. */
            KanbanScope scope(f.native(), boardId_.c_str(), &moved, &mv);
            paintChildren(f);
        }
        if (moved) {
            lastMove_ = mv;
            ++moves_;
            if (onMove_) onMove_(*this, lastMove_);
        }
    }

    Kanban& onMove(Move cb) { onMove_ = std::move(cb); return *this; }
    void trigger(const KanbanMove& m) {
        lastMove_ = m; ++moves_; if (onMove_) onMove_(*this, lastMove_);
    }
    int moves() const { return moves_; }
    const KanbanMove& lastMove() const { return lastMove_; }

private:
    std::string boardId_;
    int moves_;
    KanbanMove lastMove_;
    Move onMove_;
};

/* A Kanban column. Add KanbanCard children; the "+" button reports onAdd. */
class KanbanColumn : public Container {
public:
    typedef std::function<void(KanbanColumn&)> Add;
    KanbanColumn(std::string title, int card_count,
                 KanbanColumnOptions opts = KanbanColumnOptions())
        : title_(std::move(title)), card_count_(card_count), options_(opts), adds_(0) {}

    void paint(Frame& f) override {
        KanbanColumnScope scope(f.native(), title_.c_str(), card_count_, options_.native());
        paintChildren(f);
        if (scope.addClicked()) { ++adds_; if (onAdd_) onAdd_(*this); }
    }

    KanbanColumn& onAdd(Add cb) { onAdd_ = std::move(cb); return *this; }
    void trigger() { ++adds_; if (onAdd_) onAdd_(*this); }
    int adds() const { return adds_; }
    const std::string& title() const { return title_; }
    KanbanColumnOptions& options() { return options_; }

private:
    std::string title_;
    int card_count_;
    KanbanColumnOptions options_;
    int adds_;
    Add onAdd_;
};

/* A Kanban card. Add any widgets as its content. */
class KanbanCard : public Container {
public:
    typedef std::function<void(KanbanCard&)> Click;
    explicit KanbanCard(int card_id) : card_id_(card_id), clicks_(0) {}

    void paint(Frame& f) override {
        KanbanCardScope scope(f.native(), card_id_);
        paintChildren(f);
        if (scope.clicked()) { ++clicks_; if (onClick_) onClick_(*this); }
    }

    KanbanCard& onClick(Click cb) { onClick_ = std::move(cb); return *this; }
    void trigger() { ++clicks_; if (onClick_) onClick_(*this); }
    int clicks() const { return clicks_; }
    int cardId() const { return card_id_; }

private:
    int card_id_;
    int clicks_;
    Click onClick_;
};

/* Week calendar. Holds the event vector; CUI writes back day/start/end into
 * the native structs, which are synced into the C++ CalEvent objects. */
class WeekCalendar : public Widget {
public:
    typedef std::function<void(WeekCalendar&, int)> Click;
    WeekCalendar(std::string id, std::vector<CalEvent> events, Date week_start,
                 WeekOptions opts = WeekOptions())
        : id_(key(id)), events_(std::move(events)), week_(week_start), options_(opts),
          clicked_(-1), clicks_(0) {}

    void paint(Frame& f) override {
        natives_.resize(events_.size());
        for (std::size_t i = 0; i < events_.size(); ++i) natives_[i] = events_[i].nativeRef();
        int r = f.weekCalendar(id_.c_str(), week_,
                               natives_.empty() ? nullptr : &natives_[0],
                               static_cast<int>(natives_.size()), options_);
        for (std::size_t i = 0; i < events_.size(); ++i) events_[i].readBack();
        if (r >= 0) { clicked_ = r; ++clicks_; if (onClick_) onClick_(*this, r); }
    }

    WeekCalendar& onClick(Click cb) { onClick_ = std::move(cb); return *this; }
    void trigger(int index) { clicked_ = index; ++clicks_; if (onClick_) onClick_(*this, index); }
    int clicked() const { return clicked_; }
    int clicks() const { return clicks_; }
    std::vector<CalEvent>& events() { return events_; }
    WeekOptions& options() { return options_; }

private:
    std::string id_;
    std::vector<CalEvent> events_;
    std::vector<cui_cal_event> natives_;
    Date week_;
    WeekOptions options_;
    int clicked_, clicks_;
    Click onClick_;
};

/* Gantt chart. Holds tasks; dragging/resizing writes back start/end. */
class Gantt : public Widget {
public:
    typedef std::function<void(Gantt&, int)> Click;
    Gantt(std::string id, std::vector<GanttTask> tasks, Date origin, int days,
          GanttOptions opts = GanttOptions())
        : id_(key(id)), tasks_(std::move(tasks)), origin_(origin), days_(days), options_(opts),
          clicked_(-1), clicks_(0) {}

    void paint(Frame& f) override {
        natives_.resize(tasks_.size());
        for (std::size_t i = 0; i < tasks_.size(); ++i) natives_[i] = tasks_[i].nativeRef();
        int r = f.gantt(id_.c_str(), natives_.empty() ? nullptr : &natives_[0],
                        static_cast<int>(natives_.size()), origin_, days_, options_);
        for (std::size_t i = 0; i < tasks_.size(); ++i) tasks_[i].readBack();
        if (r >= 0) { clicked_ = r; ++clicks_; if (onClick_) onClick_(*this, r); }
    }

    Gantt& onClick(Click cb) { onClick_ = std::move(cb); return *this; }
    void trigger(int index) { clicked_ = index; ++clicks_; if (onClick_) onClick_(*this, index); }
    int clicked() const { return clicked_; }
    int clicks() const { return clicks_; }
    std::vector<GanttTask>& tasks() { return tasks_; }
    GanttOptions& options() { return options_; }

private:
    std::string id_;
    std::vector<GanttTask> tasks_;
    std::vector<cui_gantt_task> natives_;
    Date origin_;
    int days_;
    GanttOptions options_;
    int clicked_, clicks_;
    Click onClick_;
};

/* Onboarding checklist. Holds steps; clicking a circle writes back `done`. */
class Checklist : public Widget {
public:
    typedef std::function<void(Checklist&, int)> Action;
    Checklist(std::string id, std::vector<CheckStep> steps,
              ChecklistOptions opts = ChecklistOptions())
        : id_(key(id)), steps_(std::move(steps)), options_(opts), action_(-1), actions_(0) {}

    void paint(Frame& f) override {
        natives_.resize(steps_.size());
        for (std::size_t i = 0; i < steps_.size(); ++i) natives_[i] = steps_[i].nativeRef();
        int r = f.checklist(id_.c_str(), natives_.empty() ? nullptr : &natives_[0],
                            static_cast<int>(natives_.size()), options_);
        for (std::size_t i = 0; i < steps_.size(); ++i) steps_[i].readBack();
        if (r >= 0) { action_ = r; ++actions_; if (onAction_) onAction_(*this, r); }
    }

    Checklist& onAction(Action cb) { onAction_ = std::move(cb); return *this; }
    void trigger(int index) { action_ = index; ++actions_; if (onAction_) onAction_(*this, index); }
    int action() const { return action_; }
    int actions() const { return actions_; }
    std::vector<CheckStep>& steps() { return steps_; }
    ChecklistOptions& options() { return options_; }

private:
    std::string id_;
    std::vector<CheckStep> steps_;
    std::vector<cui_check_step> natives_;
    ChecklistOptions options_;
    int action_, actions_;
    Action onAction_;
};

/* Cron schedule picker with a friendly editor. Holds a stable cron buffer. */
class SchedulePicker : public Widget {
public:
    typedef std::function<void(SchedulePicker&, const ScheduleResult&)> Change;
    explicit SchedulePicker(std::string id, std::string cron = std::string("0 9 * * *"),
                            ScheduleOptions opts = ScheduleOptions())
        : id_(key(id)), options_(opts), changes_(0), result_() {
        buffer_.assign(cron.begin(), cron.end());
        buffer_.push_back('\0');
    }

    void paint(Frame& f) override {
        result_ = f.schedulePicker(id_.c_str(), &buffer_[0], buffer_.size(), options_);
        if (result_.changed()) { ++changes_; if (onChange_) onChange_(*this, result_); }
    }

    SchedulePicker& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void trigger() { ++changes_; if (onChange_) onChange_(*this, result_); }
    std::string cron() const {
        if (buffer_.empty()) return std::string();
        return std::string(buffer_.empty() ? "" : &buffer_[0]);
    }
    const ScheduleResult& result() const { return result_; }
    int changes() const { return changes_; }
    ScheduleOptions& options() { return options_; }

private:
    std::string id_;
    std::vector<char> buffer_;
    ScheduleOptions options_;
    int changes_;
    ScheduleResult result_;
    Change onChange_;
};

/* Rolling countdown timer. */
class Countdown : public Widget {
public:
    Countdown(std::string id, double seconds_left, CountdownOptions opts = CountdownOptions())
        : id_(key(id)), seconds_(seconds_left), options_(opts) {}
    void paint(Frame& f) override { f.countdown(id_.c_str(), seconds_, options_); }
    void setSeconds(double v) { seconds_ = v; }
    double seconds() const { return seconds_; }
    CountdownOptions& options() { return options_; }
private:
    std::string id_;
    double seconds_;
    CountdownOptions options_;
};

/* Odometer number whose digits roll to their new value. */
class Counter : public Widget {
public:
    Counter(std::string id, double value, CounterOptions opts = CounterOptions())
        : id_(key(id)), value_(value), options_(opts) {}
    void paint(Frame& f) override { f.counter(id_.c_str(), value_, options_); }
    void setValue(double v) { value_ = v; }
    double value() const { return value_; }
    CounterOptions& options() { return options_; }
private:
    std::string id_;
    double value_;
    CounterOptions options_;
};

/* Ticker tape of scrolling items that pauses on hover. */
class Ticker : public Widget {
public:
    Ticker(std::string id, std::vector<TickerItem> items, TickerOptions opts = TickerOptions())
        : id_(key(id)), items_(std::move(items)), options_(opts) {}
    void paint(Frame& f) override {
        natives_.resize(items_.size());
        for (std::size_t i = 0; i < items_.size(); ++i) natives_[i] = items_[i].nativeRef();
        f.ticker(id_.c_str(), natives_.empty() ? nullptr : &natives_[0],
                 static_cast<int>(natives_.size()), options_);
    }
    std::vector<TickerItem>& items() { return items_; }
    TickerOptions& options() { return options_; }
private:
    std::string id_;
    std::vector<TickerItem> items_;
    std::vector<cui_ticker_item> natives_;
    TickerOptions options_;
};

/* --------------------------------------------------------------------- */
/* App chrome - toolbar / status bar / doc tabs / dock / theme             */
/* --------------------------------------------------------------------- */

/* Toolbar strip. Add ToolButton / ToolSeparator / ToolSpacer children. */
class Toolbar : public Container {
public:
    explicit Toolbar(ToolbarOptions opts = ToolbarOptions())
        : id_(key("toolbar")), options_(opts) {}
    void paint(Frame& f) override {
        ToolbarScope scope(f.native(), id_.c_str(), options_.native());
        paintChildren(f);
    }
    ToolbarOptions& options() { return options_; }
private:
    std::string id_;
    ToolbarOptions options_;
};

/* A single toolbar button. Call toggleable() to make it a press toggle. */
class ToolButton : public Widget {
public:
    typedef std::function<void(ToolButton&)> Click;
    ToolButton(std::string label, std::string icon = std::string(),
               ToolOptions opts = ToolOptions())
        : label_(std::move(label)), icon_(std::move(icon)), options_(opts),
          toggle_value_(false), toggle_on_(false), clicks_(0) {
        options_.label(label_);
    }
    void paint(Frame& f) override {
        options_.toggle(toggle_on_ ? &toggle_value_ : nullptr);
        bool clicked = f.toolbarButton(icon_.empty() ? nullptr : icon_.c_str(), options_);
        // CUI flips *toggle itself when clicked; don't flip it again here.
        if (clicked) {
            ++clicks_;
            if (onClick_) onClick_(*this);
        }
    }
    ToolButton& onClick(Click cb)        { onClick_ = std::move(cb); return *this; }
    ToolButton& tooltip(std::string v)   { options_.tooltip(std::move(v)); return *this; }
    ToolButton& shortcut(std::string v)  { options_.shortcut(std::move(v)); return *this; }
    ToolButton& toggleable(bool initial = false) {
        toggle_on_ = true; toggle_value_ = initial; return *this;
    }
    ToolButton& disabled(bool v = true)  { options_.disabled(v); return *this; }
    ToolButton& tone(Tone v)             { options_.tone(v); return *this; }
    /* Change the visible label while keeping the widget identity stable.
     * CUI treats "text###key" as a changing label with a fixed key. */
    ToolButton& setText(std::string v)   { options_.label(std::move(v)); return *this; }
    void setToggled(bool v)              { toggle_value_ = v; }
    bool toggled() const                 { return toggle_value_; }
    bool isToggle() const                { return toggle_on_; }
    int clicks() const                   { return clicks_; }
    void trigger()                       { ++clicks_; if (toggle_on_) toggle_value_ = !toggle_value_; if (onClick_) onClick_(*this); }
    ToolOptions& options()               { return options_; }
private:
    std::string label_, icon_;
    ToolOptions options_;
    bool toggle_value_, toggle_on_;
    int clicks_;
    Click onClick_;
};

class ToolSeparator : public Widget {
public:
    void paint(Frame& f) override { f.toolbarSeparator(); }
};

class ToolSpacer : public Widget {
public:
    void paint(Frame& f) override { f.toolbarSpacer(); }
};

/* Status bar strip. Add StatusText / StatusItem / StatusProgress / StatusSpacer. */
class StatusBar : public Container {
public:
    explicit StatusBar(StatusBarOptions opts = StatusBarOptions())
        : id_(key("status")), options_(opts) {}
    void paint(Frame& f) override {
        StatusBarScope scope(f.native(), id_.c_str(), options_.native());
        paintChildren(f);
    }
    StatusBarOptions& options() { return options_; }
private:
    std::string id_;
    StatusBarOptions options_;
};

class StatusText : public Widget {
public:
    StatusText(std::string text, StatusItemOptions opts = StatusItemOptions())
        : text_(std::move(text)), options_(opts) {}
    void paint(Frame& f) override { f.statusBarText(text_.c_str(), options_); }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
    StatusItemOptions& options() { return options_; }
private:
    std::string text_;
    StatusItemOptions options_;
};

class StatusItem : public Widget {
public:
    typedef std::function<void(StatusItem&)> Click;
    StatusItem(std::string label, StatusItemOptions opts = StatusItemOptions())
        : label_(std::move(label)), options_(opts), clicks_(0) {}
    void paint(Frame& f) override {
        if (f.statusBarItem(label_.c_str(), options_)) {
            ++clicks_;
            if (onClick_) onClick_(*this);
        }
    }
    StatusItem& onClick(Click cb) { onClick_ = std::move(cb); return *this; }
    void setLabel(std::string v) { label_ = std::move(v); }
    const std::string& label() const { return label_; }
    int clicks() const { return clicks_; }
    void trigger() { ++clicks_; if (onClick_) onClick_(*this); }
    StatusItemOptions& options() { return options_; }
private:
    std::string label_;
    StatusItemOptions options_;
    int clicks_;
    Click onClick_;
};

class StatusProgress : public Widget {
public:
    StatusProgress(float value, StatusProgressOptions opts = StatusProgressOptions())
        : value_(value), options_(opts) {}
    void paint(Frame& f) override { f.statusBarProgress(value_, options_); }
    void setValue(float v) { value_ = v; }
    float value() const { return value_; }
    StatusProgressOptions& options() { return options_; }
private:
    float value_;
    StatusProgressOptions options_;
};

class StatusSpacer : public Widget {
public:
    void paint(Frame& f) override { f.statusBarSpacer(); }
};

/* Editor-style document tabs. The widget owns the selected index and applies
 * close/move requests reported by CUI to its own tab vector. */
class DocTabs : public Widget {
public:
    typedef std::function<void(DocTabs&, const DocTabsResult&)> Change;
    DocTabs(std::vector<DocTab> tabs, DocTabsOptions opts = DocTabsOptions())
        : tabs_(std::move(tabs)), options_(opts), selected_(0), changes_(0) {}
    void paint(Frame& f) override {
        natives_.resize(tabs_.size());
        for (std::size_t i = 0; i < tabs_.size(); ++i) natives_[i] = tabs_[i].nativeRef();
        if (selected_ >= static_cast<int>(tabs_.size()) && !tabs_.empty()) selected_ = 0;
        DocTabsResult r = f.docTabs(key("doctabs").c_str(),
                                    natives_.empty() ? nullptr : &natives_[0],
                                    static_cast<int>(natives_.size()), selected_, options_);
        if (r.hasClose() && r.close() >= 0 && r.close() < static_cast<int>(tabs_.size())) {
            tabs_.erase(tabs_.begin() + r.close());
            if (selected_ >= static_cast<int>(tabs_.size())) {
                selected_ = tabs_.empty() ? 0 : static_cast<int>(tabs_.size()) - 1;
            }
        }
        if (r.hasMove() && r.moveFrom() >= 0 && r.moveFrom() < static_cast<int>(tabs_.size())
            && r.moveTo() >= 0 && r.moveTo() < static_cast<int>(tabs_.size())) {
            DocTab moved = tabs_[static_cast<std::size_t>(r.moveFrom())];
            tabs_.erase(tabs_.begin() + r.moveFrom());
            tabs_.insert(tabs_.begin() + r.moveTo(), moved);
        }
        if (r.changed() || r.hasClose() || r.hasMove()) {
            ++changes_;
            last_ = r;
            if (onChange_) onChange_(*this, r);
        }
    }
    DocTabs& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void trigger() {
        ++changes_;
        DocTabsResult r;
        if (onChange_) onChange_(*this, r);
    }
    std::vector<DocTab>& tabs() { return tabs_; }
    void addTab(DocTab t) { tabs_.push_back(std::move(t)); }
    int selected() const { return selected_; }
    void setSelected(int v) { selected_ = v; }
    int changes() const { return changes_; }
    const DocTabsResult& lastResult() const { return last_; }
    DocTabsOptions& options() { return options_; }
private:
    std::vector<DocTab> tabs_;
    std::vector<cui_doc_tab> natives_;
    DocTabsOptions options_;
    int selected_, changes_;
    DocTabsResult last_;
    Change onChange_;
};

/* IDE-style dockspace. Add DockPanel children; they are laid out by CUI. */
class Dockspace : public Container {
public:
    explicit Dockspace(std::string id, DockspaceOptions opts = DockspaceOptions())
        : id_(key(id)), options_(opts) {}
    void paint(Frame& f) override {
        DockspaceScope scope(f.native(), id_.c_str(), options_.native());
        paintChildren(f);
    }
    /* Persist / restore the current layout by dockspace id. */
    std::string saveLayout(Frame& f, std::size_t cap = 512) {
        (void)cap;
        return f.dockSave(id_.c_str(), cap);
    }
    bool loadLayout(Frame& f, const char* text) { return f.dockLoad(id_.c_str(), text); }
    DockspaceOptions& options() { return options_; }
private:
    std::string id_;
    DockspaceOptions options_;
};

/* A dockable panel. Content is built only while its tab is visible. */
class DockPanel : public Container {
public:
    DockPanel(std::string title, DockPanelOptions opts = DockPanelOptions(), bool open = true)
        : title_(std::move(title)), options_(opts), open_(open) {}
    void paint(Frame& f) override {
        DockPanelScope scope(f.native(), title_.c_str(), &open_, options_.native());
        if (scope.open()) paintChildren(f);
    }
    bool isOpen() const { return open_; }
    void setOpen(bool v) { open_ = v; }
    void trigger() { open_ = !open_; }
    DockPanelOptions& options() { return options_; }
private:
    std::string title_;
    DockPanelOptions options_;
    bool open_;
};

/* User account menu with an avatar and a menu of items between begin/end. */
class UserMenu : public Container {
public:
    UserMenu(std::string name, UserMenuOptions opts = UserMenuOptions())
        : name_(std::move(name)), options_(opts) {}
    void paint(Frame& f) override {
        UserMenuScope scope(f.native(), name_.c_str(), options_.native());
        if (scope.open()) paintChildren(f);
    }
    void setName(std::string v) { name_ = std::move(v); }
    const std::string& name() const { return name_; }
    UserMenuOptions& options() { return options_; }
private:
    std::string name_;
    UserMenuOptions options_;
};

/* Floating action button that fans out related actions. */
class SpeedDial : public Widget {
public:
    typedef std::function<void(SpeedDial&, int)> Click;
    SpeedDial(std::string id, std::vector<SpeedAction> actions,
              SpeedDialOptions opts = SpeedDialOptions())
        : id_(key(id)), actions_(std::move(actions)), options_(opts),
          chosen_(-1), clicks_(0) {}
    void paint(Frame& f) override {
        natives_.resize(actions_.size());
        for (std::size_t i = 0; i < actions_.size(); ++i) natives_[i] = actions_[i].native();
        int idx = f.speedDial(id_.c_str(), natives_.empty() ? nullptr : &natives_[0],
                              static_cast<int>(natives_.size()), options_);
        if (idx >= 0) {
            chosen_ = idx; ++clicks_;
            if (onClick_) onClick_(*this, idx);
        }
    }
    SpeedDial& onClick(Click cb) { onClick_ = std::move(cb); return *this; }
    void trigger(int index = 0) {
        chosen_ = index; ++clicks_;
        if (onClick_) onClick_(*this, index);
    }
    std::vector<SpeedAction>& actions() { return actions_; }
    int lastIndex() const { return chosen_; }
    int clicks() const { return clicks_; }
    SpeedDialOptions& options() { return options_; }
private:
    std::string id_;
    std::vector<SpeedAction> actions_;
    std::vector<cui_speed_action> natives_;
    SpeedDialOptions options_;
    int chosen_, clicks_;
    Click onClick_;
};

/* Compact light/dark/(system) segmented control. Mode: 0/1/2. */
class ThemeSwitcher : public Widget {
public:
    typedef std::function<void(ThemeSwitcher&, int)> Change;
    explicit ThemeSwitcher(int mode = 0, bool with_system = false)
        : mode_(mode), with_system_(with_system), changes_(0) {}
    void paint(Frame& f) override {
        if (f.themeSwitcher(mode_, with_system_)) {
            ++changes_;
            if (onChange_) onChange_(*this, mode_);
        }
    }
    ThemeSwitcher& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void trigger(int mode) {
        mode_ = mode; ++changes_;
        if (onChange_) onChange_(*this, mode_);
    }
    int mode() const { return mode_; }
    void setMode(int v) { mode_ = v; }
    int changes() const { return changes_; }
private:
    int mode_;
    bool with_system_;
    int changes_;
    Change onChange_;
};

/* Sun/moon icon button that toggles the theme. */
class ThemeToggle : public Widget {
public:
    typedef std::function<void(ThemeToggle&)> Click;
    ThemeToggle() : changes_(0) {}
    void paint(Frame& f) override {
        if (f.themeToggle()) {
            ++changes_;
            if (onClick_) onClick_(*this);
        }
    }
    ThemeToggle& onClick(Click cb) { onClick_ = std::move(cb); return *this; }
    void trigger() { ++changes_; if (onClick_) onClick_(*this); }
    int clicks() const { return changes_; }
private:
    int changes_;
    Click onClick_;
};

/* --------------------------------------------------------------------- */
/* Disclosure & presentation containers                                    */
/* --------------------------------------------------------------------- */

/* A lightweight container that just paints its children. Used as a pane by
 * Split / Carousel / Reorder / CardStack so each sub-region owns its widgets. */
class Pane : public Container {
public:
    void paint(Frame& f) override { paintChildren(f); }
};

/* Two panes with a draggable divider. Add widgets via first() / second(). */
class Split : public Container {
public:
    Split(std::string id, SplitOptions opts = SplitOptions(), float ratio = 0.5f)
        : id_(key(id)), ratio_(ratio), options_(opts) {
        first_ = &add<Pane>();
        second_ = &add<Pane>();
    }
    void paint(Frame& f) override {
        SplitScope scope(f.native(), id_.c_str(), &ratio_, options_.native());
        first_->paint(f);
        scope.next();
        second_->paint(f);
    }
    Container& first()  { return *first_; }
    Container& second() { return *second_; }
    float ratio() const { return ratio_; }
    void setRatio(float v) { ratio_ = v; }
    SplitOptions& options() { return options_; }
private:
    std::string id_;
    float ratio_;
    SplitOptions options_;
    Pane* first_, *second_;
};

/* Slides with arrows/dots. Add one Pane of content per slide via addSlide(). */
class Carousel : public Container {
public:
    Carousel(std::string id, CarouselOptions opts = CarouselOptions())
        : id_(key(id)), index_(0), changes_(0), options_(opts) {}
    void paint(Frame& f) override {
        CarouselScope scope(f.native(), id_.c_str(), static_cast<int>(panes_.size()),
                            &index_, options_.native());
        if (scope.open()) {
            for (std::size_t i = 0; i < panes_.size(); ++i) {
                scope.slideBegin();
                panes_[i]->paint(f);
                scope.slideEnd();
            }
        }
        if (index_ != lastIndex_) {
            lastIndex_ = index_; ++changes_;
            if (onChange_) onChange_(*this, index_);
        }
    }
    /* Create a new slide pane and return it for adding content. */
    Pane& addSlide() {
        std::unique_ptr<Pane> p(new Pane());
        Pane& ref = *p;
        panes_.push_back(std::move(p));
        return ref;
    }
    typedef std::function<void(Carousel&, int)> Change;
    Carousel& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void trigger(int index) {
        index_ = index; lastIndex_ = index; ++changes_;
        if (onChange_) onChange_(*this, index_);
    }
    int index() const { return index_; }
    void setIndex(int v) { index_ = v; }
    int changes() const { return changes_; }
    CarouselOptions& options() { return options_; }
private:
    std::string id_;
    int index_, lastIndex_ = 0, changes_;
    CarouselOptions options_;
    std::vector<std::unique_ptr<Pane> > panes_;
    Change onChange_;
};

/* A deck of cards; the top card can be flicked left/right. Add one Pane per
 * card in top-to-bottom order via addCard(). */
class CardStack : public Container {
public:
    typedef std::function<void(CardStack&, int)> Flick;
    CardStack(std::string id, CardStackOptions opts = CardStackOptions())
        : id_(key(id)), options_(opts), flick_(0), flicks_(0) {}
    void paint(Frame& f) override {
        int flick = 0;
        {
            CardStackScope scope(f.native(), id_.c_str(),
                                 static_cast<int>(panes_.size()), options_.native(), &flick);
            for (std::size_t i = 0; i < panes_.size(); ++i) {
                CardStackScope::itemBegin(f.native(), static_cast<int>(i));
                panes_[i]->paint(f);
                CardStackScope::itemEnd(f.native());
            }
        }
        flick_ = flick;
        if (flick != 0) {
            ++flicks_;
            if (onFlick_) onFlick_(*this, flick);
        }
    }
    Pane& addCard() {
        std::unique_ptr<Pane> p(new Pane());
        Pane& ref = *p;
        panes_.push_back(std::move(p));
        return ref;
    }
    CardStack& onFlick(Flick cb) { onFlick_ = std::move(cb); return *this; }
    void trigger(int dir) {
        flick_ = dir; ++flicks_;
        if (onFlick_) onFlick_(*this, dir);
    }
    int lastFlick() const { return flick_; }
    int flicks() const { return flicks_; }
    CardStackOptions& options() { return options_; }
private:
    std::string id_;
    CardStackOptions options_;
    int flick_, flicks_;
    std::vector<std::unique_ptr<Pane> > panes_;
    Flick onFlick_;
};

/* A card with a soft light following the pointer. */
class Spotlight : public Container {
public:
    explicit Spotlight(SpotlightOptions opts = SpotlightOptions())
        : id_(key("spotlight")), options_(opts) {}
    void paint(Frame& f) override {
        SpotlightScope scope(f.native(), id_.c_str(), options_.native());
        paintChildren(f);
    }
    SpotlightOptions& options() { return options_; }
private:
    std::string id_;
    SpotlightOptions options_;
};

/* Rich content shown when the pointer rests on the previous component.
 * Place right after the widget it belongs to, like other anchored popups. */
class HoverCard : public Container {
public:
    HoverCard(std::string label = "hover", HoverCardOptions opts = HoverCardOptions())
        : label_(std::move(label)), popupId_(key(label_)), options_(opts) {}
    void paint(Frame& f) override {
        HoverCardScope scope(f.native(), popupId_.c_str(), options_.native());
        if (scope.open()) paintChildren(f);
    }
    HoverCardOptions& options() { return options_; }
private:
    std::string label_, popupId_;
    HoverCardOptions options_;
};

/* Card whose header opens a body with a height spring. */
class ExpandableCard : public Container {
public:
    ExpandableCard(std::string title, ExpandableCardOptions opts = ExpandableCardOptions(),
                   bool open = false)
        : title_(std::move(title)), options_(opts), open_(open), toggles_(0) {}
    void paint(Frame& f) override {
        bool before = open_;
        ExpandableCardScope scope(f.native(), title_.c_str(), &open_, options_.native());
        if (scope.open()) paintChildren(f);
        if (open_ != before) {
            ++toggles_;
            if (onToggle_) onToggle_(*this);
        }
    }
    typedef std::function<void(ExpandableCard&)> Toggle;
    ExpandableCard& onToggle(Toggle cb) { onToggle_ = std::move(cb); return *this; }
    void trigger() {
        open_ = !open_; ++toggles_;
        if (onToggle_) onToggle_(*this);
    }
    bool isOpen() const { return open_; }
    void setOpen(bool v) { open_ = v; }
    int toggles() const { return toggles_; }
    ExpandableCardOptions& options() { return options_; }
private:
    std::string title_;
    ExpandableCardOptions options_;
    bool open_;
    int toggles_;
    Toggle onToggle_;
};

/* Reorderable list. order_ holds item indices in display order; CUI rewrites
 * it on drop. Add one Pane per row (in display order). */
class Reorder : public Container {
public:
    typedef std::function<void(Reorder&)> Change;
    explicit Reorder(std::string id, std::vector<int> order = std::vector<int>())
        : id_(key(id)), order_(std::move(order)), changes_(0) {}
    void paint(Frame& f) override {
        bool changed = false;
        {
            ReorderScope scope(f.native(), id_.c_str(),
                               order_.empty() ? nullptr : &order_[0],
                               static_cast<int>(order_.size()), &changed);
            for (std::size_t i = 0; i < panes_.size(); ++i) {
                ReorderScope::itemBegin(f.native(), static_cast<int>(i));
                panes_[i]->paint(f);
                ReorderScope::itemEnd(f.native());
            }
        }
        if (changed) {
            ++changes_;
            if (onChange_) onChange_(*this);
        }
    }
    /* Add a row for the item at the given display position. */
    Pane& addRow() {
        std::unique_ptr<Pane> p(new Pane());
        Pane& ref = *p;
        panes_.push_back(std::move(p));
        order_.push_back(static_cast<int>(panes_.size()) - 1);
        return ref;
    }
    Reorder& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void trigger() { ++changes_; if (onChange_) onChange_(*this); }
    std::vector<int>& order() { return order_; }
    int changes() const { return changes_; }
private:
    std::string id_;
    std::vector<int> order_;
    std::vector<std::unique_ptr<Pane> > panes_;
    int changes_;
    Change onChange_;
};

/* Row with swipe-revealed actions. Add row content as children. */
class SwipeItem : public Container {
public:
    typedef std::function<void(SwipeItem&, int)> Action;
    SwipeItem(std::string id, std::vector<SwipeAction> left,
              std::vector<SwipeAction> right)
        : id_(key(id)), left_(std::move(left)), right_(std::move(right)),
          action_(-1), changes_(0) {}
    void paint(Frame& f) override {
        int action = -1;
        {
            std::size_t lc = left_.size(), rc = right_.size();
            std::vector<cui_swipe_action> ln(lc), rn(rc);
            for (std::size_t i = 0; i < lc; ++i) ln[i] = left_[i].native();
            for (std::size_t i = 0; i < rc; ++i) rn[i] = right_[i].native();
            SwipeItemScope scope(f.native(), id_.c_str(),
                                 ln.empty() ? nullptr : &ln[0], static_cast<int>(lc),
                                 rn.empty() ? nullptr : &rn[0], static_cast<int>(rc),
                                 &action);
            paintChildren(f);
        }
        if (action >= 0) {
            action_ = action; ++changes_;
            if (onAction_) onAction_(*this, action);
        }
    }
    SwipeItem& onAction(Action cb) { onAction_ = std::move(cb); return *this; }
    void trigger(int index) {
        action_ = index; ++changes_;
        if (onAction_) onAction_(*this, index);
    }
    int lastAction() const { return action_; }
    int changes() const { return changes_; }
private:
    std::string id_;
    std::vector<SwipeAction> left_, right_;
    int action_, changes_;
    Action onAction_;
};

/* Table of contents for a scroll area; reports the active section index. */
class Toc : public Widget {
public:
    typedef std::function<void(Toc&, int)> Change;
    Toc(std::string scroll_id, std::vector<TocItem> items)
        : scrollId_(std::move(scroll_id)), items_(std::move(items)),
          active_(-1), changes_(0) {}
    void paint(Frame& f) override {
        natives_.resize(items_.size());
        for (std::size_t i = 0; i < items_.size(); ++i) natives_[i] = items_[i].native();
        int idx = f.toc(scrollId_.c_str(),
                        natives_.empty() ? nullptr : &natives_[0],
                        static_cast<int>(natives_.size()));
        if (idx >= 0 && idx != active_) {
            active_ = idx; ++changes_;
            if (onChange_) onChange_(*this, idx);
        }
    }
    /* Mark a section heading inside the scroll area. */
    static void anchor(Frame& f, const char* name) { f.tocAnchor(name); }
    Toc& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void trigger(int index) {
        active_ = index; ++changes_;
        if (onChange_) onChange_(*this, index);
    }
    int active() const { return active_; }
    int changes() const { return changes_; }
    std::vector<TocItem>& items() { return items_; }
private:
    std::string scrollId_;
    std::vector<TocItem> items_;
    std::vector<cui_toc_item> natives_;
    int active_, changes_;
    Change onChange_;
};

/* A small confirmation question anchored to the previous component. Use
 * open()/close() (queued to the next frame) then read the onConfirm callback. */
class ConfirmPopover : public Widget {
public:
    enum class Action { None, Open, Close, Toggle };
    typedef std::function<void(ConfirmPopover&)> Confirm;
    ConfirmPopover(std::string id, ConfirmPopoverOptions opts = ConfirmPopoverOptions())
        : id_(key(id)), options_(opts), pending_(Action::None), confirmed_(0), confirmedFlag_(false) {}
    void paint(Frame& f) override {
        if (pending_ != Action::None) {
            switch (pending_) {
                case Action::Open:   f.popoverOpen(id_.c_str());   break;
                case Action::Close:  f.popoverClose(id_.c_str());  break;
                case Action::Toggle: f.popoverToggle(id_.c_str()); break;
                default: break;
            }
            pending_ = Action::None;
        }
        if (f.confirmPopover(id_.c_str(), options_)) {
            ++confirmed_; confirmedFlag_ = true;
            if (onConfirm_) onConfirm_(*this);
        }
    }
    ConfirmPopover& onConfirm(Confirm cb) { onConfirm_ = std::move(cb); return *this; }
    void open()   { pending_ = Action::Open; }
    void close()  { pending_ = Action::Close; }
    void toggle() { pending_ = Action::Toggle; }
    void trigger() {
        ++confirmed_; confirmedFlag_ = true;
        if (onConfirm_) onConfirm_(*this);
    }
    int confirmed() const { return confirmed_; }
    bool wasConfirmed() const { return confirmedFlag_; }
    ConfirmPopoverOptions& options() { return options_; }
private:
    std::string id_;
    ConfirmPopoverOptions options_;
    Action pending_;
    int confirmed_;
    bool confirmedFlag_;
    Confirm onConfirm_;
};

/* Text clamped to a few lines with a fade and Show more/Show less. */
class ExpandableText : public Widget {
public:
    typedef std::function<void(ExpandableText&, bool)> Change;
    ExpandableText(std::string id, std::string text,
                   ExpandableTextOptions opts = ExpandableTextOptions())
        : id_(key(id)), text_(std::move(text)), options_(opts),
          expanded_(false), changes_(0) {}
    void paint(Frame& f) override {
        bool was = expanded_;
        expanded_ = f.expandableText(id_.c_str(), text_.c_str(), options_);
        if (expanded_ != was) {
            ++changes_;
            if (onChange_) onChange_(*this, expanded_);
        }
    }
    ExpandableText& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void trigger() {
        expanded_ = !expanded_; ++changes_;
        if (onChange_) onChange_(*this, expanded_);
    }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
    bool isExpanded() const { return expanded_; }
    int changes() const { return changes_; }
    ExpandableTextOptions& options() { return options_; }
private:
    std::string id_, text_;
    ExpandableTextOptions options_;
    bool expanded_;
    int changes_;
    Change onChange_;
};

/* --------------------------------------------------------------------- */
/* More inputs                                                            */
/* --------------------------------------------------------------------- */

/* Inline edit: static text that becomes a field in place on click / Enter. */
class InlineEdit : public TextBufferBase {
public:
    typedef std::function<void(InlineEdit&, const std::string&)> Change;

    explicit InlineEdit(std::string initial = "", std::size_t capacity = 256)
        : TextBufferBase(std::move(initial), capacity) {}

    void paint(Frame& f) override {
        int r = f.inlineEdit(id_.c_str(), data(), size(), options_);
        if (r == CUI_CHANGED && change_) change_(*this, text());
    }
    InlineEdit& onChange(Change c) { change_ = std::move(c); return *this; }
    InlineEditOptions& options() { return options_; }
    void trigger() { if (change_) change_(*this, text()); }
private:
    InlineEditOptions options_;
    Change change_;
};

/* Emoji: a single emoji drawn as an inline component. */
class Emoji : public Widget {
public:
    explicit Emoji(std::string utf8, float size = 0.0f)
        : utf8_(std::move(utf8)), size_(size) {}
    void paint(Frame& f) override { f.emoji(utf8_.c_str(), size_); }
    void setEmoji(std::string v) { utf8_ = std::move(v); }
    const std::string& emoji() const { return utf8_; }
private:
    std::string utf8_;
    float size_;
};

/* Emoji picker with search, groups, recents and skin tones. Put it inside a
 * Popover to open from a button; the picked emoji is copied into a string. */
class EmojiPicker : public Widget {
public:
    typedef std::function<void(EmojiPicker&, const std::string&)> Pick;

    explicit EmojiPicker(EmojiPickerOptions opts = EmojiPickerOptions())
        : options_(std::move(opts)) {}

    void paint(Frame& f) override {
        const char* picked = f.emojiPicker(id_.c_str(), options_);
        if (picked && *picked && pick_) pick_(*this, std::string(picked));
    }
    EmojiPicker& onPick(Pick c) { pick_ = std::move(c); return *this; }
    EmojiPickerOptions& options() { return options_; }
    int tone() const { return options_.tone(); }
    std::string recent() const { return options_.recent(); }
    void trigger(const std::string& e) { last_ = e; if (pick_) pick_(*this, e); }
    const std::string& last() const { return last_; }
private:
    EmojiPickerOptions options_;
    Pick pick_;
    std::string last_;
};

/* Signature pad: draw strokes with mouse / pen. Points are read live from
 * CUI during paint into retained storage; `clear()` schedules a reset. */
class SignaturePad : public Widget {
public:
    typedef std::function<void(SignaturePad&)> Stroke;

    explicit SignaturePad(SignatureOptions opts = SignatureOptions())
        : options_(std::move(opts)), pointCount_(0), strokeCount_(0), clearPending_(false) {}

    void paint(Frame& f) override {
        if (clearPending_) { f.signatureClear(id_.c_str()); clearPending_ = false; }
        bool drawing = f.signaturePad(id_.c_str(), options_);
        const cui_vec2* pts = nullptr;
        const int* ends = nullptr;
        pointCount_ = f.signaturePoints(id_.c_str(), &pts, &ends, &strokeCount_);
        (void)drawing;
        if (strokeCount_ > 0 && stroke_) stroke_(*this);
    }
    SignaturePad& onStroke(Stroke c) { stroke_ = std::move(c); return *this; }
    SignatureOptions& options() { return options_; }
    void clear() { clearPending_ = true; pointCount_ = 0; strokeCount_ = 0; }
    int pointCount() const { return pointCount_; }
    int strokeCount() const { return strokeCount_; }
    void trigger() { if (stroke_) stroke_(*this); }
private:
    SignatureOptions options_;
    Stroke stroke_;
    int pointCount_, strokeCount_;
    bool clearPending_;
};

/* Dropzone: drop files from the OS or click to browse. Files dropped this
 * frame are copied into retained storage; -1 means the control was clicked. */
class Dropzone : public Widget {
public:
    typedef std::function<void(Dropzone&, const std::vector<std::string>&)> Drop;
    typedef std::function<void(Dropzone&)> Browse;

    explicit Dropzone(DropzoneOptions opts = DropzoneOptions())
        : options_(std::move(opts)), lastCount_(0), clicks_(0) {}

    void paint(Frame& f) override {
        int r = f.dropzone(id_.c_str(), options_);
        if (r < 0) {
            ++clicks_;
            if (browse_) browse_(*this);
        } else if (r > 0) {
            lastCount_ = r;
            files_.clear();
            for (int i = 0; i < r; ++i) {
                const char* p = f.droppedFile(i);
                files_.push_back(p ? p : "");
            }
            if (drop_) drop_(*this, files_);
        }
    }
    Dropzone& onDrop(Drop c) { drop_ = std::move(c); return *this; }
    Dropzone& onBrowse(Browse c) { browse_ = std::move(c); return *this; }
    DropzoneOptions& options() { return options_; }
    const std::vector<std::string>& files() const { return files_; }
    int lastCount() const { return lastCount_; }
    int clicks() const { return clicks_; }
    void trigger() { ++clicks_; if (browse_) browse_(*this); }
private:
    DropzoneOptions options_;
    Drop drop_;
    Browse browse_;
    std::vector<std::string> files_;
    int lastCount_, clicks_;
};

/* Wheel picker: a draggable drum of string options. */
class WheelPicker : public Widget {
public:
    typedef std::function<void(WheelPicker&, int)> Change;

    WheelPicker(std::vector<std::string> items, int initial = 0,
                WheelOptions opts = WheelOptions())
        : items_(std::move(items)), options_(std::move(opts)), index_(initial), changes_(0) {}

    void paint(Frame& f) override {
        /* CUI keeps the `items` pointer array in a deferred paint callback, so
         * it must stay alive until the end of the frame - keep it as a member. */
        ptrs_ = detail::cStringArray(items_);
        if (f.wheelPicker(id_.c_str(), ptrs_.empty() ? nullptr : &ptrs_[0],
                          static_cast<int>(items_.size()), index_, options_)) {
            ++changes_;
            if (change_) change_(*this, index_);
        }
    }
    WheelPicker& onChange(Change c) { change_ = std::move(c); return *this; }
    WheelOptions& options() { return options_; }
    void setIndex(int v) { index_ = v; }
    int index() const { return index_; }
    int changes() const { return changes_; }
    void trigger(int i = 0) { index_ = i; ++changes_; if (change_) change_(*this, index_); }
private:
    std::vector<std::string> items_;
    std::vector<const char*> ptrs_;   // stable pointers for CUI's deferred wheel paint
    WheelOptions options_;
    int index_, changes_;
    Change change_;
};

/* Shortcut recorder: click and press a key combination to capture it. */
class ShortcutRecorder : public Widget {
public:
    typedef std::function<void(ShortcutRecorder&, KeyCombo)> Change;

    explicit ShortcutRecorder(KeyCombo initial = KeyCombo(),
                              ShortcutRecorderOptions opts = ShortcutRecorderOptions())
        : combo_(initial), options_(std::move(opts)), changes_(0) {}

    void paint(Frame& f) override {
        if (f.shortcutRecorder(id_.c_str(), combo_.nativeRef(), options_)) {
            ++changes_;
            if (change_) change_(*this, combo_);
        }
    }
    ShortcutRecorder& onChange(Change c) { change_ = std::move(c); return *this; }
    ShortcutRecorderOptions& options() { return options_; }
    std::string label(Frame& f) const { return f.shortcutLabel(combo_.native()); }
    void setCombo(KeyCombo v) { combo_ = v; }
    KeyCombo combo() const { return combo_; }
    int changes() const { return changes_; }
    void trigger() { ++changes_; if (change_) change_(*this, combo_); }
private:
    KeyCombo combo_;
    ShortcutRecorderOptions options_;
    int changes_;
    Change change_;
};

/* Reactions: icon pills with counts. Each click flips `active` and adjusts
 * the count; the changed index is reported and read back into the items. */
class Reactions : public Widget {
public:
    typedef std::function<void(Reactions&, int)> Change;

    explicit Reactions(std::vector<Reaction> items)
        : items_(std::move(items)), changes_(0) {}

    void paint(Frame& f) override {
        for (std::size_t i = 0; i < items_.size(); ++i) items_[i].syncInit();
        std::vector<cui_reaction> native;
        native.reserve(items_.size());
        for (std::size_t i = 0; i < items_.size(); ++i) native.push_back(items_[i].native());
        int changed = f.reactions(id_.c_str(), native.empty() ? nullptr : &native[0],
                                  static_cast<int>(native.size()));
        for (std::size_t i = 0; i < items_.size(); ++i) {
            items_[i].nativeRef() = native[i];
            items_[i].syncFromNative();
        }
        if (changed >= 0) { ++changes_; if (change_) change_(*this, changed); }
    }
    Reactions& onChange(Change c) { change_ = std::move(c); return *this; }
    const std::vector<Reaction>& items() const { return items_; }
    std::vector<Reaction>& items() { return items_; }
    int changes() const { return changes_; }
    void trigger(int i = 0) { ++changes_; if (change_) change_(*this, i); }
private:
    std::vector<Reaction> items_;
    int changes_;
    Change change_;
};

/* Keymap: an on-screen keyboard showing bound shortcuts by category. */
class Keymap : public Widget {
public:
    typedef std::function<void(Keymap&, Key)> Click;

    Keymap(std::vector<KeymapBinding> bindings, KeymapOptions opts = KeymapOptions())
        : bindings_(std::move(bindings)), options_(std::move(opts)), clicks_(0), conflicts_(0) {}

    void paint(Frame& f) override {
        for (std::size_t i = 0; i < bindings_.size(); ++i) bindings_[i].sync();
        std::vector<cui_keymap_binding> native;
        native.reserve(bindings_.size());
        for (std::size_t i = 0; i < bindings_.size(); ++i) native.push_back(bindings_[i].native());
        KeymapResult r = f.keymap(id_.c_str(), native.empty() ? nullptr : &native[0],
                                  static_cast<int>(native.size()), options_);
        conflicts_ = r.conflicts();
        if (r.clicked() != Key::None) {
            ++clicks_;
            if (click_) click_(*this, r.clicked());
        }
    }
    Keymap& onClick(Click c) { click_ = std::move(c); return *this; }
    KeymapOptions& options() { return options_; }
    int clicks() const { return clicks_; }
    int conflicts() const { return conflicts_; }
    void trigger(Key k = Key::None) { ++clicks_; if (click_) click_(*this, k); }
private:
    std::vector<KeymapBinding> bindings_;
    KeymapOptions options_;
    Click click_;
    int clicks_, conflicts_;
};

/* --------------------------------------------------------------------- */
/* Capture & custom drawing                                               */
/* --------------------------------------------------------------------- */

/* A rectangle you paint yourself. Register onPaint([](Frame&, const Rect&){
 * ... draw calls ... }); the callback runs after layout with the final rect.
 * The CanvasResult from the last paint is kept for hit testing. */
class Canvas : public Widget {
public:
    typedef std::function<void(Canvas&, Frame&, const Rect&)> Paint;

    explicit Canvas(Size w = Size::fill(), Size h = Size::px(160))
        : w_(w), h_(h), result_() {}

    void paint(Frame& f) override {
        /* Bridge the C++ callback (which also passes this widget) into the
         * CanvasPainter stored as a member - CUI copies only the pointer, so
         * the std::function must stay alive across the deferred paint. */
        painter_ = [this](Frame& fr, const Rect& r) {
            if (paint_) paint_(*this, fr, r);
        };
        result_ = f.canvas(id_.c_str(), w_, h_, painter_);
    }
    Canvas& onPaint(Paint cb) { paint_ = std::move(cb); return *this; }
    Canvas& size(Size w, Size h) { w_ = w; h_ = h; return *this; }

    const CanvasResult& result() const { return result_; }
    bool hovered() const { return result_.hovered(); }
    bool pressed() const { return result_.pressed(); }
    bool clicked() const { return result_.clicked(); }
    Vec2 mouse() const { return result_.mouse(); }
    Rect rect() const { return result_.rect(); }
private:
    Size w_, h_;
    CanvasResult result_;
    Paint paint_;
    CanvasPainter painter_;
};

/* Dot-matrix display: a 5x7 dot-font text, for clocks and status lines. */
class DotDisplay : public Widget {
public:
    DotDisplay(std::string text, DotDisplayOptions opts = DotDisplayOptions())
        : text_(std::move(text)), options_(std::move(opts)) {}
    void paint(Frame& f) override { f.dotDisplay(text_.c_str(), options_); }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
    DotDisplayOptions& options() { return options_; }
private:
    std::string text_;
    DotDisplayOptions options_;
};

/* --------------------------------------------------------------------- */
/* Node editor - graph canvas, cards, pins and wires                      */
/* --------------------------------------------------------------------- */

/* A pin row on a Node. `pinId` must be unique inside the editor; `type`
 * (in PinOptions) restricts which pins it can connect to. */
class NodePin : public Widget {
public:
    typedef std::function<void(NodePin&, bool)> LinkChange;

    NodePin(int pinId, std::string label, PinDirection direction,
            PinOptions opts = PinOptions())
        : pinId_(pinId), label_(std::move(label)), direction_(direction),
          options_(std::move(opts)), linked_(false), changes_(0) {}

    void paint(Frame& f) override {
        /* CUI stores the label pointer in per-frame state for deferred
         * painting - label_ is a member, so it stays alive long enough. */
        bool linked = direction_ == PinDirection::Input
            ? f.nodeInput(pinId_, label_.c_str(), options_)
            : f.nodeOutput(pinId_, label_.c_str(), options_);
        if (linked != linked_) {
            linked_ = linked;
            ++changes_;
            if (onLinkChange_) onLinkChange_(*this, linked_);
        }
    }

    NodePin& onLinkChange(LinkChange cb) { onLinkChange_ = std::move(cb); return *this; }
    PinOptions& options() { return options_; }
    int pinId() const                 { return pinId_; }
    const std::string& label() const  { return label_; }
    PinDirection direction() const    { return direction_; }
    bool linked() const               { return linked_; }
    int changes() const               { return changes_; }
    void setLabel(std::string v)      { label_ = std::move(v); }
    void trigger(bool linked = true) {
        linked_ = linked; ++changes_;
        if (onLinkChange_) onLinkChange_(*this, linked_);
    }

private:
    int pinId_;
    std::string label_;
    PinDirection direction_;
    PinOptions options_;
    bool linked_;
    int changes_;
    LinkChange onLinkChange_;
};

/* A row inside a Node for ordinary widgets (sliders, color chips, ...).
 * Everything added here is laid out at 100% and scaled by the editor zoom. */
class NodeContent : public Container {
public:
    void paint(Frame& f) override {
        NodeContentScope scope(f.native());
        paintChildren(f);
    }
};

/* A draggable card. Add NodePin / NodeContent children to it. Positions are
 * owned here and written back by CUI while the card is dragged. */
class Node : public Container {
public:
    typedef std::function<void(Node&, bool)> SelectChange;

    Node(int nodeId, std::string title, float x = 0.0f, float y = 0.0f,
         NodeOptions opts = NodeOptions())
        : nodeId_(nodeId), title_(std::move(title)), x_(x), y_(y),
          options_(std::move(opts)), selected_(false), selectionChanges_(0) {}

    void paint(Frame& f) override {
        NodeScope scope(f.native(), nodeId_, &x_, &y_, title_.c_str(), options_);
        if (scope.selected() != selected_) {
            selected_ = scope.selected();
            ++selectionChanges_;
            if (onSelectChange_) onSelectChange_(*this, selected_);
        }
        paintChildren(f);
    }

    Node& onSelectChange(SelectChange cb) { onSelectChange_ = std::move(cb); return *this; }
    NodeOptions& options() { return options_; }

    int nodeId() const                { return nodeId_; }
    const std::string& title() const  { return title_; }
    float x() const                   { return x_; }
    float y() const                   { return y_; }
    Vec2 position() const             { return Vec2(x_, y_); }
    bool selected() const             { return selected_; }
    int selectionChanges() const      { return selectionChanges_; }

    void setTitle(std::string v)      { title_ = std::move(v); }
    void setPosition(float x, float y) { x_ = x; y_ = y; }
    void trigger(bool selected = true) {
        selected_ = selected; ++selectionChanges_;
        if (onSelectChange_) onSelectChange_(*this, selected_);
    }

    /* Pin ids of direct NodePin children, used when removing wires for a
     * deleted node. */
    std::vector<int> pinIds() const {
        std::vector<int> out;
        for (std::size_t i = 0; i < children_.size(); ++i) {
            const NodePin* p = dynamic_cast<const NodePin*>(children_[i].get());
            if (p) out.push_back(p->pinId());
        }
        return out;
    }

private:
    int nodeId_;
    std::string title_;
    float x_, y_;
    NodeOptions options_;
    bool selected_;
    int selectionChanges_;
    SelectChange onSelectChange_;
};

/* The canvas itself. Owns its view state, wires and interaction callbacks.
 * Add Node children for the cards; created/removed/deleted events reported
 * by CUI are applied to this retained graph unless auto handling is off. */
class NodeEditor : public Container {
public:
    typedef std::function<void(NodeEditor&, int linkId, int fromPin, int toPin)> LinkCreated;
    typedef std::function<void(NodeEditor&, int linkId)> LinkRemoved;
    typedef std::function<void(NodeEditor&, int nodeId)> NodeDeleted;

    explicit NodeEditor(std::string id = std::string(),
                        NodeEditorOptions opts = NodeEditorOptions())
        : options_(std::move(opts)), view_(), nextLinkId_(1), selectedLink_(-1),
          selectionChanges_(0), created_(0), removed_(0), deleted_(0),
          autoAddLinks_(true), autoRemoveLinks_(true), autoRemoveDeletedNodes_(true) {
        if (!id.empty()) id_ = (id[0] == '#') ? id : "###" + id;
    }

    void paint(Frame& f) override {
        NodeEditorScope scope(f.native(), id_.c_str(), view_, options_);
        if (!scope.open()) return;   // nested editors are inert in CUI

        paintChildren(f);

        int selected = -1;
        for (std::size_t i = 0; i < links_.size(); ++i) {
            if (f.nodeLink(links_[i].id(), links_[i].from(), links_[i].to()))
                selected = links_[i].id();
        }
        if (selected != selectedLink_) {
            selectedLink_ = selected;
            ++selectionChanges_;
        }

        int from = 0, to = 0, linkId = 0, nodeId = 0;
        while (f.nodeLinkCreated(from, to)) {
            ++created_;
            int id = autoAddLinks_ ? addLink(from, to) : -1;
            if (onLinkCreated_) onLinkCreated_(*this, id, from, to);
        }
        while (f.nodeLinkRemoved(linkId)) {
            ++removed_;
            if (autoRemoveLinks_) removeLink(linkId);
            if (onLinkRemoved_) onLinkRemoved_(*this, linkId);
        }
        while (f.nodeDeleted(nodeId)) {
            ++deleted_;
            if (autoRemoveDeletedNodes_) removeNode(nodeId);
            if (onNodeDeleted_) onNodeDeleted_(*this, nodeId);
        }
    }

    NodeEditor& onLinkCreated(LinkCreated cb) { onLinkCreated_ = std::move(cb); return *this; }
    NodeEditor& onLinkRemoved(LinkRemoved cb) { onLinkRemoved_ = std::move(cb); return *this; }
    NodeEditor& onNodeDeleted(NodeDeleted cb) { onNodeDeleted_ = std::move(cb); return *this; }

    NodeView& view()                       { return view_; }
    const NodeView& view() const           { return view_; }
    NodeEditorOptions& options()           { return options_; }
    const std::vector<NodeLink>& links() const { return links_; }

    /* Wires get a positive, monotonically increasing id when auto-added. */
    int addLink(int fromPin, int toPin) {
        int id = nextLinkId_++;
        links_.push_back(NodeLink(id, fromPin, toPin));
        return id;
    }
    bool removeLink(int linkId) {
        for (std::size_t i = 0; i < links_.size(); ++i) {
            if (links_[i].id() == linkId) {
                links_.erase(links_.begin() + static_cast<std::ptrdiff_t>(i));
                if (selectedLink_ == linkId) { selectedLink_ = -1; ++selectionChanges_; }
                return true;
            }
        }
        return false;
    }
    void clearLinks() { links_.clear(); }

    Node* findNode(int nodeId) {
        for (std::size_t i = 0; i < children_.size(); ++i) {
            Node* n = dynamic_cast<Node*>(children_[i].get());
            if (n && n->nodeId() == nodeId) return n;
        }
        return nullptr;
    }
    /* Remove a card and every wire attached to its pins. */
    bool removeNode(int nodeId) {
        for (std::size_t i = 0; i < children_.size(); ++i) {
            Node* n = dynamic_cast<Node*>(children_[i].get());
            if (!n || n->nodeId() != nodeId) continue;
            std::vector<int> pins = n->pinIds();
            for (std::size_t k = links_.size(); k-- > 0;) {
                bool attached = false;
                for (std::size_t p = 0; p < pins.size(); ++p) {
                    if (links_[k].from() == pins[p] || links_[k].to() == pins[p]) {
                        attached = true; break;
                    }
                }
                if (attached) {
                    int id = links_[k].id();
                    links_.erase(links_.begin() + static_cast<std::ptrdiff_t>(k));
                    if (selectedLink_ == id) { selectedLink_ = -1; ++selectionChanges_; }
                }
            }
            children_.erase(children_.begin() + static_cast<std::ptrdiff_t>(i));
            return true;
        }
        return false;
    }

    /* Automatic reactions to CUI events (both default true). */
    void setAutoAddLinks(bool v)         { autoAddLinks_ = v; }
    void setAutoRemoveDeletedNodes(bool v) { autoRemoveDeletedNodes_ = v; }
    void setAutoRemoveLinks(bool v)      { autoRemoveLinks_ = v; }

    int linkCreatedCount() const     { return created_; }
    int linkRemovedCount() const     { return removed_; }
    int nodeDeletedCount() const     { return deleted_; }
    int selectedLink() const         { return selectedLink_; }
    int linkSelectionChanges() const { return selectionChanges_; }

    /* Programmatic equivalents, useful for tests and for wiring buttons. */
    void triggerLinkCreated(int fromPin, int toPin) {
        ++created_;
        int id = autoAddLinks_ ? addLink(fromPin, toPin) : -1;
        if (onLinkCreated_) onLinkCreated_(*this, id, fromPin, toPin);
    }
    void triggerLinkRemoved(int linkId) {
        ++removed_;
        if (autoRemoveLinks_) removeLink(linkId);
        if (onLinkRemoved_) onLinkRemoved_(*this, linkId);
    }
    void triggerNodeDeleted(int nodeId) {
        ++deleted_;
        if (autoRemoveDeletedNodes_) removeNode(nodeId);
        if (onNodeDeleted_) onNodeDeleted_(*this, nodeId);
    }

private:
    NodeEditorOptions options_;
    NodeView view_;
    std::vector<NodeLink> links_;
    int nextLinkId_, selectedLink_, selectionChanges_;
    int created_, removed_, deleted_;
    bool autoAddLinks_, autoRemoveLinks_, autoRemoveDeletedNodes_;
    LinkCreated onLinkCreated_;
    LinkRemoved onLinkRemoved_;
    NodeDeleted onNodeDeleted_;
};

/* --------------------------------------------------------------------- */
/* Motion and text effects                                                */
/* --------------------------------------------------------------------- */

/* Text with a moving highlight, e.g. for "Thinking..." states. */
class ShimmerText : public Widget {
public:
    ShimmerText(std::string text, TextFxOptions opts = TextFxOptions())
        : text_(std::move(text)), options_(std::move(opts)) {}
    void paint(Frame& f) override { f.shimmerText(text_.c_str(), options_); }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
    TextFxOptions& options() { return options_; }
private:
    std::string text_;
    TextFxOptions options_;
};

/* Types text out; streamed text (a growing prefix) continues from where it
 * was, other changes restart. onComplete fires once per completed run. */
class Typewriter : public Widget {
public:
    typedef std::function<void(Typewriter&)> Complete;

    Typewriter(std::string text, TextFxOptions opts = TextFxOptions())
        : text_(std::move(text)), options_(std::move(opts)),
          complete_(false), completions_(0) {}

    void paint(Frame& f) override {
        bool done = f.typewriter(id_.c_str(), text_.c_str(), options_);
        if (done && !complete_) {
            complete_ = true;
            ++completions_;
            if (onComplete_) onComplete_(*this);
        } else if (!done) {
            complete_ = false;
        }
    }

    Typewriter& onComplete(Complete cb) { onComplete_ = std::move(cb); return *this; }
    TextFxOptions& options() { return options_; }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
    bool complete() const   { return complete_; }
    int completions() const { return completions_; }
    void trigger() {
        complete_ = true; ++completions_;
        if (onComplete_) onComplete_(*this);
    }
private:
    std::string text_;
    TextFxOptions options_;
    bool complete_;
    int completions_;
    Complete onComplete_;
};

/* Words fade and rise one after another whenever the text changes. */
class TextReveal : public Widget {
public:
    TextReveal(std::string text, TextFxOptions opts = TextFxOptions())
        : text_(std::move(text)), options_(std::move(opts)) {}
    void paint(Frame& f) override { f.textReveal(id_.c_str(), text_.c_str(), options_); }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
    TextFxOptions& options() { return options_; }
private:
    std::string text_;
    TextFxOptions options_;
};

/* One word at a time; the pointer array is kept as a member because CUI
 * stores it in deferred paint data (same lifetime rule as WheelPicker). */
class WordRotate : public Widget {
public:
    WordRotate(std::vector<std::string> words, float interval = 2.4f,
               TextFxOptions opts = TextFxOptions())
        : words_(std::move(words)), interval_(interval), options_(std::move(opts)) {}
    void paint(Frame& f) override {
        ptrs_ = detail::cStringArray(words_);
        f.wordRotate(id_.c_str(), ptrs_.empty() ? nullptr : &ptrs_[0],
                     static_cast<int>(words_.size()), interval_, options_);
    }
    void setWords(std::vector<std::string> v) { words_ = std::move(v); }
    const std::vector<std::string>& words() const { return words_; }
    WordRotate& interval(float v) { interval_ = v; return *this; }
    float interval() const { return interval_; }
    TextFxOptions& options() { return options_; }
private:
    std::vector<std::string> words_;
    std::vector<const char*> ptrs_;
    float interval_;
    TextFxOptions options_;
};

/* A figure whose changed digits roll up or down into place. */
class NumberRoll : public Widget {
public:
    NumberRoll(std::string text, TextFxOptions opts = TextFxOptions())
        : text_(std::move(text)), options_(std::move(opts)) {}
    void paint(Frame& f) override { f.numberRoll(id_.c_str(), text_.c_str(), options_); }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
    TextFxOptions& options() { return options_; }
private:
    std::string text_;
    TextFxOptions options_;
};

/* Text painted with a gradient; the gradient can drift along the text. */
class GradientText : public Widget {
public:
    GradientText(std::string text, GradientTextOptions opts = GradientTextOptions())
        : text_(std::move(text)), options_(std::move(opts)) {}
    void paint(Frame& f) override { f.gradientText(text_.c_str(), options_); }
    void setText(std::string v) { text_ = std::move(v); }
    const std::string& text() const { return text_; }
    GradientTextOptions& options() { return options_; }
private:
    std::string text_;
    GradientTextOptions options_;
};

/* A small animated loading indicator. */
class Loader : public Widget {
public:
    explicit Loader(LoaderOptions opts = LoaderOptions())
        : options_(std::move(opts)) {}
    void paint(Frame& f) override { f.loader(options_); }
    LoaderOptions& options() { return options_; }
private:
    LoaderOptions options_;
};

/* A retained animated float: setTarget() and CUI eases value towards it,
 * requesting frames while it moves. A positive duration uses the spring. */
class AnimatedValue : public Widget {
public:
    explicit AnimatedValue(float initial = 0.0f, float duration = 0.0f, float bounce = 0.0f)
        : value_(initial), target_(initial), duration_(duration), bounce_(bounce) {}
    void paint(Frame& f) override {
        value_ = duration_ > 0.0f
            ? f.animateSpring(id_.c_str(), target_, duration_, bounce_)
            : f.animate(id_.c_str(), target_);
    }
    void setTarget(float v)  { target_ = v; }
    void setValue(float v)   { value_ = v; target_ = v; }
    float value() const      { return value_; }
    float target() const     { return target_; }
    AnimatedValue& spring(float duration, float bounce) {
        duration_ = duration; bounce_ = bounce; return *this;
    }
private:
    float value_, target_, duration_, bounce_;
};

/* --------------------------------------------------------------------- */
/* Media / playback widgets                                                */
/* --------------------------------------------------------------------- */

/* A label + fraction bar with auto tone (warning above 75%, danger above
 * 90%). Read-only display. */
class Meter : public Widget {
public:
    Meter(std::string label, float used, float total, std::string unit = std::string())
        : label_(std::move(label)), unit_(std::move(unit)), used_(used), total_(total) {}
    void paint(Frame& f) override { f.meter(key(label_).c_str(), used_, total_, unit_.c_str()); }
    void set(float used, float total) { used_ = used; total_ = total; }
    float used() const  { return used_; }
    float total() const { return total_; }
private:
    std::string label_, unit_;
    float used_, total_;
};

/* Audio waveform with a seekable playhead. `progress` is owned here and is
 * kept in sync with CUI's writes; `onSeek` fires when the user drags. */
class Waveform : public Widget {
public:
    typedef std::function<void(Waveform&, float)> Seek;
    Waveform(std::vector<float> peaks, float progress = 0.0f,
             WaveformOptions opts = WaveformOptions())
        : peaks_(std::move(peaks)), progress_(progress), options_(std::move(opts)) {}
    void paint(Frame& f) override {
        if (f.waveform(id_.c_str(), peaks_.empty() ? nullptr : &peaks_[0],
                       static_cast<int>(peaks_.size()), progress_, options_) && seek_)
            seek_(*this, progress_);
    }
    Waveform& onSeek(Seek c) { seek_ = std::move(c); return *this; }
    /* Programmatically fire the seek callback (for tests / automation). */
    void trigger(float p = -1.0f) {
        if (p >= 0.0f) progress_ = p;
        if (seek_) seek_(*this, progress_);
    }
    void setPeaks(std::vector<float> v) { peaks_ = std::move(v); }
    void setProgress(float v) { progress_ = v; }
    float progress() const { return progress_; }
    WaveformOptions& options() { return options_; }
private:
    std::vector<float> peaks_;
    float progress_;
    WaveformOptions options_;
    Seek seek_;
};

/* Now-playing card. Owns track state (title / artist / position / playing)
 * so CUI can write back seek and toggle results. `onAction` receives the
 * PlayerAction bitmask. */
class NowPlaying : public Widget {
public:
    typedef std::function<void(NowPlaying&, int)> Action;
    explicit NowPlaying(NowPlayingState state = NowPlayingState(),
                        NowPlayingOptions opts = NowPlayingOptions())
        : state_(std::move(state)), options_(std::move(opts)) {}
    void paint(Frame& f) override {
        int flags = f.nowPlaying(id_.c_str(), state_, options_);
        if (flags && action_) action_(*this, flags);
    }
    NowPlaying& onAction(Action c) { action_ = std::move(c); return *this; }
    /* Fire the action callback with a chosen bitmask (tests / automation). */
    void trigger(int flags = static_cast<int>(PlayerAction::Toggle)) {
        if (action_) action_(*this, flags);
    }
    NowPlayingState& state() { return state_; }
    const NowPlayingState& state() const { return state_; }
    NowPlayingOptions& options() { return options_; }
private:
    NowPlayingState state_;
    NowPlayingOptions options_;
    Action action_;
};

/* Stereo/multichannel audio level meter with peak hold and a clickable clip
 * light. `onClipCleared` fires when the user resets the clip indicator. */
class LevelMeter : public Widget {
public:
    typedef std::function<void(LevelMeter&)> ClipCleared;
    explicit LevelMeter(std::vector<float> levels = std::vector<float>(2, 0.0f),
                        LevelMeterOptions opts = LevelMeterOptions())
        : levels_(std::move(levels)), options_(std::move(opts)) {}
    void paint(Frame& f) override {
        /* CUI clamps channels to 1..8 internally; do the same for the pointer. */
        int channels = static_cast<int>(levels_.size());
        if (channels < 1) channels = 1;
        if (channels > 8) channels = 8;
        if (f.levelMeter(id_.c_str(), levels_.empty() ? nullptr : &levels_[0],
                         channels, options_) && clipCleared_)
            clipCleared_(*this);
    }
    LevelMeter& onClipCleared(ClipCleared c) { clipCleared_ = std::move(c); return *this; }
    void trigger() { if (clipCleared_) clipCleared_(*this); }
    void setLevels(std::vector<float> v) { levels_ = std::move(v); }
    const std::vector<float>& levels() const { return levels_; }
    LevelMeterOptions& options() { return options_; }
private:
    std::vector<float> levels_;
    LevelMeterOptions options_;
    ClipCleared clipCleared_;
};

/* Scrub field: drag sideways to change the value, click to type a number.
 * The value is owned here; `onChange` fires whenever CUI writes it. */
class Scrub : public Widget {
public:
    typedef std::function<void(Scrub&, float)> Change;
    Scrub(std::string label, float initial, float min, float max,
          ScrubOptions opts = ScrubOptions())
        : label_(std::move(label)), value_(initial), min_(min), max_(max),
          options_(std::move(opts)) {}
    void paint(Frame& f) override {
        if (f.scrub(key(label_).c_str(), value_, min_, max_, options_) && change_)
            change_(*this, value_);
    }
    Scrub& onChange(Change c) { change_ = std::move(c); return *this; }
    void trigger(float v = -1.0f) {
        if (v != -1.0f) value_ = v;
        if (change_) change_(*this, value_);
    }
    void setValue(float v) { value_ = v; }
    float value() const { return value_; }
    ScrubOptions& options() { return options_; }
private:
    std::string label_;
    float value_, min_, max_;
    ScrubOptions options_;
    Change change_;
};

/* A large value with a small unit, optional detail line and tone. */
class Readout : public Widget {
public:
    Readout(std::string label, std::string value, ReadoutOptions opts = ReadoutOptions())
        : label_(std::move(label)), value_(std::move(value)), options_(std::move(opts)) {}
    void paint(Frame& f) override { f.readout(label_.c_str(), value_.c_str(), options_); }
    void setValue(std::string v) { value_ = std::move(v); }
    const std::string& value() const { return value_; }
    ReadoutOptions& options() { return options_; }
private:
    std::string label_, value_;
    ReadoutOptions options_;
};

/* Status page: one row per uptime service with a bar per day. `onHover`
 * reports the service / day under the pointer (-1 when none). */
class Uptime : public Widget {
public:
    typedef std::function<void(Uptime&, int, int)> Hover;
    explicit Uptime(std::vector<UptimeService> services = std::vector<UptimeService>(),
                    UptimeOptions opts = UptimeOptions())
        : services_(std::move(services)), options_(std::move(opts)) {}
    void paint(Frame& f) override {
        /* Stable native array: CUI stores the days pointer in deferred paint
         * data, so both the services and their float arrays live as members. */
        native_.clear();
        for (std::size_t i = 0; i < services_.size(); ++i)
            native_.push_back(services_[i].nativeRef());
        result_ = f.uptime(id_.c_str(), native_.empty() ? nullptr : &native_[0],
                           static_cast<int>(native_.size()), options_);
        if (hover_ && (result_.service() >= 0 || result_.day() >= 0))
            hover_(*this, result_.service(), result_.day());
    }
    Uptime& onHover(Hover c) { hover_ = std::move(c); return *this; }
    void trigger(int s, int d) { if (hover_) hover_(*this, s, d); }
    void setServices(std::vector<UptimeService> v) { services_ = std::move(v); }
    std::vector<UptimeService>& services() { return services_; }
    const UptimeResult& result() const { return result_; }
    UptimeOptions& options() { return options_; }
private:
    std::vector<UptimeService> services_;
    std::vector<cui_uptime_service> native_;
    UptimeOptions options_;
    UptimeResult result_;
    Hover hover_;
};

/* --------------------------------------------------------------------- */
/* Network / API client widgets                                            */
/* --------------------------------------------------------------------- */

/* Method selector + editable URL + Send/Cancel button. The URL buffer and
 * method are owned here so CUI can edit them across frames. `onRequest`
 * receives the RequestResult (send / cancel / changed). */
class RequestBar : public Widget {
public:
    typedef std::function<void(RequestBar&, const RequestResult&)> Request;
    explicit RequestBar(std::string url = std::string(), HttpMethod method = HttpMethod::Get,
                        std::size_t capacity = 512, RequestBarOptions opts = RequestBarOptions())
        : url_(capacity + 1, 0), capacity_(capacity), method_(static_cast<int>(method)),
          options_(std::move(opts)) {
        KvPair::copy(&url_[0], url_.size(), url);
    }
    void paint(Frame& f) override {
        RequestResult r = f.requestBar(id_.c_str(), method_, &url_[0], capacity_, options_);
        if (onRequest_ && (r.send() || r.cancel())) onRequest_(*this, r);
    }
    RequestBar& onRequest(Request c) { onRequest_ = std::move(c); return *this; }
    std::string url() const { return std::string(&url_[0]); }
    void setUrl(const std::string& v) { KvPair::copy(&url_[0], url_.size(), v); }
    HttpMethod method() const { return static_cast<HttpMethod>(method_); }
    void setMethod(HttpMethod v) { method_ = static_cast<int>(v); }
    RequestBarOptions& options() { return options_; }
    void trigger(bool send = true, bool cancel = false, bool changed = false) {
        if (onRequest_) onRequest_(*this, RequestResult::make(send, cancel, changed));
    }
private:
    std::vector<char> url_;
    std::size_t capacity_;
    int method_;
    RequestBarOptions options_;
    Request onRequest_;
};

/* A one-line response summary: status badge (+ reason), time and size.
 * Pass negative seconds / bytes to hide those segments. */
class ResponseStatus : public Widget {
public:
    ResponseStatus(int status = 0, double seconds = -1.0, double bytes = -1.0)
        : status_(status), seconds_(seconds), bytes_(bytes) {}
    void paint(Frame& f) override { f.responseStatus(status_, seconds_, bytes_); }
    void set(int status, double seconds, double bytes) {
        status_ = status; seconds_ = seconds; bytes_ = bytes;
    }
    int status() const     { return status_; }
    double seconds() const { return seconds_; }
    double bytes() const   { return bytes_; }
private:
    int status_;
    double seconds_, bytes_;
};

/* Rows of key = value pairs (HTTP headers / query params / env vars), edited
 * in place by CUI. The vector is sized to `capacity`; only the first `count()`
 * rows are active. `onChange` fires whenever a row is added / removed / edited. */
class KeyValueEditor : public Widget {
public:
    typedef std::function<void(KeyValueEditor&)> Change;
    explicit KeyValueEditor(std::vector<KvPair> pairs = std::vector<KvPair>(),
                            KvEditorOptions opts = KvEditorOptions())
        : count_(static_cast<int>(pairs.size())), options_(std::move(opts)) {
        pairs_.reserve(pairs.size() + 16);
        for (std::size_t i = 0; i < pairs.size(); ++i) pairs_.push_back(pairs[i]);
    }
    void paint(Frame& f) override {
        native_.clear();
        for (std::size_t i = 0; i < pairs_.size(); ++i)
            native_.push_back(pairs_[i].nativeRef());
        int before = count_;
        /* CUI needs spare capacity for its trailing empty row; keep at least
         * one slot beyond the active count. */
        if (static_cast<int>(pairs_.size()) <= count_) pairs_.push_back(KvPair());
        native_.clear();
        for (std::size_t i = 0; i < pairs_.size(); ++i)
            native_.push_back(pairs_[i].nativeRef());
        if (f.keyValueEditor(id_.c_str(), &native_[0], &count_,
                             static_cast<int>(pairs_.size()), options_) &&
            change_ && count_ != before)
            change_(*this);
        /* Refresh after CUI may have edited the buffers in place. */
        native_.clear();
    }
    KeyValueEditor& onChange(Change c) { change_ = std::move(c); return *this; }
    void trigger() { if (change_) change_(*this); }
    /* Active pairs (first count()). */
    std::vector<KvPair> pairs() const {
        return std::vector<KvPair>(pairs_.begin(),
                                   pairs_.begin() + (count_ > 0 ? count_ : 0));
    }
    void setPairs(std::vector<KvPair> v) {
        pairs_.assign(v.begin(), v.end());
        count_ = static_cast<int>(pairs_.size());
    }
    int count() const { return count_; }
    KvEditorOptions& options() { return options_; }
private:
    std::vector<KvPair> pairs_;
    std::vector<cui_kv_pair> native_;
    int count_;
    KvEditorOptions options_;
    Change change_;
};

/* --------------------------------------------------------------------- */
/* Profiling widgets                                                       */
/* --------------------------------------------------------------------- */

/* Flame graph of nested spans. Spans / view / selected are owned here so
 * CUI can edit the view and selection across frames. */
class FlameGraph : public Widget {
public:
    typedef std::function<void(FlameGraph&, const FlameResult&)> Event;
    FlameGraph(std::vector<FlameSpan> spans = std::vector<FlameSpan>(),
               FlameOptions opts = FlameOptions())
        : spans_(std::move(spans)), view_(0.0, 1.0), selected_(-1),
          options_(std::move(opts)) { sync(); }
    void paint(Frame& f) override {
        sync();
        FlameResult r = f.flameGraph(id_.c_str(), native_.empty() ? nullptr : &native_[0],
                                     static_cast<int>(native_.size()), view_, selected_, options_);
        if (event_ && (r.selectionChanged() || r.viewChanged())) event_(*this, r);
    }
    FlameGraph& onEvent(Event c) { event_ = std::move(c); return *this; }
    void trigger() {
        if (event_) event_(*this, FlameResult::from(cui_flame_result()));
    }
    void setSpans(std::vector<FlameSpan> v) { spans_ = std::move(v); }
    std::vector<FlameSpan>& spans() { return spans_; }
    FlameView& view() { return view_; }
    int selected() const { return selected_; }
    void setSelected(int v) { selected_ = v; }
    FlameOptions& options() { return options_; }
private:
    void sync() {
        native_.clear();
        for (std::size_t i = 0; i < spans_.size(); ++i)
            native_.push_back(spans_[i].nativeRef());
    }
    std::vector<FlameSpan> spans_;
    std::vector<cui_flame_span> native_;
    FlameView view_;
    int selected_;
    FlameOptions options_;
    Event event_;
};

/* Trace viewer: lanes with nested spans and markers on one time ruler. */
class TraceViewWidget : public Widget {
public:
    typedef std::function<void(TraceViewWidget&, const TraceResult&)> Event;
    TraceViewWidget(std::vector<TraceTrack> tracks = std::vector<TraceTrack>(),
                    std::vector<TraceSpan> spans = std::vector<TraceSpan>(),
                    TraceOptions opts = TraceOptions())
        : tracks_(std::move(tracks)), spans_(std::move(spans)),
          view_(0.0, 1.0), selected_(-1), options_(std::move(opts)) { sync(); }
    void paint(Frame& f) override {
        sync();
        TraceResult r = f.traceView(id_.c_str(),
            ntracks_.empty() ? nullptr : &ntracks_[0], static_cast<int>(ntracks_.size()),
            nspans_.empty() ? nullptr : &nspans_[0], static_cast<int>(nspans_.size()),
            view_, selected_, options_);
        if (event_ && (r.selectionChanged() || r.viewChanged())) event_(*this, r);
    }
    TraceViewWidget& onEvent(Event c) { event_ = std::move(c); return *this; }
    void trigger() { if (event_) event_(*this, TraceResult::from(cui_trace_result())); }
    std::vector<TraceTrack>& tracks() { return tracks_; }
    std::vector<TraceSpan>& spans() { return spans_; }
    TraceView& view() { return view_; }
    int selected() const { return selected_; }
    TraceOptions& options() { return options_; }
private:
    void sync() {
        ntracks_.clear();
        for (std::size_t i = 0; i < tracks_.size(); ++i)
            ntracks_.push_back(tracks_[i].nativeRef());
        nspans_.clear();
        for (std::size_t i = 0; i < spans_.size(); ++i)
            nspans_.push_back(spans_[i].nativeRef());
    }
    std::vector<TraceTrack> tracks_;
    std::vector<TraceSpan> spans_;
    std::vector<cui_trace_track> ntracks_;
    std::vector<cui_trace_span> nspans_;
    TraceView view_;
    int selected_;
    TraceOptions options_;
    Event event_;
};

/* Exception / call-stack view with source snippets and a copy button. */
class StackTrace : public Widget {
public:
    typedef std::function<void(StackTrace&, int)> Click;
    StackTrace(std::vector<StackFrame> frames = std::vector<StackFrame>(),
               StackTraceOptions opts = StackTraceOptions())
        : frames_(std::move(frames)), options_(std::move(opts)) {}
    void paint(Frame& f) override {
        native_.clear();
        for (std::size_t i = 0; i < frames_.size(); ++i)
            native_.push_back(frames_[i].nativeRef());
        StackTraceResult r = f.stackTrace(id_.c_str(),
            native_.empty() ? nullptr : &native_[0], static_cast<int>(native_.size()), options_);
        if (click_ && r.clicked() >= 0) click_(*this, r.clicked());
    }
    StackTrace& onClick(Click c) { click_ = std::move(c); return *this; }
    void trigger(int frame) { if (click_) click_(*this, frame); }
    std::vector<StackFrame>& frames() { return frames_; }
    StackTraceOptions& options() { return options_; }
private:
    std::vector<StackFrame> frames_;
    std::vector<cui_stack_frame> native_;
    StackTraceOptions options_;
    Click click_;
};

/* Network waterfall. Selection is owned here and passed to CUI via options. */
class Waterfall : public Widget {
public:
    typedef std::function<void(Waterfall&, const WaterfallResult&)> Event;
    Waterfall(std::vector<NetRequest> requests = std::vector<NetRequest>(),
              WaterfallOptions opts = WaterfallOptions())
        : requests_(std::move(requests)), selected_(-1), options_(std::move(opts)) {
        options_.selection(&selected_);
    }
    void paint(Frame& f) override {
        native_.clear();
        for (std::size_t i = 0; i < requests_.size(); ++i)
            native_.push_back(requests_[i].nativeRef());
        WaterfallResult r = f.waterfall(id_.c_str(),
            native_.empty() ? nullptr : &native_[0], static_cast<int>(native_.size()), options_);
        if (event_ && (r.clicked() >= 0 || r.activated() >= 0)) event_(*this, r);
    }
    Waterfall& onEvent(Event c) { event_ = std::move(c); return *this; }
    void trigger(int clicked, int activated) {
        if (event_) event_(*this, WaterfallResult::make(clicked, activated, -1));
    }
    std::vector<NetRequest>& requests() { return requests_; }
    int selected() const { return selected_; }
    WaterfallOptions& options() { return options_; }
private:
    std::vector<NetRequest> requests_;
    std::vector<cui_net_request> native_;
    int selected_;
    WaterfallOptions options_;
    Event event_;
};

/* Editable event timeline: events snap to a step and can be moved / added /
 * removed. Times and count are owned here so CUI can edit them. */
class EventTrack : public Widget {
public:
    typedef std::function<void(EventTrack&, const EventTrackResult&)> Event;
    EventTrack(std::vector<double> times = std::vector<double>(), double min = 0.0,
               double max = 24.0, EventTrackOptions opts = EventTrackOptions())
        : times_(std::move(times)), min_(min), max_(max),
          capacity_(static_cast<int>(this->times_.size()) + 16),
          count_(static_cast<int>(this->times_.size())), options_(std::move(opts)) {
        times_.resize(static_cast<std::size_t>(capacity_), 0.0);
        options_.selection(&selected_);
    }
    void paint(Frame& f) override {
        EventTrackResult r = f.eventTrack(id_.c_str(), &times_[0], count_, capacity_,
                                          min_, max_, options_);
        if (event_ && r.changed()) event_(*this, r);
    }
    EventTrack& onEvent(Event c) { event_ = std::move(c); return *this; }
    void trigger() { if (event_) event_(*this, EventTrackResult::from(cui_event_track_result())); }
    std::vector<double>& times() { return times_; }
    int count() const { return count_; }
    int selected() const { return selected_; }
    EventTrackOptions& options() { return options_; }
private:
    std::vector<double> times_;
    double min_, max_;
    int capacity_, count_, selected_ = -1;
    EventTrackOptions options_;
    Event event_;
};

/* Time histogram: stacked counts over buckets, with a draggable time range. */
class TimeHistogram : public Widget {
public:
    typedef std::function<void(TimeHistogram&, const TimeHistogramResult&)> Event;
    TimeHistogram(double start, double bucketSeconds, int buckets,
                  std::vector<HistogramSeries> series = std::vector<HistogramSeries>(),
                  TimeHistogramOptions opts = TimeHistogramOptions())
        : start_(start), bucket_(bucketSeconds), selStart_(0.0), selEnd_(0.0),
          buckets_(buckets), series_(std::move(series)), options_(std::move(opts)) {}
    void paint(Frame& f) override {
        native_.clear();
        for (std::size_t i = 0; i < series_.size(); ++i)
            native_.push_back(series_[i].nativeRef());
        TimeHistogramResult r = f.timeHistogram(id_.c_str(), start_, bucket_, buckets_,
            native_.empty() ? nullptr : &native_[0], static_cast<int>(native_.size()),
            selStart_, selEnd_, options_);
        if (event_ && r.selectionChanged()) event_(*this, r);
    }
    TimeHistogram& onEvent(Event c) { event_ = std::move(c); return *this; }
    void trigger() { if (event_) event_(*this, TimeHistogramResult::from(cui_time_histogram_result())); }
    std::vector<HistogramSeries>& series() { return series_; }
    double selectionStart() const { return selStart_; }
    double selectionEnd() const { return selEnd_; }
    TimeHistogramOptions& options() { return options_; }
private:
    double start_, bucket_, selStart_, selEnd_;
    int buckets_;
    std::vector<HistogramSeries> series_;
    std::vector<cui_histogram_series> native_;
    TimeHistogramOptions options_;
    Event event_;
};

/* --------------------------------------------------------------------- */
/* Code review / version control widgets                                  */
/* --------------------------------------------------------------------- */

/* A KPI card with optional delta and sparkline. */
class MetricCard : public Widget {
public:
    MetricCard(std::string label, std::string value, MetricOptions opts = MetricOptions())
        : label_(std::move(label)), value_(std::move(value)), options_(std::move(opts)) {}
    void paint(Frame& f) override { f.metric(label_.c_str(), value_.c_str(), options_); }
    void setLabel(std::string v) { label_ = std::move(v); }
    void setValue(std::string v) { value_ = std::move(v); }
    const std::string& label() const { return label_; }
    const std::string& value() const { return value_; }
    MetricOptions& options() { return options_; }
private:
    std::string label_, value_;
    MetricOptions options_;
};

/* Diagnostics grouped by file, with severity filters and a text filter. */
class ProblemsPanel : public Widget {
public:
    typedef std::function<void(ProblemsPanel&, const ProblemsResult&)> Event;
    ProblemsPanel(std::vector<Diagnostic> diags = std::vector<Diagnostic>(),
                  ProblemsOptions opts = ProblemsOptions())
        : diags_(std::move(diags)), selected_(-1), options_(std::move(opts)) { sync(); }
    void paint(Frame& f) override {
        sync();
        ProblemsResult r = f.problems(id_.c_str(),
            native_.empty() ? nullptr : &native_[0], static_cast<int>(native_.size()), options_);
        selected_ = r.selected();
        if (event_ && r.activated() >= 0) event_(*this, r);
    }
    ProblemsPanel& onActivated(Event c) { event_ = std::move(c); return *this; }
    void trigger() {
        if (event_) event_(*this, ProblemsResult::make(selected_, -1, static_cast<int>(diags_.size())));
    }
    std::vector<Diagnostic>& diagnostics() { return diags_; }
    void setDiagnostics(std::vector<Diagnostic> v) { diags_ = std::move(v); }
    int selected() const { return selected_; }
    ProblemsOptions& options() { return options_; }
private:
    void sync() {
        native_.clear();
        for (std::size_t i = 0; i < diags_.size(); ++i)
            native_.push_back(diags_[i].nativeRef());
    }
    std::vector<Diagnostic> diags_;
    std::vector<cui_diagnostic> native_;
    int selected_;
    ProblemsOptions options_;
    Event event_;
};

/* Branch lanes with commit rows; selection is owned by this widget. */
class CommitGraph : public Widget {
public:
    typedef std::function<void(CommitGraph&, const CommitGraphResult&)> Event;
    CommitGraph(std::vector<Commit> commits = std::vector<Commit>(),
                CommitGraphOptions opts = CommitGraphOptions())
        : commits_(std::move(commits)), selected_(-1), options_(std::move(opts)) {
        options_.selected(&selected_);
        sync();
    }
    void paint(Frame& f) override {
        sync();
        CommitGraphResult r = f.commitGraph(id_.c_str(),
            native_.empty() ? nullptr : &native_[0], static_cast<int>(native_.size()), options_);
        if (event_ && (r.clicked() >= 0 || r.activated() >= 0)) event_(*this, r);
    }
    CommitGraph& onEvent(Event c) { event_ = std::move(c); return *this; }
    void trigger() {
        if (event_) event_(*this, CommitGraphResult::make(-1, selected_, selected_));
    }
    std::vector<Commit>& commits() { return commits_; }
    void setCommits(std::vector<Commit> v) { commits_ = std::move(v); }
    int selected() const { return selected_; }
    void setSelected(int v) { selected_ = v; }
    CommitGraphOptions& options() { return options_; }
private:
    void sync() {
        native_.clear();
        for (std::size_t i = 0; i < commits_.size(); ++i)
            native_.push_back(commits_[i].nativeRef());
    }
    std::vector<Commit> commits_;
    std::vector<cui_commit> native_;
    int selected_;
    CommitGraphOptions options_;
    Event event_;
};

/* Coverage tree with per-file line / branch / function percentages. */
class CoveragePanel : public Widget {
public:
    typedef std::function<void(CoveragePanel&, const CoverageResult&)> Event;
    CoveragePanel(std::vector<CoverageFile> files = std::vector<CoverageFile>(),
                  CoverageOptions opts = CoverageOptions())
        : files_(std::move(files)), lines_(0.0f), options_(std::move(opts)) { sync(); }
    void paint(Frame& f) override {
        sync();
        CoverageResult r = f.coverage(id_.c_str(),
            native_.empty() ? nullptr : &native_[0], static_cast<int>(native_.size()), options_);
        lines_ = r.lines();
        if (event_ && r.activated() >= 0) event_(*this, r);
    }
    CoveragePanel& onActivated(Event c) { event_ = std::move(c); return *this; }
    void trigger() {
        if (event_) event_(*this, CoverageResult::make(-1, lines_));
    }
    std::vector<CoverageFile>& files() { return files_; }
    void setFiles(std::vector<CoverageFile> v) { files_ = std::move(v); }
    float lines() const { return lines_; }
    CoverageOptions& options() { return options_; }
private:
    void sync() {
        native_.clear();
        for (std::size_t i = 0; i < files_.size(); ++i)
            native_.push_back(files_[i].nativeRef());
    }
    std::vector<CoverageFile> files_;
    std::vector<cui_coverage_file> native_;
    float lines_;
    CoverageOptions options_;
    Event event_;
};

/* Source lines with a per-line commit gutter. */
class BlameView : public Widget {
public:
    typedef std::function<void(BlameView&, const BlameResult&)> Event;
    BlameView(std::vector<std::string> lines = std::vector<std::string>(),
              std::vector<int> lineCommit = std::vector<int>(),
              std::vector<BlameCommit> commits = std::vector<BlameCommit>(),
              BlameOptions opts = BlameOptions())
        : lines_(std::move(lines)), lineCommit_(std::move(lineCommit)),
          commits_(std::move(commits)), options_(std::move(opts)) { sync(); }
    void paint(Frame& f) override {
        sync();
        BlameResult r = f.blame(id_.c_str(),
            linePtrs_.empty() ? nullptr : &linePtrs_[0],
            lineCommit_.empty() ? nullptr : &lineCommit_[0],
            static_cast<int>(lineCommit_.size()),
            native_.empty() ? nullptr : &native_[0], static_cast<int>(native_.size()), options_);
        if (event_ && (r.clicked() >= 0 || r.hovered() >= 0)) event_(*this, r);
    }
    BlameView& onEvent(Event c) { event_ = std::move(c); return *this; }
    void trigger() { if (event_) event_(*this, BlameResult::make(-1, -1)); }
    std::vector<std::string>& lines() { return lines_; }
    std::vector<int>& lineCommits() { return lineCommit_; }
    std::vector<BlameCommit>& commits() { return commits_; }
    void setLines(std::vector<std::string> v) { lines_ = std::move(v); }
    void setLineCommits(std::vector<int> v) { lineCommit_ = std::move(v); }
    void setCommits(std::vector<BlameCommit> v) { commits_ = std::move(v); }
    BlameOptions& options() { return options_; }
private:
    void sync() {
        linePtrs_.clear();
        for (std::size_t i = 0; i < lines_.size(); ++i)
            linePtrs_.push_back(lines_[i].c_str());
        native_.clear();
        for (std::size_t i = 0; i < commits_.size(); ++i)
            native_.push_back(commits_[i].nativeRef());
    }
    std::vector<std::string> lines_;
    std::vector<const char*> linePtrs_;
    std::vector<int> lineCommit_;
    std::vector<BlameCommit> commits_;
    std::vector<cui_blame_commit> native_;
    BlameOptions options_;
    Event event_;
};

/* --------------------------------------------------------------------- */
/* Query builder / regex tester widgets                                   */
/* --------------------------------------------------------------------- */

/* Nested filter groups and rules. CUI edits `nodes` and `count` in place, so
 * both are owned by the widget; the field pointer array is rebuilt per frame. */
class QueryBuilder : public Widget {
public:
    typedef std::function<void(QueryBuilder&, const QueryResult&)> Event;
    QueryBuilder(std::vector<QueryField> fields = std::vector<QueryField>(),
                 std::vector<QueryNode> nodes = std::vector<QueryNode>(),
                 QueryOptions opts = QueryOptions())
        : fields_(std::move(fields)), nodes_(std::move(nodes)), options_(std::move(opts)) {
        if (nodes_.empty()) nodes_.push_back(QueryNode::group(0));
        count_ = static_cast<int>(nodes_.size());
        sync();
    }
    void paint(Frame& f) override {
        sync();
        bool changed = f.queryBuilder(id_.c_str(),
            nfields_.empty() ? nullptr : &nfields_[0], static_cast<int>(nfields_.size()),
            &nodes_[0].nativeRef(), count_, static_cast<int>(nodes_.size()), options_);
        if (changed && event_) event_(*this, QueryResult::from(true));
    }
    QueryBuilder& onChange(Event c) { event_ = std::move(c); return *this; }
    void trigger() { if (event_) event_(*this, QueryResult::from(true)); }
    std::vector<QueryField>& fields() { return fields_; }
    std::vector<QueryNode>& nodes() { return nodes_; }
    int count() const { return count_; }
    void setCount(int v) { count_ = v; }
    QueryOptions& options() { return options_; }
private:
    void sync() {
        nfields_.clear();
        for (std::size_t i = 0; i < fields_.size(); ++i)
            nfields_.push_back(fields_[i].nativeRef());
    }
    std::vector<QueryField> fields_;
    std::vector<cui_query_field> nfields_;
    std::vector<QueryNode> nodes_;
    int count_;
    QueryOptions options_;
    Event event_;
};

/* Pattern + test text, both edited in place by CUI and kept in fixed buffers. */
class RegexTester : public Widget {
public:
    typedef std::function<void(RegexTester&, const RegexTesterResult&)> Event;
    RegexTester(std::string pattern = std::string(), std::string text = std::string(),
                RegexTesterOptions opts = RegexTesterOptions(),
                std::size_t patternCap = 512, std::size_t textCap = 4096)
        : patternCap_(patternCap ? patternCap : 1),
          textCap_(textCap ? textCap : 1),
          pattern_(patternCap_ ? patternCap_ : 1, '\0'),
          text_(textCap_ ? textCap_ : 1, '\0'),
          flags_(0), options_(std::move(opts)),
          lastValid_(false), lastMatches_(-1) {
        options_.flags(&flags_);
        setPattern(std::move(pattern));
        setText(std::move(text));
    }
    void paint(Frame& f) override {
        RegexTesterResult r = f.regexTester(id_.c_str(),
            &pattern_[0], patternCap_, &text_[0], textCap_, options_);
        result_ = r;
        if (event_ && (r.valid() != lastValid_ || r.matches() != lastMatches_))
            event_(*this, r);
        lastValid_ = r.valid(); lastMatches_ = r.matches();
    }
    RegexTester& onChange(Event c) { event_ = std::move(c); return *this; }
    void trigger() { if (event_) event_(*this, result_); }
    void setPattern(std::string v)   { copy(pattern_, std::move(v)); }
    void setText(std::string v)      { copy(text_, std::move(v)); }
    std::string pattern() const { return std::string(&pattern_[0]); }
    std::string text() const    { return std::string(&text_[0]); }
    int& flags() { return flags_; }
    void setFlags(int v) { flags_ = v; }
    const RegexTesterResult& result() const { return result_; }
    RegexTesterOptions& options() { return options_; }
private:
    static void copy(std::vector<char>& dst, std::string v) {
        std::size_t n = v.size() < dst.size() - 1 ? v.size() : dst.size() - 1;
        std::memcpy(&dst[0], v.data(), n);
        dst[n] = '\0';
    }
    std::size_t patternCap_, textCap_;
    std::vector<char> pattern_, text_;
    int flags_;
    RegexTesterOptions options_;
    RegexTesterResult result_;
    bool lastValid_;
    int lastMatches_;
    Event event_;
};

/* --------------------------------------------------------------------- */
/* Visual editor widgets                                                  */
/* --------------------------------------------------------------------- */

/* Curve editor with a preallocated key array CUI edits in place. */
class CurveEditor : public Widget {
public:
    typedef std::function<void(CurveEditor&, const CurveEditorResult&)> Event;
    explicit CurveEditor(std::vector<CurveKey> keys = std::vector<CurveKey>(),
                         CurveEditorOptions opts = CurveEditorOptions(),
                         int capacity = 0)
        : keys_(std::move(keys)), count_(static_cast<int>(keys_.size())),
          selected_(-1), options_(std::move(opts)) {
        if (capacity > static_cast<int>(keys_.size())) keys_.resize(static_cast<std::size_t>(capacity));
        options_.selected(&selected_);
    }
    void paint(Frame& f) override {
        CurveEditorResult r = f.curveEditor(id_.c_str(),
            keys_.empty() ? nullptr : &keys_[0].nativeRef(), count_,
            static_cast<int>(keys_.size()), options_);
        if (event_ && r.changed()) event_(*this, r);
    }
    CurveEditor& onChange(Event c) { event_ = std::move(c); return *this; }
    void trigger() { if (event_) event_(*this, CurveEditorResult::from(cui_curve_result())); }
    std::vector<CurveKey>& keys() { return keys_; }
    CurveKey& key(int i) { return keys_[i]; }
    int count() const { return count_; }
    void setCount(int v) { count_ = v; }
    int selected() const { return selected_; }
    float eval(float x) const {
        return Frame::curveEval(keys_.empty() ? nullptr : &keys_[0].native(), count_, x);
    }
    bool addKey(CurveKey k) {
        if (count_ >= static_cast<int>(keys_.size())) return false;
        keys_[count_++] = k; return true;
    }
    CurveEditorOptions& options() { return options_; }
private:
    std::vector<CurveKey> keys_;
    int count_, selected_;
    CurveEditorOptions options_;
    Event event_;
};

/* Gradient ramp with a preallocated stop array CUI edits in place. */
class GradientEditor : public Widget {
public:
    typedef std::function<void(GradientEditor&, const GradientEditorResult&)> Event;
    explicit GradientEditor(std::vector<GradientStop> stops = std::vector<GradientStop>(),
                            GradientEditorOptions opts = GradientEditorOptions(),
                            int capacity = 0)
        : stops_(std::move(stops)), count_(static_cast<int>(stops_.size())),
          selected_(-1), options_(std::move(opts)) {
        if (capacity > static_cast<int>(stops_.size())) stops_.resize(static_cast<std::size_t>(capacity));
        options_.selected(&selected_);
    }
    void paint(Frame& f) override {
        GradientEditorResult r = f.gradientEditor(id_.c_str(),
            stops_.empty() ? nullptr : &stops_[0].nativeRef(), count_,
            static_cast<int>(stops_.size()), options_);
        if (event_ && r.changed()) event_(*this, r);
    }
    GradientEditor& onChange(Event c) { event_ = std::move(c); return *this; }
    void trigger() { if (event_) event_(*this, GradientEditorResult::from(cui_gradient_result())); }
    std::vector<GradientStop>& stops() { return stops_; }
    GradientStop& stop(int i) { return stops_[i]; }
    int count() const { return count_; }
    void setCount(int v) { count_ = v; }
    int selected() const { return selected_; }
    Color eval(float t) const {
        return Frame::gradientEval(stops_.empty() ? nullptr : &stops_[0].native(), count_, t);
    }
    bool addStop(GradientStop s) {
        if (count_ >= static_cast<int>(stops_.size())) return false;
        stops_[count_++] = s; return true;
    }
    GradientEditorOptions& options() { return options_; }
private:
    std::vector<GradientStop> stops_;
    int count_, selected_;
    GradientEditorOptions options_;
    Event event_;
};

/* Dope-sheet timeline. Tracks own their keys, clips and selection arrays. */
class TimelineEditor : public Widget {
public:
    typedef std::function<void(TimelineEditor&, const TimelineEditorResult&)> Event;
    explicit TimelineEditor(std::vector<TimelineTrack> tracks = std::vector<TimelineTrack>(),
                            TimelineEditorOptions opts = TimelineEditorOptions())
        : tracks_(std::move(tracks)), time_(0.0f), in_(0.0f), out_(10.0f),
          view_(0.0f, 10.0f), currentTrack_(-1), currentKey_(-1),
          options_(std::move(opts)) {
        nativeTracks_.resize(tracks_.size());
        options_.view(&view_).playRange(&in_, &out_).current(&currentTrack_, &currentKey_);
    }
    void paint(Frame& f) override {
        /* CUI indexes the track array by raw cui_timeline_track size, so a
         * contiguous native array is required; sync to/from the wrappers. */
        for (std::size_t i = 0; i < tracks_.size(); ++i)
            nativeTracks_[i] = tracks_[i].nativeRef();
        TimelineEditorResult r = f.timelineEditor(id_.c_str(),
            nativeTracks_.empty() ? nullptr : &nativeTracks_[0],
            static_cast<int>(nativeTracks_.size()), time_, options_);
        for (std::size_t i = 0; i < tracks_.size(); ++i) {
            tracks_[i].setNative(nativeTracks_[i]);
            tracks_[i].pull();
        }
        if (event_ && (r.changed() || r.timeChanged() || r.selectionChanged())) event_(*this, r);
    }
    TimelineEditor& onChange(Event c) { event_ = std::move(c); return *this; }
    void trigger() { if (event_) event_(*this, TimelineEditorResult::from(cui_timeline_editor_result())); }
    std::vector<TimelineTrack>& tracks() { return tracks_; }
    float time() const { return time_; }
    void setTime(float v) { time_ = v; }
    TimelineView& view() { return view_; }
    float inPoint() const { return in_; }
    float outPoint() const { return out_; }
    int currentTrack() const { return currentTrack_; }
    int currentKey() const { return currentKey_; }
    TimelineEditorOptions& options() { return options_; }
private:
    std::vector<TimelineTrack> tracks_;
    std::vector<cui_timeline_track> nativeTracks_;
    float time_, in_, out_;
    TimelineView view_;
    int currentTrack_, currentKey_;
    TimelineEditorOptions options_;
    Event event_;
};

/* --------------------------------------------------------------------- */
/* Developer panels (batch 27)                                            */
/* --------------------------------------------------------------------- */

/* CI/CD pipeline: stage names and jobs are held as contiguous native arrays.
 * CUI reports the clicked job through the result; selection is our member. */
class Pipeline : public Widget {
public:
    typedef std::function<void(Pipeline&, const PipelineResult&)> Event;
    Pipeline(std::vector<std::string> stages = std::vector<std::string>(),
             std::vector<PipelineJob> jobs = std::vector<PipelineJob>(),
             PipelineOptions opts = PipelineOptions())
        : stages_(std::move(stages)), jobs_(std::move(jobs)),
          selected_(-1), options_(std::move(opts)), result_() {
        options_.selected(&selected_);
        sync();
    }
    void paint(Frame& f) override {
        sync();
        result_ = f.pipeline(id_.c_str(),
            stagePtrs_.empty() ? nullptr : &stagePtrs_[0], static_cast<int>(stagePtrs_.size()),
            native_.empty() ? nullptr : &native_[0], static_cast<int>(native_.size()), options_);
        if (event_ && result_.clicked() >= 0) event_(*this, result_);
    }
    Pipeline& onClick(Event c) { event_ = std::move(c); return *this; }
    void trigger() {
        if (event_) event_(*this, PipelineResult::make(0, result_.hovered()));
    }
    const std::vector<std::string>& stages() const { return stages_; }
    std::vector<PipelineJob>& jobs() { return jobs_; }
    void setStages(std::vector<std::string> v) { stages_ = std::move(v); }
    void setJobs(std::vector<PipelineJob> v)   { jobs_ = std::move(v); }
    int selected() const { return selected_; }
    void setSelected(int v) { selected_ = v; }
    const PipelineResult& result() const { return result_; }
    PipelineOptions& options() { return options_; }
private:
    void sync() {
        stagePtrs_.clear();
        for (std::size_t i = 0; i < stages_.size(); ++i)
            stagePtrs_.push_back(stages_[i].c_str());
        native_.clear();
        for (std::size_t i = 0; i < jobs_.size(); ++i)
            native_.push_back(jobs_[i].native());
    }
    std::vector<std::string> stages_;
    std::vector<const char*> stagePtrs_;
    std::vector<PipelineJob> jobs_;
    std::vector<cui_pipeline_job> native_;
    int selected_;
    PipelineOptions options_;
    PipelineResult result_;
    Event event_;
};

/* Dependency / call graph. Nodes, their strings and edges are owned here;
 * layout state and selection belong to CUI++ (stable int member). */
class GraphView : public Widget {
public:
    typedef std::function<void(GraphView&, const GraphResult&)> Event;
    GraphView(std::vector<GraphNode> nodes = std::vector<GraphNode>(),
              std::vector<GraphEdge> edges = std::vector<GraphEdge>(),
              GraphOptions opts = GraphOptions())
        : nodes_(std::move(nodes)), edges_(std::move(edges)),
          selected_(-1), options_(std::move(opts)), result_() {
        options_.selected(&selected_);
        sync();
    }
    void paint(Frame& f) override {
        sync();
        result_ = f.graphView(id_.c_str(),
            nativeNodes_.empty() ? nullptr : &nativeNodes_[0], static_cast<int>(nativeNodes_.size()),
            nativeEdges_.empty() ? nullptr : &nativeEdges_[0], static_cast<int>(nativeEdges_.size()),
            options_);
        if (event_ && (result_.clicked() >= 0 || result_.activated() >= 0)) event_(*this, result_);
    }
    GraphView& onEvent(Event c) { event_ = std::move(c); return *this; }
    void trigger() { if (event_) event_(*this, GraphResult::make(0, -1, -1)); }
    std::vector<GraphNode>& nodes() { return nodes_; }
    std::vector<GraphEdge>& edges() { return edges_; }
    void setNodes(std::vector<GraphNode> v) { nodes_ = std::move(v); }
    void setEdges(std::vector<GraphEdge> v) { edges_ = std::move(v); }
    int selected() const { return selected_; }
    void setSelected(int v) { selected_ = v; }
    const GraphResult& result() const { return result_; }
    GraphOptions& options() { return options_; }
private:
    void sync() {
        nativeNodes_.clear();
        for (std::size_t i = 0; i < nodes_.size(); ++i)
            nativeNodes_.push_back(nodes_[i].native());
        nativeEdges_.clear();
        for (std::size_t i = 0; i < edges_.size(); ++i)
            nativeEdges_.push_back(edges_[i].native());
    }
    std::vector<GraphNode> nodes_;
    std::vector<GraphEdge> edges_;
    std::vector<cui_graph_node> nativeNodes_;
    std::vector<cui_graph_edge> nativeEdges_;
    int selected_;
    GraphOptions options_;
    GraphResult result_;
    Event event_;
};

/* Test explorer tree. Rows are in tree order with their depth. */
class TestExplorer : public Widget {
public:
    typedef std::function<void(TestExplorer&, const TestExplorerResult&)> Event;
    explicit TestExplorer(std::vector<TestItem> items = std::vector<TestItem>(),
                          TestExplorerOptions opts = TestExplorerOptions())
        : items_(std::move(items)), options_(std::move(opts)), result_() { sync(); }
    void paint(Frame& f) override {
        sync();
        result_ = f.testExplorer(id_.c_str(),
            native_.empty() ? nullptr : &native_[0], static_cast<int>(native_.size()), options_);
        if (event_ && (result_.selected() >= 0 || result_.runAll())) event_(*this, result_);
    }
    TestExplorer& onEvent(Event c) { event_ = std::move(c); return *this; }
    void trigger() {
        if (event_) event_(*this, TestExplorerResult::make(0, -1, -1, false, 0, 0, 0, 0));
    }
    std::vector<TestItem>& items() { return items_; }
    void setItems(std::vector<TestItem> v) { items_ = std::move(v); }
    const TestExplorerResult& result() const { return result_; }
    TestExplorerOptions& options() { return options_; }
private:
    void sync() {
        native_.clear();
        for (std::size_t i = 0; i < items_.size(); ++i)
            native_.push_back(items_[i].native());
    }
    std::vector<TestItem> items_;
    std::vector<cui_test_item> native_;
    TestExplorerOptions options_;
    TestExplorerResult result_;
    Event event_;
};

/* Feature flags by environment. CUI edits on[]/rollout[] in place in the
 * native array; pull() copies those edits back into the C++ wrappers. */
class FeatureFlags : public Widget {
public:
    typedef std::function<void(FeatureFlags&, const FeatureFlagsResult&)> Event;
    FeatureFlags(std::vector<FeatureFlag> flags = std::vector<FeatureFlag>(),
                 std::vector<std::string> envs = std::vector<std::string>(),
                 FeatureFlagsOptions opts = FeatureFlagsOptions())
        : flags_(std::move(flags)), envs_(std::move(envs)),
          options_(std::move(opts)), result_() { sync(); }
    void paint(Frame& f) override {
        sync();
        result_ = f.featureFlags(id_.c_str(),
            native_.empty() ? nullptr : &native_[0], static_cast<int>(native_.size()),
            envPtrs_.empty() ? nullptr : &envPtrs_[0], static_cast<int>(envPtrs_.size()),
            options_);
        pull();
        if (event_ && result_.flag() >= 0) event_(*this, result_);
    }
    FeatureFlags& onChange(Event c) { event_ = std::move(c); return *this; }
    void trigger() { if (event_) event_(*this, FeatureFlagsResult::make(0, 0)); }
    std::vector<FeatureFlag>& flags() { return flags_; }
    std::vector<std::string>& envs() { return envs_; }
    void setFlags(std::vector<FeatureFlag> v) { flags_ = std::move(v); }
    void setEnvs(std::vector<std::string> v)  { envs_ = std::move(v); }
    const FeatureFlagsResult& result() const { return result_; }
    FeatureFlagsOptions& options() { return options_; }
private:
    void sync() {
        envPtrs_.clear();
        for (std::size_t i = 0; i < envs_.size(); ++i)
            envPtrs_.push_back(envs_[i].c_str());
        native_.clear();
        for (std::size_t i = 0; i < flags_.size(); ++i)
            native_.push_back(flags_[i].native());
    }
    void pull() {
        for (std::size_t i = 0; i < flags_.size() && i < native_.size(); ++i)
            flags_[i].pull(native_[i]);
    }
    std::vector<FeatureFlag> flags_;
    std::vector<std::string> envs_;
    std::vector<const char*> envPtrs_;
    std::vector<cui_feature_flag> native_;
    FeatureFlagsOptions options_;
    FeatureFlagsResult result_;
    Event event_;
};

/* API explorer grouped by tag. Endpoints own their parameter arrays; the
 * native endpoint array is rebuilt each frame from stable wrapper pointers. */
class ApiExplorer : public Widget {
public:
    typedef std::function<void(ApiExplorer&, const ApiExplorerResult&)> Event;
    explicit ApiExplorer(std::vector<ApiEndpoint> endpoints = std::vector<ApiEndpoint>(),
                         ApiExplorerOptions opts = ApiExplorerOptions())
        : endpoints_(std::move(endpoints)), selected_(-1),
          options_(std::move(opts)), result_() {
        options_.selected(&selected_);
        sync();
    }
    void paint(Frame& f) override {
        sync();
        result_ = f.apiExplorer(id_.c_str(),
            native_.empty() ? nullptr : &native_[0], static_cast<int>(native_.size()), options_);
        if (event_ && (result_.selected() >= 0 || result_.tryIt() >= 0)) event_(*this, result_);
    }
    ApiExplorer& onEvent(Event c) { event_ = std::move(c); return *this; }
    void trigger() { if (event_) event_(*this, ApiExplorerResult::make(0, -1)); }
    std::vector<ApiEndpoint>& endpoints() { return endpoints_; }
    void setEndpoints(std::vector<ApiEndpoint> v) { endpoints_ = std::move(v); }
    int selected() const { return selected_; }
    void setSelected(int v) { selected_ = v; }
    const ApiExplorerResult& result() const { return result_; }
    ApiExplorerOptions& options() { return options_; }
private:
    void sync() {
        native_.clear();
        for (std::size_t i = 0; i < endpoints_.size(); ++i)
            native_.push_back(endpoints_[i].native());
    }
    std::vector<ApiEndpoint> endpoints_;
    std::vector<cui_api_endpoint> native_;
    int selected_;
    ApiExplorerOptions options_;
    ApiExplorerResult result_;
    Event event_;
};

/* --------------------------------------------------------------------- */
/* Batch 30: DotChart / Dock / ControlTile / AvatarUpload                 */
/* --------------------------------------------------------------------- */

/* Dot-matrix chart with a click/hover result. */
class DotChart : public Widget {
public:
    typedef std::function<void(DotChart&, const DotChartResult&)> Event;
    DotChart(std::string id, std::vector<DotSeries> series, int count,
             DotChartOptions opts = DotChartOptions())
        : id_(key(id)), series_(std::move(series)), count_(count), options_(opts) {}
    void paint(Frame& f) override {
        result_ = f.dotChart(id_.c_str(), series_, count_, options_);
        if (result_.clicked()) {
            ++clicks_;
            if (onEvent_) onEvent_(*this, result_);
        }
    }
    DotChart& onClick(Event cb) { onEvent_ = std::move(cb); return *this; }
    void trigger() {
        ++clicks_;
        if (onEvent_) onEvent_(*this, result_);
    }
    const DotChartResult& result() const { return result_; }
    int clicks() const { return clicks_; }
    std::vector<DotSeries>& series() { return series_; }
    DotChartOptions& options() { return options_; }
private:
    std::string id_;
    std::vector<DotSeries> series_;
    int count_;
    DotChartOptions options_;
    DotChartResult result_;
    int clicks_ = 0;
    Event onEvent_;
};

/* macOS-style icon dock. Add items with add(); click state is per item. */
class Dock : public Widget {
public:
    typedef std::function<void(Dock&, int)> Click;
    Dock(std::string id, float size = 0.0f, float magnify = 0.0f)
        : id_(key(id)), size_(size), magnify_(magnify) {}
    void paint(Frame& f) override {
        DockScope scope(f.native(), id_.c_str(), size_, magnify_);
        for (std::size_t i = 0; i < icons_.size(); ++i) {
            if (i < separators_.size() && separators_[i]) scope.separator();
            if (scope.item(icons_[i].c_str(), labels_[i].c_str(), opts_[i])) {
                selected_ = static_cast<int>(i);
                ++clicks_;
                if (onClick_) onClick_(*this, selected_);
            }
        }
    }
    Dock& add(std::string icon, std::string label, DockItemOptions opts = DockItemOptions()) {
        icons_.push_back(std::move(icon));
        labels_.push_back(std::move(label));
        opts_.push_back(opts);
        separators_.push_back(separator_next_);
        separator_next_ = false;
        return *this;
    }
    /* Place a separator before the item added next. */
    Dock& separator() { separator_next_ = true; return *this; }
    Dock& onClick(Click cb) { onClick_ = std::move(cb); return *this; }
    void trigger(int index = 0) {
        selected_ = index;
        ++clicks_;
        if (onClick_) onClick_(*this, selected_);
    }
    int selected() const { return selected_; }
    int clicks() const { return clicks_; }
private:
    std::string id_;
    float size_, magnify_;
    std::vector<std::string> icons_, labels_;
    std::vector<DockItemOptions> opts_;
    std::vector<bool> separators_;
    bool separator_next_ = false;
    int selected_ = -1;
    int clicks_ = 0;
    Click onClick_;
};

/* Large toggle tile. Toggles its owned bool and reports changes. */
class ControlTile : public Widget {
public:
    typedef std::function<void(ControlTile&, bool)> Change;
    ControlTile(std::string label, bool on, TileOptions opts = TileOptions())
        : label_(std::move(label)), on_(on), options_(opts) {}
    void paint(Frame& f) override {
        if (f.controlTile(label_.c_str(), on_, options_)) {
            ++changes_;
            if (onChange_) onChange_(*this, on_);
        }
    }
    ControlTile& onChange(Change cb) { onChange_ = std::move(cb); return *this; }
    void trigger() {
        on_ = !on_;
        ++changes_;
        if (onChange_) onChange_(*this, on_);
    }
    bool on() const { return on_; }
    void setOn(bool v) { on_ = v; }
    int changes() const { return changes_; }
    TileOptions& options() { return options_; }
private:
    std::string label_;
    bool on_;
    TileOptions options_;
    int changes_ = 0;
    Change onChange_;
};

/* Avatar with an upload affordance; reports click (0 = none, 1 = clicked). */
class AvatarUpload : public Widget {
public:
    typedef std::function<void(AvatarUpload&, int)> Click;
    AvatarUpload(std::string id, std::string name, float size = 32.0f)
        : id_(key(id)), name_(std::move(name)), size_(size) {}
    void paint(Frame& f) override {
        /* cui_texture is a uintptr_t handle; CUI always dereferences the
         * image pointer (ao.image = *image), so never pass nullptr. */
        int r = f.avatarUpload(id_.c_str(), name_.c_str(), &image_, size_);
        if (r) {
            ++clicks_;
            if (onClick_) onClick_(*this, r);
        }
    }
    AvatarUpload& onClick(Click cb) { onClick_ = std::move(cb); return *this; }
    void trigger() {
        ++clicks_;
        if (onClick_) onClick_(*this, 1);
    }
    int clicks() const { return clicks_; }
    cui_texture* image() { return &image_; }
private:
    std::string id_, name_;
    float size_;
    cui_texture image_ = cui_texture();
    int clicks_ = 0;
    Click onClick_;
};

} // namespace cuiplus

#endif // CUIPLUS_WIDGETS_HPP
