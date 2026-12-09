/*
 * CUI++ - public type definitions
 * --------------------------------
 * Maps the plain-C CUI enums/option structs to friendly C++ types so that
 * application code never has to touch a C struct or a C macro.
 *
 * Header-only. Requires C++11 or newer. Works with MSVC, MinGW and Qt.
 */
#ifndef CUIPLUS_TYPES_HPP
#define CUIPLUS_TYPES_HPP

// CUI is a C99 library; its headers already wrap declarations in extern "C".
#include <cui/cui.h>
#include <cui/cui_app.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace cuiplus {

/* --------------------------------------------------------------------- */
/* Public enums - strongly typed, no leakage of the C enums into app code  */
/* --------------------------------------------------------------------- */

enum class Theme  { Light, Dark };
enum class Accent { Neutral, Violet, Blue, Green, Amber, Orange, Coral, Rose };

enum class ButtonStyle { Default, Secondary, Primary, Outline, Ghost, Danger, Link };
enum class ControlSize { Medium, Small, Large };
enum class Align       { Default, Start, Center, End, Stretch };
enum class Justify     { Start, Center, End, Between, Around };
/* CUI container directions; used by Flex / Grid / Stack. */
enum class LayoutDirection { Column, Row, Stack, Grid };
enum class Tone        { Neutral, Success, Warning, Danger, Info, Violet, Teal, Rose, Accent };

/* Text category (CUI 'Text' section) */
enum class TextAlign     { Start, Center, Right, Left, End };
enum class TextDirection { Inherit, Ltr, Rtl, Auto };
enum class FontRole      { Body, Medium, Display, Mono, Icons };

/* Buttons category */
enum class Status        { Idle, Busy, Success, Error };

/* Code review category */
enum class Severity { Error, Warning, Info, Hint };

/* Developer panels category (batch 27) */
enum class JobStatus { Pending, Running, Passed, Failed, Skipped, Canceled };
inline cui_job_status to_c(JobStatus v) {
    switch (v) {
        case JobStatus::Running:  return CUI_JOB_RUNNING;
        case JobStatus::Passed:   return CUI_JOB_PASSED;
        case JobStatus::Failed:   return CUI_JOB_FAILED;
        case JobStatus::Skipped:  return CUI_JOB_SKIPPED;
        case JobStatus::Canceled: return CUI_JOB_CANCELED;
        default:                  return CUI_JOB_PENDING;
    }
}

/* Visual editor category */
enum class CurveMode { Smooth = CUI_CURVE_SMOOTH, Free = CUI_CURVE_FREE,
                       Linear = CUI_CURVE_LINEAR, Step = CUI_CURVE_STEP };
enum class TimelineRuler { Frames = CUI_TIMELINE_FRAMES, Seconds = CUI_TIMELINE_SECONDS,
                           Timecode = CUI_TIMELINE_TIMECODE };
inline std::uint8_t to_c(CurveMode v) { return static_cast<std::uint8_t>(v); }
inline int to_c(TimelineRuler v) { return static_cast<int>(v); }

/* Query builder / regex category */
enum class QueryType { Text, Number, Choice, Bool };
enum class RegexFlag { ICase = CUI_REGEX_ICASE, Multiline = CUI_REGEX_MULTILINE, DotAll = CUI_REGEX_DOTALL };
inline int to_c(RegexFlag v) { return static_cast<int>(v); }
inline bool hasRegexFlag(int flags, RegexFlag f) { return (flags & static_cast<int>(f)) != 0; }

/* Navigation category */
enum class TabsVariant   { Underline, Pill };

/* Menus & popovers category */
enum class Placement {
    BottomStart, Bottom, BottomEnd,
    TopStart, Top, TopEnd,
    RightStart, LeftStart, Right, Left
};
enum class TourEvent { None, Next, Back, Done, Skipped };

/* Dialogs & feedback category */
enum class Side { Right, Left, Bottom, Top };

/* Charts & images category */
enum class AnnotationKind { X, Y, Point };

/* Developer tools category */
enum class DiffMode { Split, Inline };
enum class LogLevel { Trace, Debug, Info, Warn, Error };

/* Conversation / AI category */
enum class TaskStatus { Pending, Running, Done, Failed, Skipped };
enum class CommentAction { None = 0, Like = 1, Reply = 2 };
enum class ResponseAction { None = 0, Copy = 1, Regenerate = 2, Up = 4, Down = 8, Share = 16 };
enum class ComposerAction { None = 0, Send = 1, Stop = 2, Attach = 4, Remove = 8, Model = 16 };
enum class VoiceState { Idle, Listening, Thinking, Speaking };

/* More inputs category */
enum class Key {
    None = CUI_KEY_NONE,
    Tab, Enter, Escape, Backspace, Delete, Space,
    Left, Right, Up, Down,
    Home, End, PageUp, PageDown,
    A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    D0, D1, D2, D3, D4, D5, D6, D7, D8, D9,
    Minus, Equal, Comma, Period, Slash,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12
};
enum class Mod { Shift = CUI_MOD_SHIFT, Ctrl = CUI_MOD_CTRL, Alt = CUI_MOD_ALT, Super = CUI_MOD_SUPER };

/* Capture / custom drawing category */
enum class Cursor { Arrow, Hand, Text, ResizeEW, ResizeNS, Move, NotAllowed };

/* Embedded context / software renderer (batch 31) */
enum class SwFormat { Rgba, Bgra };

/* Foundations category (batch 28) */
enum class MouseButton { Left, Right, Middle };

/* Node editor category */
enum class PinDirection { Input, Output };

/* Motion category */
enum class LoaderStyle { Dots, Bars, Pulse, Orbit, Grid };
enum class AxisUnits { Number, Hours };

/* --------------------------------------------------------------------- */
/* detail: conversions used by the wrappers (not part of the public API)  */
/* --------------------------------------------------------------------- */
namespace detail {

inline cui_theme_mode to_c(Theme v) {
    return v == Theme::Dark ? CUI_THEME_DARK : CUI_THEME_LIGHT;
}
inline cui_accent to_c(Accent v) {
    switch (v) {
        case Accent::Neutral: return CUI_ACCENT_NEUTRAL;
        case Accent::Violet:  return CUI_ACCENT_VIOLET;
        case Accent::Blue:    return CUI_ACCENT_BLUE;
        case Accent::Green:   return CUI_ACCENT_GREEN;
        case Accent::Amber:   return CUI_ACCENT_AMBER;
        case Accent::Orange:  return CUI_ACCENT_ORANGE;
        case Accent::Coral:   return CUI_ACCENT_CORAL;
        case Accent::Rose:    return CUI_ACCENT_ROSE;
        default:              return CUI_ACCENT_NEUTRAL;
    }
}
inline cui_button_variant to_c(ButtonStyle v) {
    switch (v) {
        case ButtonStyle::Secondary: return CUI_BUTTON_SECONDARY;
        case ButtonStyle::Primary:   return CUI_BUTTON_PRIMARY;
        case ButtonStyle::Outline:   return CUI_BUTTON_OUTLINE;
        case ButtonStyle::Ghost:     return CUI_BUTTON_GHOST;
        case ButtonStyle::Danger:    return CUI_BUTTON_DANGER;
        case ButtonStyle::Link:      return CUI_BUTTON_LINK;
        default:                     return CUI_BUTTON_DEFAULT;
    }
}
inline cui_control_size to_c(ControlSize v) {
    switch (v) {
        case ControlSize::Small: return CUI_SIZE_SM;
        case ControlSize::Large: return CUI_SIZE_LG;
        default:                 return CUI_SIZE_MD;
    }
}
inline cui_align to_c(Align v) {
    switch (v) {
        case Align::Start:   return CUI_ALIGN_START;
        case Align::Center:  return CUI_ALIGN_CENTER;
        case Align::End:     return CUI_ALIGN_END;
        case Align::Stretch: return CUI_ALIGN_STRETCH;
        default:             return CUI_ALIGN_DEFAULT;
    }
}
inline cui_dir to_c(LayoutDirection v) {
    switch (v) {
        case LayoutDirection::Row:   return CUI_ROW;
        case LayoutDirection::Stack: return CUI_STACK;
        case LayoutDirection::Grid:  return CUI_GRID;
        default:                     return CUI_COLUMN;
    }
}
inline cui_justify to_c(Justify v) {
    switch (v) {
        case Justify::Center:  return CUI_JUSTIFY_CENTER;
        case Justify::End:     return CUI_JUSTIFY_END;
        case Justify::Between: return CUI_JUSTIFY_BETWEEN;
        case Justify::Around:  return CUI_JUSTIFY_AROUND;
        default:               return CUI_JUSTIFY_START;
    }
}
inline std::uint8_t to_c(CurveMode v) { return static_cast<std::uint8_t>(v); }
inline int to_c(TimelineRuler v) { return static_cast<int>(v); }
inline cui_query_type to_c(QueryType v) {
    switch (v) {
        case QueryType::Number: return CUI_QUERY_NUMBER;
        case QueryType::Choice: return CUI_QUERY_CHOICE;
        case QueryType::Bool:   return CUI_QUERY_BOOL;
        default:                return CUI_QUERY_TEXT;
    }
}
inline cui_severity to_c(Severity v) {
    switch (v) {
        case Severity::Warning: return CUI_SEVERITY_WARNING;
        case Severity::Info:    return CUI_SEVERITY_INFO;
        case Severity::Hint:    return CUI_SEVERITY_HINT;
        default:                return CUI_SEVERITY_ERROR;
    }
}
inline cui_tone to_c(Tone v) {
    switch (v) {
        case Tone::Success: return CUI_TONE_SUCCESS;
        case Tone::Warning: return CUI_TONE_WARNING;
        case Tone::Danger:  return CUI_TONE_DANGER;
        case Tone::Info:    return CUI_TONE_INFO;
        case Tone::Violet:  return CUI_TONE_VIOLET;
        case Tone::Teal:    return CUI_TONE_TEAL;
        case Tone::Rose:    return CUI_TONE_ROSE;
        case Tone::Accent:  return CUI_TONE_ACCENT;
        default:            return CUI_TONE_NEUTRAL;
    }
}
inline cui_text_align to_c(TextAlign v) {
    switch (v) {
        case TextAlign::Center: return CUI_TEXT_CENTER;
        case TextAlign::Right:  return CUI_TEXT_RIGHT;
        case TextAlign::Left:   return CUI_TEXT_LEFT;
        case TextAlign::End:    return CUI_TEXT_END;
        default:                return CUI_TEXT_START;
    }
}
inline cui_direction to_c(TextDirection v) {
    switch (v) {
        case TextDirection::Ltr:     return CUI_DIRECTION_LTR;
        case TextDirection::Rtl:     return CUI_DIRECTION_RTL;
        case TextDirection::Auto:    return CUI_DIRECTION_AUTO;
        default:                     return CUI_DIRECTION_INHERIT;
    }
}
inline cui_key to_c(Key v) { return static_cast<cui_key>(v); }
inline Key key_from(cui_key v) { return static_cast<Key>(v); }
inline int to_c(Mod v) { return static_cast<int>(v); }
inline cui_cursor to_c(Cursor v) {
    switch (v) {
        case Cursor::Hand:       return CUI_CURSOR_HAND;
        case Cursor::Text:       return CUI_CURSOR_TEXT;
        case Cursor::ResizeEW:   return CUI_CURSOR_RESIZE_EW;
        case Cursor::ResizeNS:   return CUI_CURSOR_RESIZE_NS;
        case Cursor::Move:       return CUI_CURSOR_MOVE;
        case Cursor::NotAllowed: return CUI_CURSOR_NOT_ALLOWED;
        default:                 return CUI_CURSOR_ARROW;
    }
}
inline Cursor cursor_from(cui_cursor v) {
    switch (v) {
        case CUI_CURSOR_HAND:       return Cursor::Hand;
        case CUI_CURSOR_TEXT:       return Cursor::Text;
        case CUI_CURSOR_RESIZE_EW:  return Cursor::ResizeEW;
        case CUI_CURSOR_RESIZE_NS:  return Cursor::ResizeNS;
        case CUI_CURSOR_MOVE:       return Cursor::Move;
        case CUI_CURSOR_NOT_ALLOWED:return Cursor::NotAllowed;
        default:                    return Cursor::Arrow;
    }
}
inline cui_font to_c(FontRole v) {
    switch (v) {
        case FontRole::Medium:  return CUI_FONT_MEDIUM;
        case FontRole::Display: return CUI_FONT_DISPLAY;
        case FontRole::Mono:    return CUI_FONT_MONO;
        case FontRole::Icons:   return CUI_FONT_ICONS;
        default:                return CUI_FONT_BODY;
    }
}
inline cui_loader_style to_c(LoaderStyle v) {
    switch (v) {
        case LoaderStyle::Bars:  return CUI_LOADER_BARS;
        case LoaderStyle::Pulse: return CUI_LOADER_PULSE;
        case LoaderStyle::Orbit: return CUI_LOADER_ORBIT;
        case LoaderStyle::Grid:  return CUI_LOADER_GRID;
        default:                 return CUI_LOADER_DOTS;
    }
}
inline cui_axis_units to_c(AxisUnits v) {
    return v == AxisUnits::Hours ? CUI_AXIS_HOURS : CUI_AXIS_NUMBER;
}
inline cui_status to_c(Status v) {
    switch (v) {
        case Status::Busy:    return CUI_STATUS_BUSY;
        case Status::Success: return CUI_STATUS_SUCCESS;
        case Status::Error:   return CUI_STATUS_ERROR;
        default:              return CUI_STATUS_IDLE;
    }
}
inline cui_tabs_variant to_c(TabsVariant v) {
    return v == TabsVariant::Pill ? CUI_TABS_PILL : CUI_TABS_UNDERLINE;
}
inline cui_placement to_c(Placement v) {
    switch (v) {
        case Placement::Bottom:      return CUI_PLACE_BOTTOM;
        case Placement::BottomEnd:   return CUI_PLACE_BOTTOM_END;
        case Placement::TopStart:    return CUI_PLACE_TOP_START;
        case Placement::Top:         return CUI_PLACE_TOP;
        case Placement::TopEnd:      return CUI_PLACE_TOP_END;
        case Placement::RightStart:  return CUI_PLACE_RIGHT_START;
        case Placement::LeftStart:   return CUI_PLACE_LEFT_START;
        case Placement::Right:       return CUI_PLACE_RIGHT;
        case Placement::Left:        return CUI_PLACE_LEFT;
        default:                     return CUI_PLACE_BOTTOM_START;
    }
}
inline TourEvent tour_event(int v) {
    switch (v) {
        case CUI_TOUR_NEXT:    return TourEvent::Next;
        case CUI_TOUR_BACK:    return TourEvent::Back;
        case CUI_TOUR_DONE:    return TourEvent::Done;
        case CUI_TOUR_SKIPPED: return TourEvent::Skipped;
        default:               return TourEvent::None;
    }
}
inline cui_side to_c(Side v) {
    switch (v) {
        case Side::Left:   return CUI_SIDE_LEFT;
        case Side::Bottom: return CUI_SIDE_BOTTOM;
        case Side::Top:    return CUI_SIDE_TOP;
        default:           return CUI_SIDE_RIGHT;
    }
}
inline cui_annotation_kind to_c(AnnotationKind v) {
    switch (v) {
        case AnnotationKind::Y:     return CUI_ANNOTATION_Y;
        case AnnotationKind::Point: return CUI_ANNOTATION_POINT;
        default:                    return CUI_ANNOTATION_X;
    }
}
inline cui_diff_mode to_c(DiffMode v) {
    return v == DiffMode::Inline ? CUI_DIFF_INLINE : CUI_DIFF_SPLIT;
}
inline cui_log_level to_c(LogLevel v) {
    switch (v) {
        case LogLevel::Trace: return CUI_LOG_TRACE;
        case LogLevel::Debug: return CUI_LOG_DEBUG;
        case LogLevel::Warn:  return CUI_LOG_WARN;
        case LogLevel::Error: return CUI_LOG_ERROR;
        default:              return CUI_LOG_INFO;
    }
}
inline LogLevel log_level_from(cui_log_level v) {
    switch (v) {
        case CUI_LOG_TRACE: return LogLevel::Trace;
        case CUI_LOG_DEBUG: return LogLevel::Debug;
        case CUI_LOG_WARN:  return LogLevel::Warn;
        case CUI_LOG_ERROR: return LogLevel::Error;
        default:            return LogLevel::Info;
    }
}
inline cui_task_status to_c(TaskStatus v) {
    switch (v) {
        case TaskStatus::Running: return CUI_TASK_RUNNING;
        case TaskStatus::Done:    return CUI_TASK_DONE;
        case TaskStatus::Failed:  return CUI_TASK_FAILED;
        case TaskStatus::Skipped: return CUI_TASK_SKIPPED;
        default:                  return CUI_TASK_PENDING;
    }
}
inline TaskStatus task_status(cui_task_status v) {
    switch (v) {
        case CUI_TASK_RUNNING: return TaskStatus::Running;
        case CUI_TASK_DONE:    return TaskStatus::Done;
        case CUI_TASK_FAILED:  return TaskStatus::Failed;
        case CUI_TASK_SKIPPED: return TaskStatus::Skipped;
        default:               return TaskStatus::Pending;
    }
}
inline cui_voice_state to_c(VoiceState v) {
    switch (v) {
        case VoiceState::Listening: return CUI_VOICE_LISTENING;
        case VoiceState::Thinking:  return CUI_VOICE_THINKING;
        case VoiceState::Speaking:  return CUI_VOICE_SPEAKING;
        default:                    return CUI_VOICE_IDLE;
    }
}
inline CommentAction comment_action(int v) {
    if (v & CUI_COMMENT_LIKE)  return CommentAction::Like;
    if (v & CUI_COMMENT_REPLY) return CommentAction::Reply;
    return CommentAction::None;
}
inline ResponseAction response_action(int v) { return static_cast<ResponseAction>(v); }
inline ComposerAction composer_action(int v) { return static_cast<ComposerAction>(v); }
inline cui_mouse_button to_c(MouseButton v) {
    switch (v) {
        case MouseButton::Right:  return CUI_MOUSE_RIGHT;
        case MouseButton::Middle: return CUI_MOUSE_MIDDLE;
        default:                  return CUI_MOUSE_LEFT;
    }
}
inline Theme theme_from(cui_theme_mode v) { return v == CUI_THEME_DARK ? Theme::Dark : Theme::Light; }
inline Accent accent_from(cui_accent v) {
    switch (v) {
        case CUI_ACCENT_VIOLET: return Accent::Violet;
        case CUI_ACCENT_BLUE:   return Accent::Blue;
        case CUI_ACCENT_GREEN:  return Accent::Green;
        case CUI_ACCENT_AMBER:  return Accent::Amber;
        case CUI_ACCENT_ORANGE: return Accent::Orange;
        case CUI_ACCENT_CORAL:  return Accent::Coral;
        case CUI_ACCENT_ROSE:   return Accent::Rose;
        default:                return Accent::Neutral;
    }
}
/* Build a const char* table whose pointers stay valid for the lifetime of
 * the source strings. Used by fluent options that mirror C arrays. */
inline std::vector<const char*> cStringArray(const std::vector<std::string>& v) {
    std::vector<const char*> out;
    out.reserve(v.size());
    for (std::size_t i = 0; i < v.size(); ++i) out.push_back(v[i].c_str());
    return out;
}

} // namespace detail

/* --------------------------------------------------------------------- */
/* Size - a layout size, replaces CUI_FILL / CUI_PX / CUI_PCT macros       */
/* --------------------------------------------------------------------- */
class Size {
public:
    Size() : kind_(CUI_SIZE_FIT), value_(0.0f) {}
    static Size fit()            { return Size(CUI_SIZE_FIT, 0.0f); }
    static Size fill()           { return Size(CUI_SIZE_GROW, 1.0f); }
    static Size grow(float w)    { return Size(CUI_SIZE_GROW, w); }
    static Size px(float value)  { return Size(CUI_SIZE_FIXED, value); }
    static Size percent(float p) { return Size(CUI_SIZE_PERCENT, p); }

    cui_size native() const {
        cui_size s;
        s.kind = kind_;
        s.value = value_;
        return s;
    }

private:
    Size(cui_size_kind k, float v) : kind_(k), value_(v) {}
    cui_size_kind kind_;
    float value_;
};

/* --------------------------------------------------------------------- */
/* Color - theme tokens (preferred) or literal RGB/RGBA                   */
/* --------------------------------------------------------------------- */
class Color {
public:
    static Color rgb(unsigned hex)  { Color c; c.c_ = CUI_RGB(hex);  return c; }
    static Color rgba(unsigned hex) { Color c; c.c_ = CUI_RGBA(hex); return c; }
    static Color token(cui_token t) { Color c; c.c_ = CUI_TOKEN_COLOR(t); return c; }
    static Color fromNative(cui_color c) { Color out; out.c_ = c; return out; }

    static Color background()    { return token(CUI_TOKEN_BACKGROUND); }
    static Color surface()       { return token(CUI_TOKEN_SURFACE); }
    static Color surfaceMuted()  { return token(CUI_TOKEN_SURFACE_MUTED); }
    static Color foreground()    { return token(CUI_TOKEN_FOREGROUND); }
    /* Zero color: CUI resolves it to the theme foreground at paint time. */
    static Color unset()         { Color c; return c; }
    static Color textSecondary() { return token(CUI_TOKEN_TEXT_SECONDARY); }
    static Color textMuted()     { return token(CUI_TOKEN_TEXT_MUTED); }
    static Color border()        { return token(CUI_TOKEN_BORDER); }
    static Color accent()        { return token(CUI_TOKEN_ACCENT); }

    Color() : c_() {}
    cui_color native() const  { return c_; }
    std::uint32_t rgbHex() const {
        return (static_cast<std::uint32_t>(c_.r) << 16) |
               (static_cast<std::uint32_t>(c_.g) << 8) |
               static_cast<std::uint32_t>(c_.b);
    }
    cui_color& nativeRef()    { return c_; }   /* for mutable pickers */

private:
    cui_color c_;
};

/* --------------------------------------------------------------------- */
/* TextStyle - fluent options for Text (maps every cui_text_opts field)   */
/* --------------------------------------------------------------------- */
class TextStyle {
public:
    TextStyle& font(FontRole v)         { o_.font = detail::to_c(v); return *this; }
    TextStyle& size(float v)            { o_.size = v; return *this; }
    TextStyle& color(Color v)           { o_.color = v.native(); return *this; }
    TextStyle& align(TextAlign v)       { o_.align = detail::to_c(v); return *this; }
    TextStyle& nowrap(bool v = true)    { o_.nowrap = v; return *this; }
    TextStyle& tabular(bool v = true)   { o_.tabular = v; return *this; }
    TextStyle& selectable(bool v = true){ o_.selectable = v; return *this; }
    TextStyle& width(Size v)            { o_.width = v.native(); return *this; }
    TextStyle& lineHeight(float v)      { o_.line_height = v; return *this; }
    TextStyle& direction(TextDirection v){ o_.direction = detail::to_c(v); return *this; }

    const cui_text_opts& native() const { return o_; }

private:
    // Zero-init matches CUI's `cui_text_opts()` default: zero means "use theme".
    cui_text_opts o_ = cui_text_opts();
};

/* --------------------------------------------------------------------- */
/* ButtonOptions - fluent options for all button-family widgets           */
/* --------------------------------------------------------------------- */
class ButtonOptions {
public:
    ButtonOptions& variant(ButtonStyle v)   { o_.variant = detail::to_c(v); return *this; }
    ButtonOptions& style(ButtonStyle v)     { return variant(v); }
    ButtonOptions& size(ControlSize v)      { o_.size = detail::to_c(v); return *this; }
    ButtonOptions& icon(const char* v)      { o_.icon = v; return *this; }
    ButtonOptions& iconRight(const char* v) { o_.icon_right = v; return *this; }
    ButtonOptions& disabled(bool v = true)  { o_.disabled = v; return *this; }
    ButtonOptions& loading(bool v = true)   { o_.loading = v; return *this; }
    ButtonOptions& fullWidth(bool v = true) { o_.full_width = v; return *this; }
    ButtonOptions& selected(bool v = true)  { o_.selected = v; return *this; }
    ButtonOptions& tooltip(const char* v)   { o_.tooltip = v; return *this; }
    ButtonOptions& shortcut(const char* v)  { o_.shortcut = v; return *this; }
    ButtonOptions& width(Size v)            { o_.width = v.native(); return *this; }
    ButtonOptions& color(Color v)           { o_.color = v.native(); return *this; }

    const cui_button_opts& native() const { return o_; }

private:
    cui_button_opts o_ = cui_button_opts();
};

/* --------------------------------------------------------------------- */
/* Selection controls options                                             */
/* --------------------------------------------------------------------- */
class CheckOptions {
public:
    CheckOptions& description(const char* v) { o_.description = v; return *this; }
    CheckOptions& disabled(bool v = true)    { o_.disabled = v; return *this; }
    CheckOptions& indeterminate(bool v = true){ o_.indeterminate = v; return *this; }
    const cui_check_opts& native() const { return o_; }
private:
    cui_check_opts o_ = cui_check_opts();
};

class SliderOptions {
public:
    SliderOptions& step(float v)         { o_.step = v; return *this; }
    SliderOptions& showValue(bool v=true){ o_.show_value = v; return *this; }
    SliderOptions& format(const char* v) { o_.format = v; return *this; }
    SliderOptions& disabled(bool v=true) { o_.disabled = v; return *this; }
    SliderOptions& width(Size v)         { o_.width = v.native(); return *this; }
    const cui_slider_opts& native() const { return o_; }
private:
    cui_slider_opts o_ = cui_slider_opts();
};

/* Radio cards: a titled choice with description / icon / badge. */
class Choice {
public:
    Choice(const char* title, const char* description = nullptr,
           const char* icon = nullptr, const char* badge = nullptr)
        : title_(title), description_(description), icon_(icon), badge_(badge) {}
    cui_choice native() const {
        cui_choice c = cui_choice();
        c.title = title_; c.description = description_; c.icon = icon_; c.badge = badge_;
        return c;
    }
private:
    const char* title_, *description_, *icon_, *badge_;
};

/* --------------------------------------------------------------------- */
/* InputResult - flags returned by the text input functions               */
/* --------------------------------------------------------------------- */
class InputResult {
public:
    explicit InputResult(int flags) : flags_(flags) {}
    bool changed()   const { return (flags_ & CUI_CHANGED)   != 0; }
    bool submitted() const { return (flags_ & CUI_SUBMITTED) != 0; }
    bool focused()   const { return (flags_ & CUI_FOCUSED)   != 0; }
    bool blurred()   const { return (flags_ & CUI_BLURRED)   != 0; }
    int native() const { return flags_; }
private:
    int flags_;
};

/* --------------------------------------------------------------------- */
/* Text input options - map cui_input_opts / number / tag / money fields  */
/* --------------------------------------------------------------------- */
class InputOptions {
public:
    InputOptions& label(const char* v)       { o_.label = v; return *this; }
    InputOptions& placeholder(const char* v) { o_.placeholder = v; return *this; }
    InputOptions& icon(const char* v)        { o_.icon = v; return *this; }
    InputOptions& hint(const char* v)        { o_.hint = v; return *this; }
    InputOptions& error(const char* v)       { o_.error = v; return *this; }
    InputOptions& password(bool v = true)    { o_.password = v; return *this; }
    InputOptions& disabled(bool v = true)    { o_.disabled = v; return *this; }
    InputOptions& clearable(bool v = true)   { o_.clearable = v; return *this; }
    InputOptions& autofocus(bool v = true)   { o_.autofocus = v; return *this; }
    InputOptions& readOnly(bool v = true)    { o_.read_only = v; return *this; }
    InputOptions& size(ControlSize v)        { o_.size = detail::to_c(v); return *this; }
    InputOptions& width(Size v)              { o_.width = v.native(); return *this; }
    InputOptions& height(float v)            { o_.height = v; return *this; }
    InputOptions& prefix(const char* v)      { o_.prefix = v; return *this; }
    InputOptions& suffix(const char* v)      { o_.suffix = v; return *this; }

    const cui_input_opts& native() const { return o_; }
private:
    cui_input_opts o_ = cui_input_opts();
};

class NumberOptions {
public:
    NumberOptions& label(const char* v)    { o_.label = v; return *this; }
    NumberOptions& step(double v)          { o_.step = v; return *this; }
    NumberOptions& decimals(int v)         { o_.decimals = v; return *this; }
    NumberOptions& disabled(bool v = true) { o_.disabled = v; return *this; }
    NumberOptions& width(Size v)           { o_.width = v.native(); return *this; }
    NumberOptions& suffix(const char* v)   { o_.suffix = v; return *this; }

    const cui_number_opts& native() const { return o_; }
private:
    cui_number_opts o_ = cui_number_opts();
};

class TagOptions {
public:
    TagOptions& label(const char* v)       { o_.label = v; return *this; }
    TagOptions& placeholder(const char* v) { o_.placeholder = v; return *this; }
    TagOptions& maxTags(int v)             { o_.max_tags = v; return *this; }
    TagOptions& width(Size v)              { o_.width = v.native(); return *this; }

    const cui_tag_opts& native() const { return o_; }
private:
    cui_tag_opts o_ = cui_tag_opts();
};

class MoneyOptions {
public:
    MoneyOptions& label(const char* v)    { o_.label = v; return *this; }
    MoneyOptions& symbol(const char* v)   { o_.symbol = v; return *this; }
    MoneyOptions& code(const char* v)     { o_.code = v; return *this; }
    MoneyOptions& decimals(int v)         { o_.decimals = v; return *this; }
    MoneyOptions& width(Size v)           { o_.width = v.native(); return *this; }
    MoneyOptions& hint(const char* v)     { o_.hint = v; return *this; }

    const cui_money_opts& native() const { return o_; }
private:
    cui_money_opts o_ = cui_money_opts();
};

/* --------------------------------------------------------------------- */
/* Select / Combo / Date / Time / Color types                              */
/* --------------------------------------------------------------------- */
enum class Weekday { Monday, Tuesday, Wednesday, Thursday, Friday, Saturday, Sunday };

/* Calendar date, owned by value (month is 1..12; a zero date means unset). */
class Date {
public:
    Date() : d_() {}
    Date(int year, int month, int day) : d_() {
        d_.year = year; d_.month = month; d_.day = day;
    }
    static Date today()          { return Date(cui_date_today()); }
    static Date fromDays(int n)  { return Date(cui_date_from_days(n)); }

    int year() const  { return d_.year; }
    int month() const { return d_.month; }
    int day() const   { return d_.day; }
    int toDays() const { return cui_date_to_days(d_); }
    void set(int year, int month, int day) {
        d_.year = year; d_.month = month; d_.day = day;
    }
    bool empty() const { return d_.year == 0 && d_.month == 0 && d_.day == 0; }

    const cui_date& native() const { return d_; }
    cui_date& nativeRef() { return d_; }

private:
    explicit Date(const cui_date& d) : d_(d) {}
    cui_date d_;
};

class DateRange {
public:
    DateRange() : r_() {}
    DateRange(Date start, Date end) : r_() {
        r_.start = start.native(); r_.end = end.native();
    }
    Date start() const { return Date(r_.start.year, r_.start.month, r_.start.day); }
    Date end() const   { return Date(r_.end.year, r_.end.month, r_.end.day); }
    void setStart(Date v) { r_.start = v.native(); }
    void setEnd(Date v)   { r_.end = v.native(); }

    const cui_date_range& native() const { return r_; }
    cui_date_range& nativeRef() { return r_; }
private:
    cui_date_range r_;
};

/* An event on a month calendar. native() keeps title_ alive for the call. */
class MonthEvent {
public:
    MonthEvent(std::string title, Date start, Date end, float time = 0.0f,
               bool allDay = true, Tone tone = Tone::Info)
        : title_(std::move(title)), start_(start), end_(end),
          time_(time), allDay_(allDay), tone_(tone) {}

    cui_month_event native() const {
        cui_month_event e = cui_month_event();
        e.title = title_.c_str();
        e.start = start_.native();
        e.end = end_.native();
        e.time = time_;
        e.all_day = allDay_;
        e.tone = detail::to_c(tone_);
        return e;
    }
private:
    std::string title_;
    Date start_, end_;
    float time_;
    bool allDay_;
    Tone tone_;
};

class MonthResult {
public:
    MonthResult() : r_() { r_.event = -1; }
    MonthResult(int ev, bool dayClicked, bool dayActivated, bool monthChanged) : r_() {
        r_.event = ev;
        r_.day_clicked = dayClicked;
        r_.day_activated = dayActivated;
        r_.month_changed = monthChanged;
    }
    explicit MonthResult(const cui_month_result& r) : r_(r) {}
    int event() const        { return r_.event; }
    bool dayClicked() const  { return r_.day_clicked; }
    bool dayActivated() const{ return r_.day_activated; }
    bool monthChanged() const{ return r_.month_changed; }
    bool any() const {
        return event() >= 0 || dayClicked() || dayActivated() || monthChanged();
    }
private:
    cui_month_result r_;
};

class SelectOptions {
public:
    SelectOptions& label(const char* v) { o_.label = v; return *this; }
    SelectOptions& placeholder(const char* v) { o_.placeholder = v; return *this; }
    SelectOptions& icons(const std::vector<const char*>& v) { icons_ = v; return *this; }
    SelectOptions& searchable(bool v = true) { o_.searchable = v; return *this; }
    SelectOptions& disabled(bool v = true)   { o_.disabled = v; return *this; }
    SelectOptions& width(Size v)             { o_.width = v.native(); return *this; }
    const cui_select_opts& native() const {
        o_.icons = icons_.empty() ? nullptr : &icons_[0];
        return o_;
    }
private:
    mutable cui_select_opts o_ = cui_select_opts();
    std::vector<const char*> icons_;
};

class DateOptions {
public:
    DateOptions& label(const char* v) { o_.label = v; return *this; }
    DateOptions& placeholder(const char* v) { o_.placeholder = v; return *this; }
    DateOptions& width(Size v) { o_.width = v.native(); return *this; }
    const cui_date_opts& native() const { return o_; }
private:
    cui_date_opts o_ = cui_date_opts();
};

class MonthOptions {
public:
    MonthOptions& firstWeekday(Weekday v) { o_.first_weekday = static_cast<int>(v); return *this; }
    MonthOptions& cellHeight(float v)     { o_.cell_height = v; return *this; }
    MonthOptions& monthNames(const std::vector<const char*>& v) { months_ = v; return *this; }
    MonthOptions& dayNames(const std::vector<const char*>& v)   { days_ = v; return *this; }
    MonthOptions& hour12(bool v = true)   { o_.hour12 = v; return *this; }
    MonthOptions& today(Date v)           { o_.today = v.native(); return *this; }
    /* CUI writes the clicked day here; the widget owns the pointed Date. */
    MonthOptions& selected(Date* v) {
        o_.selected = v ? &v->nativeRef() : nullptr;
        return *this;
    }
    const cui_month_opts& native() const {
        o_.month_names = months_.empty() ? nullptr : &months_[0];
        o_.day_names = days_.empty() ? nullptr : &days_[0];
        return o_;
    }
private:
    mutable cui_month_opts o_ = cui_month_opts();
    std::vector<const char*> months_, days_;
};

class DateRangeOptions {
public:
    DateRangeOptions& label(const char* v) { o_.label = v; return *this; }
    DateRangeOptions& placeholder(const char* v) { o_.placeholder = v; return *this; }
    DateRangeOptions& width(Size v) { o_.width = v.native(); return *this; }
    DateRangeOptions& noPresets(bool v = true) { o_.no_presets = v; return *this; }
    const cui_date_range_opts& native() const { return o_; }
private:
    cui_date_range_opts o_ = cui_date_range_opts();
};

class TimeOptions {
public:
    TimeOptions& label(const char* v) { o_.label = v; return *this; }
    TimeOptions& twelveHour(bool v = true) { o_.twelve_hour = v; return *this; }
    TimeOptions& minuteStep(int v)    { o_.minute_step = v; return *this; }
    TimeOptions& width(Size v)        { o_.width = v.native(); return *this; }
    const cui_time_opts& native() const { return o_; }
private:
    cui_time_opts o_ = cui_time_opts();
};

/* --------------------------------------------------------------------- */
/* Navigation options                                                     */
/* --------------------------------------------------------------------- */
class TabsOptions {
public:
    TabsOptions& variant(TabsVariant v) { o_.variant = detail::to_c(v); return *this; }
    TabsOptions& icons(const std::vector<const char*>& v) { icons_ = v; return *this; }
    TabsOptions& fullWidth(bool v = true) { o_.full_width = v; return *this; }
    const cui_tabs_opts& native() const {
        o_.icons = icons_.empty() ? nullptr : &icons_[0];
        return o_;
    }
private:
    mutable cui_tabs_opts o_ = cui_tabs_opts();
    std::vector<const char*> icons_;
};

class NavOptions {
public:
    NavOptions& icon(const char* v)     { o_.icon = v; return *this; }
    NavOptions& badge(const char* v)    { o_.badge = v; return *this; }
    NavOptions& selected(bool v = true) { o_.selected = v; return *this; }
    NavOptions& group(const char* v)    { o_.group = v; return *this; }
    const cui_nav_opts& native() const { return o_; }
private:
    cui_nav_opts o_ = cui_nav_opts();
};

/* One item of a bottom TabBar (icon + label + count badge). */
class TabBarItem {
public:
    TabBarItem(const char* icon, std::string label, int badge = 0)
        : icon_(icon), label_(std::move(label)), badge_(badge) {}
    cui_tab_bar_item native() const {
        cui_tab_bar_item it = cui_tab_bar_item();
        it.icon = icon_;
        it.label = label_.c_str();   /* valid while this object lives */
        it.badge = badge_;
        return it;
    }
private:
    const char* icon_;
    std::string label_;
    int badge_;
};

class TabBarOptions {
public:
    TabBarOptions& width(Size v) { o_.width = v.native(); return *this; }
    TabBarOptions& labelsOnSelectedOnly(bool v = true) {
        o_.labels_on_selected_only = v; return *this;
    }
    const cui_tab_bar_opts& native() const { return o_; }
private:
    cui_tab_bar_opts o_ = cui_tab_bar_opts();
};

/* --------------------------------------------------------------------- */
/* Menus & popovers options                                                */
/* --------------------------------------------------------------------- */
class PopoverOptions {
public:
    PopoverOptions& placement(Placement v) { o_.placement = detail::to_c(v); return *this; }
    PopoverOptions& width(float v)         { o_.width = v; return *this; }
    PopoverOptions& pad(float v)           { o_.pad = v; return *this; }
    PopoverOptions& gap(float v)           { o_.gap = v; return *this; }
    const cui_popover_opts& native() const { return o_; }
private:
    cui_popover_opts o_ = cui_popover_opts();
};

class MenuOptions {
public:
    MenuOptions& icon(const char* v)       { o_.icon = v; return *this; }
    MenuOptions& variant(ButtonStyle v)    { o_.variant = detail::to_c(v); return *this; }
    MenuOptions& placement(Placement v)    { o_.placement = detail::to_c(v); return *this; }
    MenuOptions& width(float v)            { o_.width = v; return *this; }
    MenuOptions& iconOnly(bool v = true)   { o_.icon_only = v; return *this; }
    const cui_menu_opts& native() const    { return o_; }
private:
    cui_menu_opts o_ = cui_menu_opts();
};

class MenuItemOptions {
public:
    MenuItemOptions& icon(const char* v)     { o_.icon = v; return *this; }
    MenuItemOptions& shortcut(const char* v) { o_.shortcut = v; return *this; }
    MenuItemOptions& danger(bool v = true)   { o_.danger = v; return *this; }
    MenuItemOptions& disabled(bool v = true) { o_.disabled = v; return *this; }
    MenuItemOptions& checked(bool v = true)  { o_.checked = v; return *this; }
    const cui_menu_item_opts& native() const { return o_; }
private:
    cui_menu_item_opts o_ = cui_menu_item_opts();
};

class MenuBarOptions {
public:
    MenuBarOptions& noBorder(bool v = true) { o_.no_border = v; return *this; }
    const cui_menu_bar_opts& native() const { return o_; }
private:
    cui_menu_bar_opts o_ = cui_menu_bar_opts();
};

class MenuBarMenuOptions {
public:
    MenuBarMenuOptions& mnemonic(char v)     { o_.mnemonic = v; return *this; }
    MenuBarMenuOptions& width(float v)       { o_.width = v; return *this; }
    MenuBarMenuOptions& disabled(bool v=true){ o_.disabled = v; return *this; }
    const cui_menu_bar_menu_opts& native() const { return o_; }
private:
    cui_menu_bar_menu_opts o_ = cui_menu_bar_menu_opts();
};

/* One card of a guided tour. `target` is a cui_id captured with Frame::lastId()
 * right after the control was painted (0 centers the card). */
class TourStep {
public:
    TourStep(std::string title, std::string body,
             Placement placement = Placement::Bottom, cui_id target = 0)
        : title_(std::move(title)), body_(std::move(body)),
          placement_(placement), target_(target) {}

    cui_tour_step native() const {
        cui_tour_step s = cui_tour_step();
        s.target = target_;
        s.title = title_.empty() ? nullptr : title_.c_str();
        s.body = body_.empty() ? nullptr : body_.c_str();
        s.placement = detail::to_c(placement_);
        return s;
    }

    TourStep& setTarget(cui_id v) { target_ = v; return *this; }
    cui_id target() const { return target_; }
    Placement placement() const { return placement_; }

private:
    std::string title_, body_;
    Placement placement_;
    cui_id target_;
};

class TourOptions {
public:
    TourOptions& width(float v)           { o_.width = v; return *this; }
    TourOptions& padding(float v)         { o_.padding = v; return *this; }
    TourOptions& blockTarget(bool v=true) { o_.block_target = v; return *this; }
    TourOptions& nextLabel(std::string v) { next_ = std::move(v); return *this; }
    TourOptions& backLabel(std::string v) { back_ = std::move(v); return *this; }
    TourOptions& doneLabel(std::string v) { done_ = std::move(v); return *this; }
    TourOptions& countFormat(std::string v) { count_ = std::move(v); return *this; }

    const cui_tour_opts& native() const {
        o_.next_label  = next_.empty() ? nullptr : next_.c_str();
        o_.back_label  = back_.empty() ? nullptr : back_.c_str();
        o_.done_label  = done_.empty() ? nullptr : done_.c_str();
        o_.count_format = count_.empty() ? nullptr : count_.c_str();
        return o_;
    }

private:
    mutable cui_tour_opts o_ = cui_tour_opts();
    std::string next_, back_, done_, count_;
};

/* --------------------------------------------------------------------- */
/* Dialogs & feedback options                                              */
/* --------------------------------------------------------------------- */
class DialogOptions {
public:
    DialogOptions& description(std::string v) { description_ = std::move(v); return *this; }
    DialogOptions& width(float v)             { o_.width = v; return *this; }
    DialogOptions& noCloseButton(bool v=true) { o_.no_close_button = v; return *this; }
    DialogOptions& persistent(bool v=true)    { o_.persistent = v; return *this; }
    const cui_dialog_opts& native() const {
        o_.description = description_.empty() ? nullptr : description_.c_str();
        return o_;
    }
private:
    mutable cui_dialog_opts o_ = cui_dialog_opts();
    std::string description_;
};

class SheetOptions {
public:
    SheetOptions& side(Side v)                { o_.side = detail::to_c(v); return *this; }
    SheetOptions& size(float v)               { o_.size = v; return *this; }
    SheetOptions& description(std::string v)  { description_ = std::move(v); return *this; }
    const cui_sheet_opts& native() const {
        o_.description = description_.empty() ? nullptr : description_.c_str();
        return o_;
    }
private:
    mutable cui_sheet_opts o_ = cui_sheet_opts();
    std::string description_;
};

class ToastOptions {
public:
    ToastOptions& description(std::string v) { description_ = std::move(v); return *this; }
    ToastOptions& tone(Tone v)               { o_.tone = detail::to_c(v); return *this; }
    ToastOptions& duration(float v)          { o_.duration = v; return *this; }
    ToastOptions& action(std::string v)      { action_ = std::move(v); return *this; }
    ToastOptions& showTimer(bool v=true)     { o_.show_timer = v; return *this; }
    const cui_toast_opts& native() const {
        o_.description = description_.empty() ? nullptr : description_.c_str();
        o_.action = action_.empty() ? nullptr : action_.c_str();
        return o_;
    }
private:
    mutable cui_toast_opts o_ = cui_toast_opts();
    std::string description_, action_;
};

class AlertOptions {
public:
    AlertOptions& description(std::string v) { description_ = std::move(v); return *this; }
    AlertOptions& tone(Tone v)               { o_.tone = detail::to_c(v); return *this; }
    AlertOptions& icon(const char* v)        { o_.icon = v; return *this; }
    AlertOptions& dismissible(bool v=true)   { o_.dismissible = v; return *this; }
    const cui_alert_opts& native() const {
        o_.description = description_.empty() ? nullptr : description_.c_str();
        return o_;
    }
private:
    mutable cui_alert_opts o_ = cui_alert_opts();
    std::string description_;
};

class ProgressOptions {
public:
    ProgressOptions& indeterminate(bool v=true) { o_.indeterminate = v; return *this; }
    ProgressOptions& tone(Tone v)               { o_.tone = detail::to_c(v); return *this; }
    ProgressOptions& height(float v)            { o_.height = v; return *this; }
    ProgressOptions& label(std::string v)       { label_ = std::move(v); return *this; }
    ProgressOptions& showValue(bool v=true)     { o_.show_value = v; return *this; }
    ProgressOptions& width(Size v)              { o_.width = v.native(); return *this; }
    const cui_progress_opts& native() const {
        o_.label = label_.empty() ? nullptr : label_.c_str();
        return o_;
    }
private:
    mutable cui_progress_opts o_ = cui_progress_opts();
    std::string label_;
};

class BadgeOptions {
public:
    BadgeOptions& tone(Tone v)             { o_.tone = detail::to_c(v); return *this; }
    BadgeOptions& dot(bool v=true)         { o_.dot = v; return *this; }
    BadgeOptions& solid(bool v=true)       { o_.solid = v; return *this; }
    BadgeOptions& icon(const char* v)      { o_.icon = v; return *this; }
    BadgeOptions& size(ControlSize v)      { o_.size = detail::to_c(v); return *this; }
    const cui_badge_opts& native() const   { return o_; }
private:
    cui_badge_opts o_ = cui_badge_opts();
};

class BannerOptions {
public:
    BannerOptions& tone(Tone v)            { o_.tone = detail::to_c(v); return *this; }
    BannerOptions& icon(const char* v)     { o_.icon = v; return *this; }
    BannerOptions& action(std::string v)   { action_ = std::move(v); return *this; }
    BannerOptions& dismissible(bool v=true){ o_.dismissible = v; return *this; }
    const cui_banner_opts& native() const {
        o_.action = action_.empty() ? nullptr : action_.c_str();
        return o_;
    }
private:
    mutable cui_banner_opts o_ = cui_banner_opts();
    std::string action_;
};

/* --------------------------------------------------------------------- */
/* Data display options                                                    */
/* --------------------------------------------------------------------- */
class TreeOptions {
public:
    TreeOptions& icon(const char* v)       { o_.icon = v; return *this; }
    TreeOptions& leaf(bool v = true)       { o_.leaf = v; return *this; }
    TreeOptions& selected(bool v = true)   { o_.selected = v; return *this; }
    const cui_tree_opts& native() const    { return o_; }
private:
    cui_tree_opts o_ = cui_tree_opts();
};

class ListItemOptions {
public:
    ListItemOptions& icon(const char* v)      { o_.icon = v; return *this; }
    ListItemOptions& subtitle(std::string v)  { subtitle_ = std::move(v); return *this; }
    ListItemOptions& trailing(std::string v)  { trailing_ = std::move(v); return *this; }
    ListItemOptions& selected(bool v=true)    { o_.selected = v; return *this; }
    ListItemOptions& avatar(const char* v)    { o_.avatar = v; return *this; }
    const cui_list_item_opts& native() const {
        o_.subtitle = subtitle_.empty() ? nullptr : subtitle_.c_str();
        o_.trailing = trailing_.empty() ? nullptr : trailing_.c_str();
        return o_;
    }
private:
    mutable cui_list_item_opts o_ = cui_list_item_opts();
    std::string subtitle_, trailing_;
};

class TableColumn {
public:
    TableColumn(std::string title, Size width = Size::fill(),
                TextAlign align = TextAlign::Start, bool sortable = false)
        : title_(std::move(title)), width_(width), align_(align), sortable_(sortable) {}
    cui_table_column native() const {
        cui_table_column c = cui_table_column();
        c.title = title_.c_str();
        c.width = width_.native();
        c.align = detail::to_c(align_);
        c.sortable = sortable_;
        return c;
    }
private:
    std::string title_;
    Size width_;
    TextAlign align_;
    bool sortable_;
};

class TableOptions {
public:
    TableOptions& height(Size v)         { o_.height = v.native(); return *this; }
    TableOptions& striped(bool v=true)   { o_.striped = v; return *this; }
    TableOptions& compact(bool v=true)   { o_.compact = v; return *this; }
    TableOptions& selectable(bool v=true){ o_.selectable = v; return *this; }
    /* Returned by value: Table fills in the sort pointer before each call. */
    cui_table_opts native() const { return o_; }
private:
    cui_table_opts o_ = cui_table_opts();
};

class EmptyOptions {
public:
    EmptyOptions& icon(const char* v)      { o_.icon = v; return *this; }
    EmptyOptions& description(std::string v){ description_ = std::move(v); return *this; }
    EmptyOptions& action(std::string v)    { action_ = std::move(v); return *this; }
    const cui_empty_opts& native() const {
        o_.description = description_.empty() ? nullptr : description_.c_str();
        o_.action = action_.empty() ? nullptr : action_.c_str();
        return o_;
    }
private:
    mutable cui_empty_opts o_ = cui_empty_opts();
    std::string description_, action_;
};

class TimelineOptions {
public:
    TimelineOptions& time(std::string v)        { time_ = std::move(v); return *this; }
    TimelineOptions& description(std::string v) { description_ = std::move(v); return *this; }
    TimelineOptions& icon(const char* v)        { o_.icon = v; return *this; }
    TimelineOptions& tone(Tone v)               { o_.tone = detail::to_c(v); return *this; }
    TimelineOptions& last(bool v=true)          { o_.last = v; return *this; }
    const cui_timeline_opts& native() const {
        o_.time = time_.empty() ? nullptr : time_.c_str();
        o_.description = description_.empty() ? nullptr : description_.c_str();
        return o_;
    }
private:
    mutable cui_timeline_opts o_ = cui_timeline_opts();
    std::string time_, description_;
};

/* --------------------------------------------------------------------- */
/* Charts & images                                                         */
/* --------------------------------------------------------------------- */
class Vec2 {
public:
    Vec2() : x_(0), y_(0) {}
    Vec2(float x, float y) : x_(x), y_(y) {}
    cui_vec2 native() const { cui_vec2 v = cui_vec2(); v.x = x_; v.y = y_; return v; }
    float x() const { return x_; }
    float y() const { return y_; }
private:
    float x_, y_;
};

class Series {
public:
    Series(std::string name, std::vector<float> values, Color color = Color())
        : name_(std::move(name)), values_(std::move(values)), color_(color) {}
    cui_series native() const {
        cui_series s = cui_series();
        s.name = name_.empty() ? nullptr : name_.c_str();
        s.values = values_.empty() ? nullptr : &values_[0];
        s.count = static_cast<int>(values_.size());
        s.color = color_.native();
        return s;
    }
    const std::string& name() const { return name_; }
    int count() const { return static_cast<int>(values_.size()); }
private:
    std::string name_;
    std::vector<float> values_;
    Color color_;
};

class ChartAnnotation {
public:
    ChartAnnotation(AnnotationKind kind, double x, double y,
                    std::string label = std::string(), std::string detail = std::string(),
                    bool accent = false)
        : kind_(kind), x_(x), y_(y), label_(std::move(label)),
          detail_(std::move(detail)), accent_(accent) {}
    cui_chart_annotation native() const {
        cui_chart_annotation a = cui_chart_annotation();
        a.kind = detail::to_c(kind_);
        a.x = x_; a.y = y_;
        a.label = label_.empty() ? nullptr : label_.c_str();
        a.detail = detail_.empty() ? nullptr : detail_.c_str();
        a.accent = accent_;
        return a;
    }
private:
    AnnotationKind kind_;
    double x_, y_;
    std::string label_, detail_;
    bool accent_;
};

class ChartOptions {
public:
    ChartOptions& width(Size v)          { o_.width = v.native(); return *this; }
    ChartOptions& height(float v)        { o_.height = v; return *this; }
    ChartOptions& labels(std::vector<std::string> v) { labels_ = std::move(v); return *this; }
    ChartOptions& area(bool v = true)    { o_.area = v; return *this; }
    ChartOptions& noGrid(bool v = true)  { o_.no_grid = v; return *this; }
    ChartOptions& noLegend(bool v = true){ o_.no_legend = v; return *this; }
    ChartOptions& stacked(bool v = true) { o_.stacked = v; return *this; }
    ChartOptions& smooth(bool v = true)  { o_.smooth = v; return *this; }
    ChartOptions& format(std::string v)  { format_ = std::move(v); return *this; }
    ChartOptions& range(float lo, float hi) { o_.min = lo; o_.max = hi; return *this; }
    ChartOptions& annotations(std::vector<ChartAnnotation> v) { annotations_ = std::move(v); return *this; }
    const cui_chart_opts& native() const {
        label_ptrs_ = detail::cStringArray(labels_);
        o_.labels = label_ptrs_.empty() ? nullptr : &label_ptrs_[0];
        o_.label_count = static_cast<int>(label_ptrs_.size());
        o_.format = format_.empty() ? nullptr : format_.c_str();
        ann_native_.clear();
        for (std::size_t i = 0; i < annotations_.size(); ++i)
            ann_native_.push_back(annotations_[i].native());
        o_.annotations = ann_native_.empty() ? nullptr : &ann_native_[0];
        o_.annotation_count = static_cast<int>(ann_native_.size());
        return o_;
    }
private:
    mutable cui_chart_opts o_ = cui_chart_opts();
    std::vector<std::string> labels_;
    std::vector<ChartAnnotation> annotations_;
    std::string format_;
    mutable std::vector<const char*> label_ptrs_;
    mutable std::vector<cui_chart_annotation> ann_native_;
};

class VizItem {
public:
    VizItem(std::string label, float value, Color color = Color())
        : label_(std::move(label)), value_(value), color_(color) {}
    cui_viz_item native() const {
        cui_viz_item it = cui_viz_item();
        it.label = label_.empty() ? nullptr : label_.c_str();
        it.value = value_;
        it.color = color_.native();
        return it;
    }
private:
    std::string label_;
    float value_;
    Color color_;
};

class HeatmapOptions {
public:
    HeatmapOptions& rowLabels(std::vector<std::string> v) { rows_ = std::move(v); return *this; }
    HeatmapOptions& colLabels(std::vector<std::string> v) { cols_ = std::move(v); return *this; }
    HeatmapOptions& cell(float v)         { o_.cell = v; return *this; }
    HeatmapOptions& range(float lo, float hi) { o_.min = lo; o_.max = hi; return *this; }
    HeatmapOptions& color(Color v)        { o_.color = v.native(); return *this; }
    HeatmapOptions& format(std::string v) { format_ = std::move(v); return *this; }
    HeatmapOptions& width(Size v)         { o_.width = v.native(); return *this; }
    const cui_heatmap_opts& native() const {
        row_ptrs_ = detail::cStringArray(rows_);
        col_ptrs_ = detail::cStringArray(cols_);
        o_.row_labels = row_ptrs_.empty() ? nullptr : &row_ptrs_[0];
        o_.col_labels = col_ptrs_.empty() ? nullptr : &col_ptrs_[0];
        o_.format = format_.empty() ? nullptr : format_.c_str();
        return o_;
    }
private:
    mutable cui_heatmap_opts o_ = cui_heatmap_opts();
    std::vector<std::string> rows_, cols_;
    std::string format_;
    mutable std::vector<const char*> row_ptrs_, col_ptrs_;
};

class CalendarHeatmapOptions {
public:
    CalendarHeatmapOptions& cell(float v)         { o_.cell = v; return *this; }
    CalendarHeatmapOptions& color(Color v)        { o_.color = v.native(); return *this; }
    CalendarHeatmapOptions& format(std::string v) { format_ = std::move(v); return *this; }
    CalendarHeatmapOptions& unit(std::string v)   { unit_ = std::move(v); return *this; }
    const cui_calendar_heatmap_opts& native() const {
        o_.format = format_.empty() ? nullptr : format_.c_str();
        o_.unit = unit_.empty() ? nullptr : unit_.c_str();
        return o_;
    }
private:
    mutable cui_calendar_heatmap_opts o_ = cui_calendar_heatmap_opts();
    std::string format_, unit_;
};

class TreemapOptions {
public:
    TreemapOptions& width(Size v)         { o_.width = v.native(); return *this; }
    TreemapOptions& height(float v)       { o_.height = v; return *this; }
    TreemapOptions& format(std::string v) { format_ = std::move(v); return *this; }
    const cui_treemap_opts& native() const {
        o_.format = format_.empty() ? nullptr : format_.c_str();
        return o_;
    }
private:
    mutable cui_treemap_opts o_ = cui_treemap_opts();
    std::string format_;
};

class RadarOptions {
public:
    RadarOptions& size(float v)           { o_.size = v; return *this; }
    RadarOptions& max(float v)            { o_.max = v; return *this; }
    RadarOptions& format(std::string v)   { format_ = std::move(v); return *this; }
    RadarOptions& noLegend(bool v = true) { o_.no_legend = v; return *this; }
    const cui_radar_opts& native() const {
        o_.format = format_.empty() ? nullptr : format_.c_str();
        return o_;
    }
private:
    mutable cui_radar_opts o_ = cui_radar_opts();
    std::string format_;
};

class FunnelOptions {
public:
    FunnelOptions& width(Size v)          { o_.width = v.native(); return *this; }
    FunnelOptions& height(float v)        { o_.height = v; return *this; }
    FunnelOptions& format(std::string v)  { format_ = std::move(v); return *this; }
    FunnelOptions& color(Color v)         { o_.color = v.native(); return *this; }
    const cui_funnel_opts& native() const {
        o_.format = format_.empty() ? nullptr : format_.c_str();
        return o_;
    }
private:
    mutable cui_funnel_opts o_ = cui_funnel_opts();
    std::string format_;
};

class SankeyLink {
public:
    SankeyLink(int from, int to, float value) : from_(from), to_(to), value_(value) {}
    cui_sankey_link native() const {
        cui_sankey_link l = cui_sankey_link();
        l.from = from_; l.to = to_; l.value = value_;
        return l;
    }
private:
    int from_, to_;
    float value_;
};

class SankeyOptions {
public:
    SankeyOptions& width(Size v)          { o_.width = v.native(); return *this; }
    SankeyOptions& height(float v)        { o_.height = v; return *this; }
    SankeyOptions& format(std::string v)  { format_ = std::move(v); return *this; }
    SankeyOptions& nodeWidth(float v)     { o_.node_width = v; return *this; }
    const cui_sankey_opts& native() const {
        o_.format = format_.empty() ? nullptr : format_.c_str();
        return o_;
    }
private:
    mutable cui_sankey_opts o_ = cui_sankey_opts();
    std::string format_;
};

class WaffleOptions {
public:
    WaffleOptions& cell(float v)          { o_.cell = v; return *this; }
    WaffleOptions& columns(int v)         { o_.columns = v; return *this; }
    WaffleOptions& rows(int v)            { o_.rows = v; return *this; }
    WaffleOptions& format(std::string v)  { format_ = std::move(v); return *this; }
    const cui_waffle_opts& native() const {
        o_.format = format_.empty() ? nullptr : format_.c_str();
        return o_;
    }
private:
    mutable cui_waffle_opts o_ = cui_waffle_opts();
    std::string format_;
};

class SplitBarOptions {
public:
    SplitBarOptions& width(Size v)        { o_.width = v.native(); return *this; }
    SplitBarOptions& height(float v)      { o_.height = v; return *this; }
    SplitBarOptions& format(std::string v){ format_ = std::move(v); return *this; }
    SplitBarOptions& noLegend(bool v=true){ o_.no_legend = v; return *this; }
    const cui_split_bar_opts& native() const {
        o_.format = format_.empty() ? nullptr : format_.c_str();
        return o_;
    }
private:
    mutable cui_split_bar_opts o_ = cui_split_bar_opts();
    std::string format_;
};

class BarListOptions {
public:
    BarListOptions& width(Size v)         { o_.width = v.native(); return *this; }
    BarListOptions& format(std::string v) { format_ = std::move(v); return *this; }
    BarListOptions& maxRows(int v)        { o_.max_rows = v; return *this; }
    BarListOptions& keepOrder(bool v=true){ o_.keep_order = v; return *this; }
    BarListOptions& color(Color v)        { o_.color = v.native(); return *this; }
    const cui_bar_list_opts& native() const {
        o_.format = format_.empty() ? nullptr : format_.c_str();
        return o_;
    }
private:
    mutable cui_bar_list_opts o_ = cui_bar_list_opts();
    std::string format_;
};

class RingsOptions {
public:
    RingsOptions& size(float v)           { o_.size = v; return *this; }
    RingsOptions& thickness(float v)      { o_.thickness = v; return *this; }
    RingsOptions& center(std::string v)   { center_ = std::move(v); return *this; }
    RingsOptions& caption(std::string v)  { caption_ = std::move(v); return *this; }
    RingsOptions& legend(bool v = true)   { o_.legend = v; return *this; }
    const cui_rings_opts& native() const {
        o_.center = center_.empty() ? nullptr : center_.c_str();
        o_.caption = caption_.empty() ? nullptr : caption_.c_str();
        return o_;
    }
private:
    mutable cui_rings_opts o_ = cui_rings_opts();
    std::string center_, caption_;
};

class ScatterSeries {
public:
    ScatterSeries(std::string name, std::vector<Vec2> points,
                  std::vector<float> sizes = std::vector<float>(), Color color = Color())
        : name_(std::move(name)), points_(std::move(points)), sizes_(std::move(sizes)), color_(color) {}
    cui_scatter_series native() const {
        points_native_.clear();
        for (std::size_t i = 0; i < points_.size(); ++i) points_native_.push_back(points_[i].native());
        cui_scatter_series s = cui_scatter_series();
        s.name = name_.empty() ? nullptr : name_.c_str();
        s.points = points_native_.empty() ? nullptr : &points_native_[0];
        s.sizes = sizes_.empty() ? nullptr : &sizes_[0];
        s.count = static_cast<int>(points_.size());
        s.color = color_.native();
        return s;
    }
private:
    std::string name_;
    std::vector<Vec2> points_;
    std::vector<float> sizes_;
    Color color_;
    mutable std::vector<cui_vec2> points_native_;
};

class ScatterOptions {
public:
    ScatterOptions& width(Size v)         { o_.width = v.native(); return *this; }
    ScatterOptions& height(float v)       { o_.height = v; return *this; }
    ScatterOptions& xLabel(std::string v) { x_label_ = std::move(v); return *this; }
    ScatterOptions& yLabel(std::string v) { y_label_ = std::move(v); return *this; }
    ScatterOptions& xFormat(std::string v){ x_format_ = std::move(v); return *this; }
    ScatterOptions& yFormat(std::string v){ y_format_ = std::move(v); return *this; }
    ScatterOptions& noLegend(bool v=true) { o_.no_legend = v; return *this; }
    const cui_scatter_opts& native() const {
        o_.x_label = x_label_.empty() ? nullptr : x_label_.c_str();
        o_.y_label = y_label_.empty() ? nullptr : y_label_.c_str();
        o_.x_format = x_format_.empty() ? nullptr : x_format_.c_str();
        o_.y_format = y_format_.empty() ? nullptr : y_format_.c_str();
        return o_;
    }
private:
    mutable cui_scatter_opts o_ = cui_scatter_opts();
    std::string x_label_, y_label_, x_format_, y_format_;
};

class GaugeBand {
public:
    GaugeBand(float to, Tone tone) : to_(to), tone_(tone) {}
    cui_gauge_band native() const {
        cui_gauge_band b = cui_gauge_band();
        b.to = to_; b.tone = detail::to_c(tone_);
        return b;
    }
private:
    float to_;
    Tone tone_;
};

class RadialGaugeOptions {
public:
    RadialGaugeOptions& label(std::string v)  { label_ = std::move(v); return *this; }
    RadialGaugeOptions& format(std::string v) { format_ = std::move(v); return *this; }
    RadialGaugeOptions& unit(std::string v)   { unit_ = std::move(v); return *this; }
    RadialGaugeOptions& size(float v)         { o_.size = v; return *this; }
    RadialGaugeOptions& sweep(float v)        { o_.sweep = v; return *this; }
    RadialGaugeOptions& bands(std::vector<GaugeBand> v) { bands_ = std::move(v); return *this; }
    RadialGaugeOptions& ticks(int v)          { o_.ticks = v; return *this; }
    RadialGaugeOptions& target(float v)       { o_.target = v; o_.show_target = true; return *this; }
    RadialGaugeOptions& noNeedle(bool v=true) { o_.no_needle = v; return *this; }
    const cui_radial_gauge_opts& native() const {
        o_.label = label_.empty() ? nullptr : label_.c_str();
        o_.format = format_.empty() ? nullptr : format_.c_str();
        o_.unit = unit_.empty() ? nullptr : unit_.c_str();
        bands_native_.clear();
        for (std::size_t i = 0; i < bands_.size(); ++i) bands_native_.push_back(bands_[i].native());
        o_.bands = bands_native_.empty() ? nullptr : &bands_native_[0];
        o_.band_count = static_cast<int>(bands_native_.size());
        return o_;
    }
private:
    mutable cui_radial_gauge_opts o_ = cui_radial_gauge_opts();
    std::string label_, format_, unit_;
    std::vector<GaugeBand> bands_;
    mutable std::vector<cui_gauge_band> bands_native_;
};

class Candle {
public:
    Candle(float open, float high, float low, float close, float volume = 0.0f)
        : open_(open), high_(high), low_(low), close_(close), volume_(volume) {}
    cui_candle native() const {
        cui_candle c = cui_candle();
        c.open = open_; c.high = high_; c.low = low_; c.close = close_; c.volume = volume_;
        return c;
    }
private:
    float open_, high_, low_, close_, volume_;
};

class CandlestickOptions {
public:
    CandlestickOptions& width(Size v)         { o_.width = v.native(); return *this; }
    CandlestickOptions& height(float v)       { o_.height = v; return *this; }
    CandlestickOptions& labels(std::vector<std::string> v) { labels_ = std::move(v); return *this; }
    CandlestickOptions& format(std::string v) { format_ = std::move(v); return *this; }
    CandlestickOptions& overlays(std::vector<Series> v) { overlays_ = std::move(v); return *this; }
    CandlestickOptions& noVolume(bool v=true) { o_.no_volume = v; return *this; }
    CandlestickOptions& ohlc(bool v=true)     { o_.ohlc = v; return *this; }
    CandlestickOptions& up(Color v)           { o_.up = v.native(); return *this; }
    CandlestickOptions& down(Color v)         { o_.down = v.native(); return *this; }
    const cui_candlestick_opts& native() const {
        label_ptrs_ = detail::cStringArray(labels_);
        o_.labels = label_ptrs_.empty() ? nullptr : &label_ptrs_[0];
        o_.format = format_.empty() ? nullptr : format_.c_str();
        overlays_native_.clear();
        for (std::size_t i = 0; i < overlays_.size(); ++i) overlays_native_.push_back(overlays_[i].native());
        o_.overlays = overlays_native_.empty() ? nullptr : &overlays_native_[0];
        o_.overlay_count = static_cast<int>(overlays_native_.size());
        return o_;
    }
private:
    mutable cui_candlestick_opts o_ = cui_candlestick_opts();
    std::vector<std::string> labels_;
    std::string format_;
    std::vector<Series> overlays_;
    mutable std::vector<const char*> label_ptrs_;
    mutable std::vector<cui_series> overlays_native_;
};

class ImageOptions {
public:
    ImageOptions& width(Size v)         { o_.width = v.native(); return *this; }
    ImageOptions& height(Size v)        { o_.height = v.native(); return *this; }
    ImageOptions& radius(float v)       { o_.radius = v; return *this; }
    ImageOptions& tint(Color v)         { o_.tint = v.native(); return *this; }
    const cui_image_opts& native() const { return o_; }
private:
    cui_image_opts o_ = cui_image_opts();
};

class Texture {
public:
    Texture() : tex_(0), w_(0), h_(0) {}
    Texture(cui_texture tex, int w, int h) : tex_(tex), w_(w), h_(h) {}
    cui_texture native() const { return tex_; }
    int width() const { return w_; }
    int height() const { return h_; }
    bool valid() const { return tex_ != 0; }
    void reset(cui_texture tex = 0, int w = 0, int h = 0) { tex_ = tex; w_ = w; h_ = h; }
private:
    cui_texture tex_;
    int w_, h_;
};

/* View state (zoom / center) persisted by the ImageView widget. */
class ImageViewState {
public:
    ImageViewState() : zoom_(0), cx_(0), cy_(0) {}
    cui_image_view& nativeRef() { v_.zoom = zoom_; v_.cx = cx_; v_.cy = cy_; return v_; }
    void sync() { zoom_ = v_.zoom; cx_ = v_.cx; cy_ = v_.cy; }
    float zoom() const { return zoom_; }
private:
    cui_image_view v_ = cui_image_view();
    float zoom_, cx_, cy_;
};

class ImageViewOptions {
public:
    ImageViewOptions& width(Size v)        { o_.width = v.native(); return *this; }
    ImageViewOptions& height(Size v)       { o_.height = v.native(); return *this; }
    ImageViewOptions& maxZoom(float v)     { o_.max_zoom = v; return *this; }
    ImageViewOptions& noToolbar(bool v=true){ o_.no_toolbar = v; return *this; }
    ImageViewOptions& checkerboard(bool v=true){ o_.checkerboard = v; return *this; }
    const cui_image_viewer_opts& native() const { return o_; }
private:
    cui_image_viewer_opts o_ = cui_image_viewer_opts();
};

class CompareOptions {
public:
    CompareOptions& width(Size v)         { o_.width = v.native(); return *this; }
    CompareOptions& height(float v)       { o_.height = v; return *this; }
    CompareOptions& beforeLabel(std::string v) { before_ = std::move(v); return *this; }
    CompareOptions& afterLabel(std::string v)  { after_ = std::move(v); return *this; }
    CompareOptions& aspect(float v)       { o_.aspect = v; return *this; }
    const cui_compare_opts& native() const {
        o_.before_label = before_.empty() ? nullptr : before_.c_str();
        o_.after_label = after_.empty() ? nullptr : after_.c_str();
        return o_;
    }
private:
    mutable cui_compare_opts o_ = cui_compare_opts();
    std::string before_, after_;
};

class CropperOptions {
public:
    CropperOptions& width(Size v)         { o_.width = v.native(); return *this; }
    CropperOptions& height(Size v)        { o_.height = v.native(); return *this; }
    CropperOptions& aspect(float v)       { o_.aspect = v; return *this; }
    CropperOptions& round(bool v = true)  { o_.round = v; return *this; }
    CropperOptions& minSize(float v)      { o_.min_size = v; return *this; }
    const cui_cropper_opts& native() const { return o_; }
private:
    cui_cropper_opts o_ = cui_cropper_opts();
};

class AvatarOptions {
public:
    AvatarOptions& size(float v)          { o_.size = v; return *this; }
    AvatarOptions& image(cui_texture v)   { o_.image = v; return *this; }
    AvatarOptions& status(const char* v)  { o_.status = v; return *this; }
    AvatarOptions& square(bool v = true)  { o_.square = v; return *this; }
    const cui_avatar_opts& native() const { return o_; }
private:
    cui_avatar_opts o_ = cui_avatar_opts();
};

/* --------------------------------------------------------------------- */
/* Developer tools                                                         */
/* --------------------------------------------------------------------- */
class Command {
public:
    Command(std::string title, std::string icon = std::string(),
            std::string group = std::string(), std::string shortcut = std::string())
        : title_(std::move(title)), icon_(std::move(icon)),
          group_(std::move(group)), shortcut_(std::move(shortcut)) {}
    cui_command native() const {
        cui_command c = cui_command();
        c.title = title_.c_str();
        c.icon = icon_.empty() ? nullptr : icon_.c_str();
        c.group = group_.empty() ? nullptr : group_.c_str();
        c.shortcut = shortcut_.empty() ? nullptr : shortcut_.c_str();
        return c;
    }
private:
    std::string title_, icon_, group_, shortcut_;
};

class JsonOptions {
public:
    JsonOptions& expandDepth(int v)   { o_.expand_depth = v; return *this; }
    JsonOptions& maxHeight(float v)   { o_.max_height = v; return *this; }
    const cui_json_opts& native() const { return o_; }
private:
    cui_json_opts o_ = cui_json_opts();
};

class MarkdownOptions {
public:
    MarkdownOptions& width(Size v)            { o_.width = v.native(); return *this; }
    MarkdownOptions& fitContent(bool v=true)  { o_.fit_content = v; return *this; }
    MarkdownOptions& length(int v)            { o_.length = v; return *this; }
    MarkdownOptions& size(float v)            { o_.size = v; return *this; }
    MarkdownOptions& color(Color v)           { o_.color = v.native(); return *this; }
    MarkdownOptions& streaming(bool v=true)   { o_.streaming = v; return *this; }
    MarkdownOptions& compact(bool v=true)     { o_.compact = v; return *this; }
    const cui_markdown_opts& native() const   { return o_; }
private:
    cui_markdown_opts o_ = cui_markdown_opts();
};

/* Snapshot of cui_markdown_result: frame-memory strings are copied so the
 * result stays valid after paint(); applyTask writes the toggle back. */
class MarkdownResult {
public:
    MarkdownResult() : task_offset_(-1), task_line_(0), task_checked_(false), height_(0) {}
    static MarkdownResult from(const cui_markdown_result& r) {
        MarkdownResult out;
        out.link_ = r.link ? r.link : std::string();
        out.hovered_link_ = r.hovered_link ? r.hovered_link : std::string();
        out.task_offset_ = r.task_offset;
        out.task_line_ = r.task_line;
        out.task_checked_ = r.task_checked;
        out.height_ = r.height;
        out.native_ = r;
        return out;
    }
    /* Pass to a control that writes back into the result (e.g. chat bubble).
     * Call sync() afterwards to copy CUI's frame strings into owned storage. */
    cui_markdown_result& nativeRef() {
        native_.link = link_.empty() ? nullptr : link_.c_str();
        native_.hovered_link = hovered_link_.empty() ? nullptr : hovered_link_.c_str();
        native_.task_offset = task_offset_;
        native_.task_line = task_line_;
        native_.task_checked = task_checked_;
        native_.height = height_;
        return native_;
    }
    void sync() {
        link_ = native_.link ? native_.link : std::string();
        hovered_link_ = native_.hovered_link ? native_.hovered_link : std::string();
        task_offset_ = native_.task_offset;
        task_line_ = native_.task_line;
        task_checked_ = native_.task_checked;
        height_ = native_.height;
    }
    bool applyTask(std::string& text) const {
        cui_markdown_result r = cui_markdown_result();
        r.task_offset = task_offset_;
        r.task_line = task_line_;
        r.task_checked = task_checked_;
        return cui_markdown_apply_task(&text[0], &r);
    }
    bool hasLink() const { return !link_.empty(); }
    const std::string& link() const { return link_; }
    const std::string& hoveredLink() const { return hovered_link_; }
    int taskOffset() const { return task_offset_; }
    bool hasTask() const { return task_offset_ >= 0; }
    bool taskChecked() const { return task_checked_; }
    float height() const { return height_; }
private:
    std::string link_, hovered_link_;
    int task_offset_, task_line_;
    bool task_checked_;
    float height_;
    cui_markdown_result native_ = cui_markdown_result();
};

class CodeOptions {
public:
    CodeOptions& lang(std::string v)          { lang_ = std::move(v); return *this; }
    CodeOptions& title(std::string v)         { title_ = std::move(v); return *this; }
    CodeOptions& lineNumbers(bool v=true)     { o_.line_numbers = v; return *this; }
    CodeOptions& highlight(int from, int to)  { o_.highlight_from = from; o_.highlight_to = to; return *this; }
    CodeOptions& maxHeight(float v)           { o_.max_height = v; return *this; }
    CodeOptions& size(float v)                { o_.size = v; return *this; }
    CodeOptions& noHeader(bool v=true)        { o_.no_header = v; return *this; }
    const cui_code_opts& native() const {
        o_.lang = lang_.empty() ? nullptr : lang_.c_str();
        o_.title = title_.empty() ? nullptr : title_.c_str();
        return o_;
    }
private:
    mutable cui_code_opts o_ = cui_code_opts();
    std::string lang_, title_;
};

class TextMark {
public:
    TextMark(int start, int end, int color = 0) : start_(start), end_(end), color_(color) {}
    cui_text_mark native() const {
        cui_text_mark m = cui_text_mark();
        m.start = start_; m.end = end_; m.color = color_;
        return m;
    }
private:
    int start_, end_, color_;
};

class CodeEditorOptions {
public:
    CodeEditorOptions& lang(std::string v)       { lang_ = std::move(v); return *this; }
    CodeEditorOptions& width(Size v)             { o_.width = v.native(); return *this; }
    CodeEditorOptions& height(float v)           { o_.height = v; return *this; }
    CodeEditorOptions& size(float v)             { o_.size = v; return *this; }
    CodeEditorOptions& tabSize(int v)            { o_.tab_size = v; return *this; }
    CodeEditorOptions& useTabs(bool v=true)      { o_.use_tabs = v; return *this; }
    CodeEditorOptions& readOnly(bool v=true)     { o_.read_only = v; return *this; }
    CodeEditorOptions& noLineNumbers(bool v=true){ o_.no_line_numbers = v; return *this; }
    CodeEditorOptions& autofocus(bool v=true)    { o_.autofocus = v; return *this; }
    CodeEditorOptions& placeholder(std::string v){ placeholder_ = std::move(v); return *this; }
    CodeEditorOptions& marks(std::vector<TextMark> v) { marks_ = std::move(v); return *this; }
    const cui_code_editor_opts& native() const {
        o_.lang = lang_.empty() ? nullptr : lang_.c_str();
        o_.placeholder = placeholder_.empty() ? nullptr : placeholder_.c_str();
        marks_native_.clear();
        for (std::size_t i = 0; i < marks_.size(); ++i) marks_native_.push_back(marks_[i].native());
        o_.marks = marks_native_.empty() ? nullptr : &marks_native_[0];
        o_.mark_count = static_cast<int>(marks_native_.size());
        return o_;
    }
private:
    mutable cui_code_editor_opts o_ = cui_code_editor_opts();
    std::string lang_, placeholder_;
    std::vector<TextMark> marks_;
    mutable std::vector<cui_text_mark> marks_native_;
};

class CodeEditorResult {
public:
    CodeEditorResult() : changed(false), refused(false), focused(false), cursor(0), anchor(0),
        line(0), column(0), line_count(0), length(0), bracket(-1), bracket_match(-1),
        find_matches(0), find_index(0) {}
    static CodeEditorResult from(const cui_code_editor_result& r) {
        CodeEditorResult out;
        out.changed = r.changed; out.refused = r.refused; out.focused = r.focused;
        out.cursor = r.cursor; out.anchor = r.anchor; out.line = r.line; out.column = r.column;
        out.line_count = r.line_count; out.length = r.length;
        out.bracket = r.bracket; out.bracket_match = r.bracket_match;
        out.find_matches = r.find_matches; out.find_index = r.find_index;
        return out;
    }
    bool changed, refused, focused;
    int cursor, anchor, line, column, line_count, length, bracket, bracket_match;
    int find_matches, find_index;
};

class DiffOptions {
public:
    DiffOptions& mode(DiffMode v)          { o_.mode = detail::to_c(v); return *this; }
    DiffOptions& language(std::string v)   { language_ = std::move(v); return *this; }
    DiffOptions& oldTitle(std::string v)   { old_title_ = std::move(v); return *this; }
    DiffOptions& newTitle(std::string v)   { new_title_ = std::move(v); return *this; }
    DiffOptions& context(int v)            { o_.context = v; return *this; }
    DiffOptions& noFold(bool v=true)       { o_.no_fold = v; return *this; }
    DiffOptions& ignoreEol(bool v=true)    { o_.ignore_eol = v; return *this; }
    DiffOptions& splitMinWidth(float v)    { o_.split_min_width = v; return *this; }
    DiffOptions& width(Size v)             { o_.width = v.native(); return *this; }
    DiffOptions& height(float v)           { o_.height = v; return *this; }
    DiffOptions& size(float v)             { o_.size = v; return *this; }
    /* Copy out so the caller may set `current` without mutating the options. */
    cui_diff_opts native() const {
        cui_diff_opts o = o_;
        o.language = language_.empty() ? nullptr : language_.c_str();
        o.old_title = old_title_.empty() ? nullptr : old_title_.c_str();
        o.new_title = new_title_.empty() ? nullptr : new_title_.c_str();
        return o;
    }
private:
    cui_diff_opts o_ = cui_diff_opts();
    std::string language_, old_title_, new_title_;
};

class DiffResult {
public:
    DiffResult() : added(0), removed(0), changes(0), current(-1), current_changed(false),
        mode(CUI_DIFF_SPLIT), folds(0), hidden(0), recomputed(false), approximate(false) {}
    static DiffResult from(const cui_diff_result& r) {
        DiffResult out;
        out.added = r.added; out.removed = r.removed; out.changes = r.changes;
        out.current = r.current; out.current_changed = r.current_changed;
        out.mode = r.mode; out.folds = r.folds; out.hidden = r.hidden;
        out.recomputed = r.recomputed; out.approximate = r.approximate;
        return out;
    }
    int added, removed, changes, current;
    bool current_changed;
    cui_diff_mode mode;
    int folds, hidden;
    bool recomputed, approximate;
};

class DiffRow {
public:
    DiffRow() : kind(CUI_DIFF_ROW_SAME), old_line(-1), new_line(-1), change(-1), hidden(0) {}
    cui_diff_row_kind kind;
    int old_line, new_line, change, hidden;
};

class DiffHunk {
public:
    DiffHunk() : old_start(0), old_count(0), new_start(0), new_count(0) {}
    int old_start, old_count, new_start, new_count;
};

class DiffStats {
public:
    DiffStats() : added(0), removed(0), hunks(0), old_lines(0), new_lines(0), approximate(false) {}
    int added, removed, hunks, old_lines, new_lines;
    bool approximate;
};

class DiffRange {
public:
    DiffRange() : start(0), length(0) {}
    int start, length;
};

class InspectorOptions {
public:
    InspectorOptions& width(Size v)        { o_.width = v.native(); return *this; }
    InspectorOptions& labelWidth(float v)  { o_.label_width = v; return *this; }
    const cui_inspector_opts& native() const { return o_; }
private:
    cui_inspector_opts o_ = cui_inspector_opts();
};

class PropOptions {
public:
    PropOptions& range(float lo, float hi) { o_.min = lo; o_.max = hi; return *this; }
    PropOptions& step(float v)             { o_.step = v; return *this; }
    PropOptions& format(std::string v)     { format_ = std::move(v); return *this; }
    PropOptions& suffix(std::string v)     { suffix_ = std::move(v); return *this; }
    PropOptions& placeholder(std::string v){ placeholder_ = std::move(v); return *this; }
    PropOptions& tooltip(std::string v)    { tooltip_ = std::move(v); return *this; }
    PropOptions& disabled(bool v=true)     { o_.disabled = v; return *this; }
    PropOptions& checkbox(bool v=true)     { o_.checkbox = v; return *this; }
    const cui_prop_opts& native() const {
        o_.format = format_.empty() ? nullptr : format_.c_str();
        o_.suffix = suffix_.empty() ? nullptr : suffix_.c_str();
        o_.placeholder = placeholder_.empty() ? nullptr : placeholder_.c_str();
        o_.tooltip = tooltip_.empty() ? nullptr : tooltip_.c_str();
        return o_;
    }
private:
    mutable cui_prop_opts o_ = cui_prop_opts();
    std::string format_, suffix_, placeholder_, tooltip_;
};

class LogOptions {
public:
    LogOptions& width(Size v)        { o_.width = v.native(); return *this; }
    LogOptions& height(float v)      { o_.height = v; return *this; }
    LogOptions& timestamps(bool v=true) { o_.timestamps = v; return *this; }
    LogOptions& noToolbar(bool v=true)  { o_.no_toolbar = v; return *this; }
    LogOptions& size(float v)        { o_.size = v; return *this; }
    const cui_log_view_opts& native() const { return o_; }
private:
    cui_log_view_opts o_ = cui_log_view_opts();
};

class TerminalOptions {
public:
    TerminalOptions& width(Size v)   { o_.width = v.native(); return *this; }
    TerminalOptions& height(float v) { o_.height = v; return *this; }
    TerminalOptions& size(float v)   { o_.size = v; return *this; }
    TerminalOptions& prompt(std::string v) { prompt_ = std::move(v); return *this; }
    TerminalOptions& noInput(bool v=true){ o_.no_input = v; return *this; }
    const cui_terminal_opts& native() const {
        o_.prompt = prompt_.empty() ? nullptr : prompt_.c_str();
        return o_;
    }
private:
    mutable cui_terminal_opts o_ = cui_terminal_opts();
    std::string prompt_;
};

/* Snapshot of cui_terminal_result: the command string is frame memory. */
class TerminalResult {
public:
    TerminalResult() : interrupt_(false) {}
    static TerminalResult from(const cui_terminal_result& r) {
        TerminalResult out;
        out.command_ = r.command ? r.command : std::string();
        out.interrupt_ = r.interrupt;
        return out;
    }
    bool hasCommand() const { return !command_.empty(); }
    const std::string& command() const { return command_; }
    bool interrupt() const { return interrupt_; }
private:
    std::string command_;
    bool interrupt_;
};

class HexRange {
public:
    HexRange(size_t offset, size_t length, Tone tone, std::string label = std::string())
        : offset_(offset), length_(length), tone_(tone), label_(std::move(label)) {}
    cui_hex_range native() const {
        cui_hex_range r = cui_hex_range();
        r.offset = offset_; r.length = length_;
        r.tone = detail::to_c(tone_);
        r.label = label_.empty() ? nullptr : label_.c_str();
        return r;
    }
private:
    size_t offset_, length_;
    Tone tone_;
    std::string label_;
};

class HexSelection {
public:
    HexSelection() : start_(0), length_(0), cursor_(0) {}
    cui_hex_selection& nativeRef() { s_.start = start_; s_.length = length_; s_.cursor = cursor_; return s_; }
    void sync() { start_ = s_.start; length_ = s_.length; cursor_ = s_.cursor; }
    size_t start() const { return start_; }
    size_t length() const { return length_; }
    size_t cursor() const { return cursor_; }
    void select(size_t start, size_t length, size_t cursor) {
        start_ = start; length_ = length; cursor_ = cursor;
    }
private:
    cui_hex_selection s_ = cui_hex_selection();
    size_t start_, length_, cursor_;
};

class HexOptions {
public:
    HexOptions& width(Size v)        { o_.width = v.native(); return *this; }
    HexOptions& height(float v)      { o_.height = v; return *this; }
    HexOptions& base(uint64_t v)     { o_.base = v; return *this; }
    HexOptions& bytesPerRow(int v)   { o_.bytes_per_row = v; return *this; }
    HexOptions& ranges(std::vector<HexRange> v) { ranges_ = std::move(v); return *this; }
    HexOptions& edit(uint8_t* v)     { o_.edit = v; return *this; }
    HexOptions& noAscii(bool v=true) { o_.no_ascii = v; return *this; }
    HexOptions& noHeader(bool v=true){ o_.no_header = v; return *this; }
    HexOptions& size(float v)        { o_.size = v; return *this; }
    const cui_hex_view_opts& native() const {
        ranges_native_.clear();
        for (std::size_t i = 0; i < ranges_.size(); ++i) ranges_native_.push_back(ranges_[i].native());
        o_.ranges = ranges_native_.empty() ? nullptr : &ranges_native_[0];
        o_.range_count = static_cast<int>(ranges_native_.size());
        return o_;
    }
private:
    mutable cui_hex_view_opts o_ = cui_hex_view_opts();
    std::vector<HexRange> ranges_;
    mutable std::vector<cui_hex_range> ranges_native_;
};

class HexResult {
public:
    HexResult() : selection_changed_(false), edited_(false), edit_offset_(0),
        edit_length_(0), hovered_(-1), copied_(false) {}
    static HexResult from(const cui_hex_result& r) {
        HexResult out;
        out.selection_.select(r.selection.start, r.selection.length, r.selection.cursor);
        out.selection_changed_ = r.selection_changed;
        out.edited_ = r.edited; out.edit_offset_ = r.edit_offset; out.edit_length_ = r.edit_length;
        out.hovered_ = r.hovered; out.copied_ = r.copied;
        return out;
    }
    bool selectionChanged() const { return selection_changed_; }
    bool edited() const { return edited_; }
    size_t editOffset() const { return edit_offset_; }
    size_t editLength() const { return edit_length_; }
    int64_t hovered() const { return hovered_; }
    bool copied() const { return copied_; }
    const HexSelection& selection() const { return selection_; }
private:
    HexSelection selection_;
    bool selection_changed_, edited_;
    size_t edit_offset_, edit_length_;
    int64_t hovered_;
    bool copied_;
};

/* --------------------------------------------------------------------- */
/* Conversation / AI - chat, agents, sources, prompts                     */
/* --------------------------------------------------------------------- */

/* Chat message bubble. */
class ChatOptions {
public:
    ChatOptions& mine(bool v = true)       { o_.mine = v; return *this; }
    ChatOptions& author(std::string v)     { author_ = std::move(v); return *this; }
    ChatOptions& time(std::string v)       { time_ = std::move(v); return *this; }
    ChatOptions& status(std::string v)     { status_ = std::move(v); return *this; }
    ChatOptions& grouped(bool v = true)    { o_.grouped = v; return *this; }
    ChatOptions& lastInGroup(bool v = true){ o_.last_in_group = v; return *this; }
    ChatOptions& avatar(Texture v)         { avatar_ = v; return *this; }
    ChatOptions& markdown(bool v = true)   { o_.markdown = v; return *this; }
    ChatOptions& result(MarkdownResult* v) { o_.markdown_result = v ? &v->nativeRef() : nullptr; return *this; }
    const cui_chat_opts& native() const {
        o_.author = author_.empty() ? nullptr : author_.c_str();
        o_.time = time_.empty() ? nullptr : time_.c_str();
        o_.status = status_.empty() ? nullptr : status_.c_str();
        o_.avatar = avatar_.native();
        return o_;
    }
private:
    mutable cui_chat_opts o_ = cui_chat_opts();
    std::string author_, time_, status_;
    Texture avatar_;
};

/* Comment with replies. */
class CommentOptions {
public:
    CommentOptions& time(std::string v)   { time_ = std::move(v); return *this; }
    CommentOptions& depth(int v)          { o_.depth = v; return *this; }
    CommentOptions& likes(int* v)         { o_.likes = v; return *this; }
    CommentOptions& liked(bool* v)        { o_.liked = v; return *this; }
    CommentOptions& edited(bool v = true) { o_.edited = v; return *this; }
    CommentOptions& badge(std::string v)  { badge_ = std::move(v); return *this; }
    const cui_comment_opts& native() const {
        o_.time = time_.empty() ? nullptr : time_.c_str();
        o_.badge = badge_.empty() ? nullptr : badge_.c_str();
        return o_;
    }
private:
    mutable cui_comment_opts o_ = cui_comment_opts();
    std::string time_, badge_;
};

/* Presence: overlapping avatars. */
class PresenceUser {
public:
    PresenceUser(std::string name, Color color = Color::accent(),
                 Texture avatar = Texture(), bool idle = false)
        : name_(std::move(name)), color_(color), avatar_(avatar), idle_(idle) {}
    cui_presence_user native() const {
        cui_presence_user u = cui_presence_user();
        u.name = name_.c_str();
        u.color = color_.native();
        u.avatar = avatar_.native();
        u.idle = idle_;
        return u;
    }
private:
    std::string name_;
    Color color_;
    Texture avatar_;
    bool idle_;
};

/* Model folding panel for reasoning/thinking. */
class ReasoningOptions {
public:
    ReasoningOptions& thinking(bool v = true) { o_.thinking = v; return *this; }
    ReasoningOptions& seconds(float v)        { o_.seconds = v; return *this; }
    ReasoningOptions& title(std::string v)    { title_ = std::move(v); return *this; }
    const cui_reasoning_opts& native() const {
        o_.title = title_.empty() ? nullptr : title_.c_str();
        return o_;
    }
private:
    mutable cui_reasoning_opts o_ = cui_reasoning_opts();
    std::string title_;
};

/* Tool call row. */
class ToolCallOptions {
public:
    ToolCallOptions& status(TaskStatus v)  { o_.status = detail::to_c(v); return *this; }
    ToolCallOptions& icon(std::string v)   { icon_ = std::move(v); return *this; }
    ToolCallOptions& detail(std::string v) { detail_ = std::move(v); return *this; }
    ToolCallOptions& input(std::string v)  { input_ = std::move(v); return *this; }
    ToolCallOptions& output(std::string v) { output_ = std::move(v); return *this; }
    ToolCallOptions& seconds(float v)      { o_.seconds = v; return *this; }
    const cui_tool_call_opts& native() const {
        o_.icon = icon_.empty() ? nullptr : icon_.c_str();
        o_.detail = detail_.empty() ? nullptr : detail_.c_str();
        o_.input = input_.empty() ? nullptr : input_.c_str();
        o_.output = output_.empty() ? nullptr : output_.c_str();
        return o_;
    }
private:
    mutable cui_tool_call_opts o_ = cui_tool_call_opts();
    std::string icon_, detail_, input_, output_;
};

/* One step of an agent plan. */
class PlanStep {
public:
    PlanStep(std::string title, TaskStatus status = TaskStatus::Pending,
             std::string detail = std::string())
        : title_(std::move(title)), detail_(std::move(detail)), status_(status) {}
    cui_plan_step native() const {
        cui_plan_step s = cui_plan_step();
        s.title = title_.c_str();
        s.detail = detail_.empty() ? nullptr : detail_.c_str();
        s.status = detail::to_c(status_);
        return s;
    }
private:
    std::string title_, detail_;
    TaskStatus status_;
};

class AgentPlanOptions {
public:
    AgentPlanOptions& title(std::string v) { title_ = std::move(v); return *this; }
    const cui_agent_plan_opts& native() const {
        o_.title = title_.empty() ? nullptr : title_.c_str();
        return o_;
    }
private:
    mutable cui_agent_plan_opts o_ = cui_agent_plan_opts();
    std::string title_;
};

class AgentStatusOptions {
public:
    AgentStatusOptions& status(TaskStatus v) { o_.status = detail::to_c(v); return *this; }
    AgentStatusOptions& seconds(float v)     { o_.seconds = v; return *this; }
    AgentStatusOptions& icon(std::string v)  { icon_ = std::move(v); return *this; }
    const cui_agent_status_opts& native() const {
        o_.icon = icon_.empty() ? nullptr : icon_.c_str();
        return o_;
    }
private:
    mutable cui_agent_status_opts o_ = cui_agent_status_opts();
    std::string icon_;
};

/* A source card / citation target. */
class Source {
public:
    Source(std::string url, std::string title = std::string(), std::string snippet = std::string())
        : title_(std::move(title)), url_(std::move(url)), snippet_(std::move(snippet)) {}
    cui_source native() const {
        cui_source s = cui_source();
        s.title = title_.empty() ? nullptr : title_.c_str();
        s.url = url_.c_str();
        s.snippet = snippet_.empty() ? nullptr : snippet_.c_str();
        return s;
    }
private:
    std::string title_, url_, snippet_;
};

class ContextOptions {
public:
    ContextOptions& parts(std::vector<VizItem> v) { parts_ = std::move(v); return *this; }
    ContextOptions& unit(std::string v)           { unit_ = std::move(v); return *this; }
    const cui_context_opts& native() const {
        natives_.clear();
        for (std::size_t i = 0; i < parts_.size(); ++i) natives_.push_back(parts_[i].native());
        o_.parts = natives_.empty() ? nullptr : &natives_[0];
        o_.part_count = static_cast<int>(natives_.size());
        o_.unit = unit_.empty() ? nullptr : unit_.c_str();
        return o_;
    }
private:
    mutable cui_context_opts o_ = cui_context_opts();
    mutable std::vector<cui_viz_item> natives_;
    std::vector<VizItem> parts_;
    std::string unit_;
};

class ResponseActionsOptions {
public:
    ResponseActionsOptions& copyText(std::string v) { copy_ = std::move(v); return *this; }
    ResponseActionsOptions& vote(int* v)            { o_.vote = v; return *this; }
    ResponseActionsOptions& noRegenerate(bool v=true){ o_.no_regenerate = v; return *this; }
    ResponseActionsOptions& noShare(bool v=true)    { o_.no_share = v; return *this; }
    const cui_response_actions_opts& native() const {
        o_.copy_text = copy_.empty() ? nullptr : copy_.c_str();
        return o_;
    }
private:
    mutable cui_response_actions_opts o_ = cui_response_actions_opts();
    std::string copy_;
};

class PromptSuggestion {
public:
    PromptSuggestion(std::string title, std::string icon = std::string(),
                     std::string detail = std::string())
        : icon_(std::move(icon)), title_(std::move(title)), detail_(std::move(detail)) {}
    cui_prompt_suggestion native() const {
        cui_prompt_suggestion s = cui_prompt_suggestion();
        s.icon = icon_.empty() ? nullptr : icon_.c_str();
        s.title = title_.c_str();
        s.detail = detail_.empty() ? nullptr : detail_.c_str();
        return s;
    }
private:
    std::string icon_, title_, detail_;
};

class PromptSuggestionsOptions {
public:
    PromptSuggestionsOptions& columns(int v) { o_.columns = v; return *this; }
    const cui_prompt_suggestions_opts& native() const { return o_; }
private:
    cui_prompt_suggestions_opts o_ = cui_prompt_suggestions_opts();
};

class Model {
public:
    Model(std::string name, std::string detail = std::string(),
          std::string badge = std::string(), std::string icon = std::string())
        : name_(std::move(name)), detail_(std::move(detail)),
          badge_(std::move(badge)), icon_(std::move(icon)) {}
    cui_model native() const {
        cui_model m = cui_model();
        m.name = name_.c_str();
        m.detail = detail_.empty() ? nullptr : detail_.c_str();
        m.badge = badge_.empty() ? nullptr : badge_.c_str();
        m.icon = icon_.empty() ? nullptr : icon_.c_str();
        return m;
    }
private:
    std::string name_, detail_, badge_, icon_;
};

class ModelPickerOptions {
public:
    ModelPickerOptions& ghost(bool v = true)       { o_.ghost = v; return *this; }
    ModelPickerOptions& placement(Placement v)     { o_.placement = detail::to_c(v); return *this; }
    const cui_model_picker_opts& native() const { return o_; }
private:
    cui_model_picker_opts o_ = cui_model_picker_opts();
};

/* Chat composer state: stable, owned text buffer + attachment/model state. */
class ComposerBuffer {
public:
    explicit ComposerBuffer(std::string initial = std::string(), int capacity = 4096)
        : cap_(capacity > 8 ? static_cast<std::size_t>(capacity) : 4096),
          buf_(cap_, 0), removed_(-1), model_(0) {
        for (std::size_t i = 0; i < initial.size() && i + 1 < cap_; ++i) buf_[i] = initial[i];
    }
    char* data() { return &buf_[0]; }
    std::size_t capacity() const { return cap_; }
    std::string text() const { return std::string(&buf_[0]); }
    void setText(const std::string& v) {
        std::size_t n = v.size() < cap_ - 1 ? v.size() : cap_ - 1;
        std::copy(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(n), buf_.begin());
        buf_[n] = 0;
    }
    int removed() const { return removed_; }
    int model() const { return model_; }
    void setModel(int v) { model_ = v; }
    int* modelPtr() { return &model_; }
    int* removedPtr() { return &removed_; }
private:
    std::size_t cap_;
    std::vector<char> buf_;
    int removed_, model_;
};

class ComposerOptions {
public:
    ComposerOptions& placeholder(std::string v)  { placeholder_ = std::move(v); return *this; }
    ComposerOptions& busy(bool v = true)         { o_.busy = v; return *this; }
    ComposerOptions& attachments(std::vector<std::string> v) { attachments_ = std::move(v); return *this; }
    ComposerOptions& models(std::vector<Model> v) { models_ = std::move(v); return *this; }
    ComposerOptions& maxLines(int v)             { o_.max_lines = v; return *this; }
    ComposerOptions& width(Size v)               { o_.width = v.native(); return *this; }
    const cui_composer_opts& native(ComposerBuffer* state) const {
        att_ptrs_ = detail::cStringArray(attachments_);
        model_natives_.clear();
        for (std::size_t i = 0; i < models_.size(); ++i) model_natives_.push_back(models_[i].native());
        o_.placeholder = placeholder_.empty() ? nullptr : placeholder_.c_str();
        o_.attachments = att_ptrs_.empty() ? nullptr : &att_ptrs_[0];
        o_.attachment_count = static_cast<int>(att_ptrs_.size());
        o_.removed = state ? state->removedPtr() : nullptr;
        o_.models = model_natives_.empty() ? nullptr : &model_natives_[0];
        o_.model_count = static_cast<int>(model_natives_.size());
        o_.model = state ? state->modelPtr() : nullptr;
        return o_;
    }
private:
    mutable cui_composer_opts o_ = cui_composer_opts();
    mutable std::vector<const char*> att_ptrs_;
    mutable std::vector<cui_model> model_natives_;
    std::string placeholder_;
    std::vector<std::string> attachments_;
    std::vector<Model> models_;
};

class VoiceOrbOptions {
public:
    VoiceOrbOptions& size(float v)  { o_.size = v; return *this; }
    VoiceOrbOptions& color(Color v) { o_.color = v.native(); return *this; }
    const cui_voice_orb_opts& native() const { return o_; }
private:
    cui_voice_orb_opts o_ = cui_voice_orb_opts();
};

/* --------------------------------------------------------------------- */
/* Data grid & file dialogs                                               */
/* --------------------------------------------------------------------- */

/* A column of a data grid / tree table. */
class GridColumn {
public:
    GridColumn(std::string title, float width = 150.0f,
               TextAlign align = TextAlign::Start,
               bool sortable = false, bool fixed = false, int priority = 0)
        : title_(std::move(title)), width_(width), align_(align),
          sortable_(sortable), fixed_(fixed), priority_(priority) {}
    cui_grid_column native() const {
        cui_grid_column c = cui_grid_column();
        c.title = title_.c_str();
        c.width = width_;
        c.align = detail::to_c(align_);
        c.sortable = sortable_;
        c.fixed = fixed_;
        c.priority = priority_;
        return c;
    }
private:
    std::string title_;
    float width_;
    TextAlign align_;
    bool sortable_, fixed_;
    int priority_;
};

/* Mutable sort state shared with a grid/tree table header. */
class SortState {
public:
    SortState() : column_(-1), descending_(false) {}
    explicit SortState(cui_table_sort s) : column_(s.column), descending_(s.descending) {}
    cui_table_sort native() const {
        cui_table_sort s = cui_table_sort();
        s.column = column_;
        s.descending = descending_;
        return s;
    }
    void set(int column, bool descending) { column_ = column; descending_ = descending; }
    int column() const { return column_; }
    bool descending() const { return descending_; }
private:
    int column_;
    bool descending_;
};

class GridOptions {
public:
    GridOptions& width(Size v)       { o_.width = v.native(); return *this; }
    GridOptions& height(Size v)      { o_.height = v.native(); return *this; }
    GridOptions& rowHeight(float v)  { o_.row_height = v; return *this; }
    GridOptions& striped(bool v=true){ o_.striped = v; return *this; }
    GridOptions& hideCheckboxes(bool v=true) { o_.hide_checkboxes = v; return *this; }
    /* State pointers are wired by the DataGrid widget, not by callers. */
    const cui_grid_opts& native() const { return o_; }
private:
    mutable cui_grid_opts o_ = cui_grid_opts();
};

class TreeCellOptions {
public:
    TreeCellOptions& icon(std::string v) { icon_ = std::move(v); return *this; }
    const char* icon() const { return icon_.empty() ? nullptr : icon_.c_str(); }
private:
    std::string icon_;
};

/* One filter field of a FilterBar; options share a 32-bit mask. */
class FilterField {
public:
    FilterField(std::string name, std::vector<std::string> options, std::string icon = std::string())
        : name_(std::move(name)), icon_(std::move(icon)), options_(std::move(options)) {}
    cui_filter_field native() const {
        cui_filter_field f = cui_filter_field();
        f.name = name_.c_str();
        f.icon = icon_.empty() ? nullptr : icon_.c_str();
        ptrs_ = detail::cStringArray(options_);
        if (ptrs_.size() > 32) ptrs_.resize(32);
        f.options = ptrs_.empty() ? nullptr : &ptrs_[0];
        f.option_count = static_cast<int>(ptrs_.size());
        return f;
    }
private:
    std::string name_, icon_;
    std::vector<std::string> options_;
    mutable std::vector<const char*> ptrs_;
};

/* A node in the flat, index-linked tree of a TreeTable. */
class TreeTableNode {
public:
    TreeTableNode(int parent = -1, int first_child = -1, int next_sibling = -1,
             bool has_children = false, bool open = false,
             bool selected = false, bool loading = false)
        : parent_(parent), first_child_(first_child), next_sibling_(next_sibling),
          flags_(0) {
        if (has_children) flags_ |= CUI_TREE_HAS_CHILDREN;
        if (open)         flags_ |= CUI_TREE_OPEN;
        if (selected)     flags_ |= CUI_TREE_SELECTED;
        if (loading)      flags_ |= CUI_TREE_LOADING;
    }
    explicit TreeTableNode(cui_tree_node n)
        : parent_(n.parent), first_child_(n.first_child),
          next_sibling_(n.next_sibling), flags_(n.flags) {}
    cui_tree_node native() const {
        cui_tree_node n = cui_tree_node();
        n.parent = parent_;
        n.first_child = first_child_;
        n.next_sibling = next_sibling_;
        n.flags = flags_;
        return n;
    }
    void setHasChildren(bool v) { setFlag(CUI_TREE_HAS_CHILDREN, v); }
    void setOpen(bool v)        { setFlag(CUI_TREE_OPEN, v); }
    void setSelected(bool v)    { setFlag(CUI_TREE_SELECTED, v); }
    void setLoading(bool v)     { setFlag(CUI_TREE_LOADING, v); }
    bool hasChildren() const { return (flags_ & CUI_TREE_HAS_CHILDREN) != 0; }
    bool isOpen() const      { return (flags_ & CUI_TREE_OPEN) != 0; }
    bool isSelected() const  { return (flags_ & CUI_TREE_SELECTED) != 0; }
    bool isLoading() const   { return (flags_ & CUI_TREE_LOADING) != 0; }
    int parent() const       { return parent_; }
private:
    void setFlag(uint32_t f, bool v) { if (v) flags_ |= f; else flags_ &= ~f; }
    int parent_, first_child_, next_sibling_;
    uint32_t flags_;
};

class TreeTableOptions {
public:
    TreeTableOptions& width(Size v)      { o_.width = v.native(); return *this; }
    TreeTableOptions& height(Size v)     { o_.height = v.native(); return *this; }
    TreeTableOptions& rowHeight(float v) { o_.row_height = v; return *this; }
    TreeTableOptions& root(int v)        { o_.root = v; return *this; }
    TreeTableOptions& guides(bool v=true){ o_.guides = v; return *this; }
    const cui_tree_table_opts& native() const { return o_; }
private:
    cui_tree_table_opts o_ = cui_tree_table_opts();
};

/* Snapshot of tree-table events; `load` indices are copied so they stay
 * valid after paint(). */
class TreeTableEvents {
public:
    TreeTableEvents() : activated_(-1), expanded_(-1), collapsed_(-1),
                        selection_changed_(false), sort_changed_(false) {}
    static TreeTableEvents from(const cui_tree_table_events& e) {
        TreeTableEvents out;
        out.activated_ = e.activated;
        out.expanded_ = e.expanded;
        out.collapsed_ = e.collapsed;
        out.selection_changed_ = e.selection_changed;
        out.sort_changed_ = e.sort_changed;
        for (int i = 0; i < e.load_count; ++i) out.load_.push_back(e.load[i]);
        return out;
    }
    int activated() const { return activated_; }
    int expanded() const { return expanded_; }
    int collapsed() const { return collapsed_; }
    bool selectionChanged() const { return selection_changed_; }
    bool sortChanged() const { return sort_changed_; }
    const std::vector<int>& load() const { return load_; }
private:
    int activated_, expanded_, collapsed_;
    bool selection_changed_, sort_changed_;
    std::vector<int> load_;
};

class PathBarOptions {
public:
    PathBarOptions& icon(std::string v)        { icon_ = std::move(v); return *this; }
    PathBarOptions& text(std::string v)        { text_ = std::move(v); return *this; }
    PathBarOptions& placeholder(std::string v) { placeholder_ = std::move(v); return *this; }
    PathBarOptions& size(ControlSize v)        { o_.size = detail::to_c(v); return *this; }
    PathBarOptions& width(Size v)              { o_.width = v.native(); return *this; }
    PathBarOptions& menus(bool v=true)         { o_.menus = v; return *this; }
    PathBarOptions& noEdit(bool v=true)        { o_.no_edit = v; return *this; }
    const cui_path_bar_opts& native() const {
        o_.icon = icon_.empty() ? nullptr : icon_.c_str();
        o_.text = text_.empty() ? nullptr : text_.c_str();
        o_.placeholder = placeholder_.empty() ? nullptr : placeholder_.c_str();
        return o_;
    }
private:
    mutable cui_path_bar_opts o_ = cui_path_bar_opts();
    std::string icon_, text_, placeholder_;
};

/* Snapshot of path-bar result (the submitted string is frame memory). */
class PathBarResult {
public:
    PathBarResult() : clicked_(-1), editing_(false) {}
    static PathBarResult from(const cui_path_bar_result& r) {
        PathBarResult out;
        out.clicked_ = r.clicked;
        out.submitted_ = r.submitted ? r.submitted : std::string();
        out.editing_ = r.editing;
        return out;
    }
    int clicked() const { return clicked_; }
    bool hasSubmitted() const { return !submitted_.empty(); }
    const std::string& submitted() const { return submitted_; }
    bool editing() const { return editing_; }
private:
    int clicked_;
    std::string submitted_;
    bool editing_;
};

class FileBrowserOptions {
public:
    FileBrowserOptions& width(Size v)      { o_.width = v.native(); return *this; }
    FileBrowserOptions& height(Size v)     { o_.height = v.native(); return *this; }
    FileBrowserOptions& filter(std::string v) { filter_ = std::move(v); return *this; }
    FileBrowserOptions& foldersOnly(bool v=true) { o_.folders_only = v; return *this; }
    FileBrowserOptions& hidden(bool v=true){ o_.hidden = v; return *this; }
    FileBrowserOptions& noPlaces(bool v=true) { o_.no_places = v; return *this; }
    FileBrowserOptions& places(std::vector<std::string> v) { places_ = std::move(v); return *this; }
    FileBrowserOptions& maxEntries(int v) { o_.max_entries = v; return *this; }
    const cui_file_browser_opts& native() const {
        o_.filter = filter_.empty() ? nullptr : filter_.c_str();
        place_ptrs_ = detail::cStringArray(places_);
        if (place_ptrs_.size() > 6) place_ptrs_.resize(6);
        o_.places = place_ptrs_.empty() ? nullptr : &place_ptrs_[0];
        o_.place_count = static_cast<int>(place_ptrs_.size());
        return o_;
    }
private:
    mutable cui_file_browser_opts o_ = cui_file_browser_opts();
    mutable std::vector<const char*> place_ptrs_;
    std::string filter_;
    std::vector<std::string> places_;
};

/* Snapshot of the browser result: picked/selected paths are frame memory. */
class FileBrowserResult {
public:
    FileBrowserResult() : navigated_(false), error_(false) {}
    static FileBrowserResult from(const cui_file_browser_result& r) {
        FileBrowserResult out;
        out.picked_ = r.picked ? r.picked : std::string();
        out.selected_ = r.selected ? r.selected : std::string();
        out.navigated_ = r.navigated;
        out.error_ = r.error;
        return out;
    }
    bool hasPicked() const { return !picked_.empty(); }
    const std::string& picked() const { return picked_; }
    bool hasSelected() const { return !selected_.empty(); }
    const std::string& selected() const { return selected_; }
    bool navigated() const { return navigated_; }
    bool error() const { return error_; }
private:
    std::string picked_, selected_;
    bool navigated_, error_;
};

class FilePickerOptions {
public:
    FilePickerOptions& title(std::string v)        { title_ = std::move(v); return *this; }
    FilePickerOptions& save(bool v=true)           { o_.save = v; return *this; }
    FilePickerOptions& folders(bool v=true)        { o_.folders = v; return *this; }
    FilePickerOptions& start(std::string v)        { start_ = std::move(v); return *this; }
    FilePickerOptions& name(std::string v)         { name_ = std::move(v); return *this; }
    FilePickerOptions& filter(std::string v)       { filter_ = std::move(v); return *this; }
    FilePickerOptions& filterLabel(std::string v)  { filter_label_ = std::move(v); return *this; }
    const cui_file_picker_opts& native() const {
        o_.title = title_.empty() ? nullptr : title_.c_str();
        o_.start = start_.empty() ? nullptr : start_.c_str();
        o_.name = name_.empty() ? nullptr : name_.c_str();
        o_.filter = filter_.empty() ? nullptr : filter_.c_str();
        o_.filter_label = filter_label_.empty() ? nullptr : filter_label_.c_str();
        return o_;
    }
private:
    mutable cui_file_picker_opts o_ = cui_file_picker_opts();
    std::string title_, start_, name_, filter_, filter_label_;
};

/* --------------------------------------------------------------------- */
/* Planning & scheduling category                                         */
/* --------------------------------------------------------------------- */

/* Result of dragging a Kanban card: which card landed where. */
class KanbanMove {
public:
    KanbanMove() : m_() {}
    KanbanMove(int card, int from_column, int to_column, int to_index) : m_() {
        m_.card = card; m_.from_column = from_column;
        m_.to_column = to_column; m_.to_index = to_index;
    }
    explicit KanbanMove(const cui_kanban_move& m) : m_(m) {}
    int card() const       { return m_.card; }
    int fromColumn() const { return m_.from_column; }
    int toColumn() const   { return m_.to_column; }
    int toIndex() const    { return m_.to_index; }
    const cui_kanban_move& native() const { return m_; }
private:
    cui_kanban_move m_;
};

class KanbanColumnOptions {
public:
    KanbanColumnOptions& dot(Color v) { dot_ = v; has_dot_ = true; return *this; }
    KanbanColumnOptions& limit(int v) { o_.limit = v; return *this; }
    KanbanColumnOptions& width(float v) { o_.width = v; return *this; }
    const cui_kanban_column_opts& native() const {
        o_.dot = has_dot_ ? dot_.native() : cui_color();
        return o_;
    }
private:
    mutable cui_kanban_column_opts o_ = cui_kanban_column_opts();
    Color dot_;
    bool has_dot_ = false;
};

/* A week-calendar event. CUI writes back day/start/end when dragged. */
class CalEvent {
public:
    CalEvent() : e_() { sync(); }
    CalEvent(std::string title, int day, float start, float end,
             std::string detail = std::string(), Tone tone = Tone::Accent)
        : e_(), title_(std::move(title)), detail_(std::move(detail)) {
        e_.day = day; e_.start = start; e_.end = end; e_.tone = detail::to_c(tone);
        sync();
    }
    void sync() {
        e_.title = title_.empty() ? nullptr : title_.c_str();
        e_.detail = detail_.empty() ? nullptr : detail_.c_str();
    }
    /* Copy CUI's edits back into this C++ object after a frame. */
    void readBack() {
        day_ = e_.day; start_ = e_.start; end_ = e_.end;
    }
    const std::string& title() const { return title_; }
    const std::string& detail() const { return detail_; }
    int day() const   { return day_; }
    float start() const { return start_; }
    float end() const   { return end_; }
    void setDay(int v) { day_ = v; e_.day = v; }
    void setRange(float s, float e) { start_ = s; end_ = e; e_.start = s; e_.end = e; }
    cui_cal_event& nativeRef() { sync(); return e_; }
    const cui_cal_event& native() const { return e_; }
private:
    mutable cui_cal_event e_;
    std::string title_, detail_;
    int day_ = 0;
    float start_ = 0, end_ = 0;
};

class WeekOptions {
public:
    WeekOptions& startHour(float v)  { o_.start_hour = v; return *this; }
    WeekOptions& endHour(float v)    { o_.end_hour = v; return *this; }
    WeekOptions& hourHeight(float v) { o_.hour_height = v; return *this; }
    WeekOptions& height(Size v)      { o_.height = v.native(); return *this; }
    WeekOptions& readOnly(bool v=true){ o_.read_only = v; return *this; }
    const cui_week_opts& native() const { return o_; }
private:
    cui_week_opts o_ = cui_week_opts();
};

/* A Gantt task. CUI writes back start/end when the bar is dragged/resized. */
class GanttTask {
public:
    GanttTask() : t_() { sync(); }
    GanttTask(std::string name, int start, int end, float progress = 0.0f,
              std::string owner = std::string(), Tone tone = Tone::Accent,
              int depends_on = -1, bool milestone = false)
        : t_(), name_(std::move(name)), owner_(std::move(owner)) {
        t_.start = start; t_.end = end; t_.progress = progress;
        t_.tone = detail::to_c(tone); t_.depends_on = depends_on; t_.milestone = milestone;
        sync();
    }
    void sync() {
        t_.name = name_.empty() ? nullptr : name_.c_str();
        t_.owner = owner_.empty() ? nullptr : owner_.c_str();
    }
    void readBack() { start_ = t_.start; end_ = t_.end; }
    const std::string& name() const { return name_; }
    int start() const { return start_; }
    int end() const   { return end_; }
    void setRange(int s, int e) { start_ = s; end_ = e; t_.start = s; t_.end = e; }
    cui_gantt_task& nativeRef() { sync(); return t_; }
    const cui_gantt_task& native() const { return t_; }
private:
    mutable cui_gantt_task t_;
    std::string name_, owner_;
    int start_ = 0, end_ = 0;
};

class GanttOptions {
public:
    GanttOptions& dayWidth(float v)  { o_.day_width = v; return *this; }
    GanttOptions& rowHeight(float v) { o_.row_height = v; return *this; }
    GanttOptions& height(Size v)     { o_.height = v.native(); return *this; }
    GanttOptions& today(int v)       { o_.today = v; return *this; }
    GanttOptions& readOnly(bool v=true){ o_.read_only = v; return *this; }
    const cui_gantt_opts& native() const { return o_; }
private:
    cui_gantt_opts o_ = cui_gantt_opts();
};

/* A checklist step. CUI writes back `done` when the circle is clicked. */
class CheckStep {
public:
    CheckStep() : s_() { sync(); }
    CheckStep(std::string title, std::string description = std::string(),
              std::string action = std::string(), bool done = false)
        : s_(), title_(std::move(title)), description_(std::move(description)),
          action_(std::move(action)) {
        s_.done = done; done_ = done; sync();
    }
    void sync() {
        s_.title = title_.empty() ? nullptr : title_.c_str();
        s_.description = description_.empty() ? nullptr : description_.c_str();
        s_.action = action_.empty() ? nullptr : action_.c_str();
    }
    void readBack() { done_ = s_.done; }
    const std::string& title() const { return title_; }
    bool done() const { return done_; }
    void setDone(bool v) { done_ = v; s_.done = v; }
    cui_check_step& nativeRef() { sync(); return s_; }
    const cui_check_step& native() const { return s_; }
private:
    mutable cui_check_step s_;
    std::string title_, description_, action_;
    bool done_ = false;
};

class ChecklistOptions {
public:
    ChecklistOptions& title(std::string v)       { title_ = std::move(v); return *this; }
    ChecklistOptions& description(std::string v) { desc_ = std::move(v); return *this; }
    const cui_checklist_opts& native() const {
        o_.title = title_.empty() ? nullptr : title_.c_str();
        o_.description = desc_.empty() ? nullptr : desc_.c_str();
        return o_;
    }
private:
    mutable cui_checklist_opts o_ = cui_checklist_opts();
    std::string title_, desc_;
};

class ScheduleOptions {
public:
    ScheduleOptions& width(Size v)     { o_.width = v.native(); return *this; }
    ScheduleOptions& now(std::int64_t v){ o_.now = v; return *this; }
    ScheduleOptions& utc(bool v=true)  { o_.utc = v; return *this; }
    ScheduleOptions& nextCount(int v)  { o_.next_count = v; return *this; }
    const cui_schedule_opts& native() const { return o_; }
private:
    cui_schedule_opts o_ = cui_schedule_opts();
};

/* Result of a schedule-picker frame (frame-memory strings are not exposed). */
class ScheduleResult {
public:
    ScheduleResult() : changed_(false), valid_(false), next_(0) {}
    explicit ScheduleResult(const cui_schedule_result& r)
        : changed_(r.changed), valid_(r.valid), next_(r.next) {}
    bool changed() const { return changed_; }
    bool valid() const   { return valid_; }
    std::int64_t next() const { return next_; }
private:
    bool changed_, valid_;
    std::int64_t next_;
};

class CountdownOptions {
public:
    CountdownOptions& hideDays(bool v=true) { o_.hide_days = v; return *this; }
    CountdownOptions& compact(bool v=true)  { o_.compact = v; return *this; }
    const cui_countdown_opts& native() const { return o_; }
private:
    cui_countdown_opts o_ = cui_countdown_opts();
};

class CounterOptions {
public:
    CounterOptions& format(std::string v) { format_ = std::move(v); return *this; }
    CounterOptions& size(float v)         { o_.size = v; return *this; }
    CounterOptions& font(FontRole v)      { o_.font = detail::to_c(v); return *this; }
    CounterOptions& color(Color v)        { color_ = v; has_color_ = true; return *this; }
    CounterOptions& groupThousands(bool v=true) { o_.group_thousands = v; return *this; }
    const cui_counter_opts& native() const {
        o_.format = format_.empty() ? nullptr : format_.c_str();
        o_.color = has_color_ ? color_.native() : cui_color();
        return o_;
    }
private:
    mutable cui_counter_opts o_ = cui_counter_opts();
    std::string format_;
    Color color_;
    bool has_color_ = false;
};

class TickerItem {
public:
    TickerItem() : i_() { sync(); }
    TickerItem(std::string label, std::string value, float delta = 0.0f,
               bool lower_is_better = false)
        : i_(), label_(std::move(label)), value_(std::move(value)) {
        i_.delta = delta; i_.lower_is_better = lower_is_better; sync();
    }
    void sync() {
        i_.label = label_.empty() ? nullptr : label_.c_str();
        i_.value = value_.empty() ? nullptr : value_.c_str();
    }
    const std::string& label() const { return label_; }
    cui_ticker_item& nativeRef() { sync(); return i_; }
    const cui_ticker_item& native() const { return i_; }
private:
    mutable cui_ticker_item i_;
    std::string label_, value_;
};

class TickerOptions {
public:
    TickerOptions& speed(float v)  { o_.speed = v; return *this; }
    TickerOptions& height(float v) { o_.height = v; return *this; }
    const cui_ticker_opts& native() const { return o_; }
private:
    cui_ticker_opts o_ = cui_ticker_opts();
};

/* --------------------------------------------------------------------- */
/* App chrome - toolbar / status bar / doc tabs / dock / theme            */
/* --------------------------------------------------------------------- */

class ToolbarOptions {
public:
    ToolbarOptions& noBorder(bool v = true) { o_.no_border = v; return *this; }
    const cui_toolbar_opts& native() const { return o_; }
private:
    cui_toolbar_opts o_ = cui_toolbar_opts();
};

/* One toolbar tool. `toggle` is an external stable bool pointer; when set,
 * the button becomes a pressable toggle CUI flips on click. */
class ToolOptions {
public:
    ToolOptions& label(std::string v)    { label_ = std::move(v); return *this; }
    ToolOptions& tooltip(std::string v)  { tooltip_ = std::move(v); return *this; }
    ToolOptions& shortcut(std::string v) { shortcut_ = std::move(v); return *this; }
    ToolOptions& toggle(bool* v)         { toggle_ = v; return *this; }
    ToolOptions& disabled(bool v = true) { o_.disabled = v; return *this; }
    ToolOptions& tone(Tone v)            { o_.tone = detail::to_c(v); return *this; }
    const cui_tool_opts& native() const {
        o_.label    = label_.empty()    ? nullptr : label_.c_str();
        o_.tooltip  = tooltip_.empty()  ? nullptr : tooltip_.c_str();
        o_.shortcut = shortcut_.empty() ? nullptr : shortcut_.c_str();
        o_.toggle   = toggle_;
        return o_;
    }
private:
    mutable cui_tool_opts o_ = cui_tool_opts();
    std::string label_, tooltip_, shortcut_;
    bool* toggle_ = nullptr;
};

class StatusBarOptions {
public:
    StatusBarOptions& noBorder(bool v = true) { o_.no_border = v; return *this; }
    const cui_status_bar_opts& native() const { return o_; }
private:
    cui_status_bar_opts o_ = cui_status_bar_opts();
};

class StatusItemOptions {
public:
    StatusItemOptions& icon(std::string v)   { icon_ = std::move(v); return *this; }
    StatusItemOptions& tooltip(std::string v){ tooltip_ = std::move(v); return *this; }
    StatusItemOptions& tone(Tone v)          { o_.tone = detail::to_c(v); return *this; }
    StatusItemOptions& disabled(bool v=true) { o_.disabled = v; return *this; }
    const cui_status_item_opts& native() const {
        o_.icon = icon_.empty() ? nullptr : icon_.c_str();
        o_.tooltip = tooltip_.empty() ? nullptr : tooltip_.c_str();
        return o_;
    }
private:
    mutable cui_status_item_opts o_ = cui_status_item_opts();
    std::string icon_, tooltip_;
};

class StatusProgressOptions {
public:
    StatusProgressOptions& label(std::string v)     { label_ = std::move(v); return *this; }
    StatusProgressOptions& indeterminate(bool v=true){ o_.indeterminate = v; return *this; }
    StatusProgressOptions& width(float v)           { o_.width = v; return *this; }
    const cui_status_progress_opts& native() const {
        o_.label = label_.empty() ? nullptr : label_.c_str();
        return o_;
    }
private:
    mutable cui_status_progress_opts o_ = cui_status_progress_opts();
    std::string label_;
};

/* An editor-style document tab. CUI keys tab state by title (append
 * "##key" to distinguish equal names). */
class DocTab {
public:
    DocTab() : t_() { sync(); }
    DocTab(std::string title, std::string icon = std::string(),
           std::string tooltip = std::string(), bool dirty = false)
        : t_(), title_(std::move(title)), icon_(std::move(icon)),
          tooltip_(std::move(tooltip)) {
        t_.dirty = dirty; sync();
    }
    void sync() {
        t_.title = title_.empty() ? nullptr : title_.c_str();
        t_.icon = icon_.empty() ? nullptr : icon_.c_str();
        t_.tooltip = tooltip_.empty() ? nullptr : tooltip_.c_str();
    }
    const std::string& title() const { return title_; }
    void setDirty(bool v) { t_.dirty = v; }
    cui_doc_tab& nativeRef() { sync(); return t_; }
    const cui_doc_tab& native() const { return t_; }
private:
    mutable cui_doc_tab t_;
    std::string title_, icon_, tooltip_;
};

class DocTabsOptions {
public:
    DocTabsOptions& shortcuts(bool v=true)  { o_.shortcuts = v; return *this; }
    DocTabsOptions& noClose(bool v=true)    { o_.no_close = v; return *this; }
    DocTabsOptions& noReorder(bool v=true)  { o_.no_reorder = v; return *this; }
    const cui_doc_tabs_opts& native() const { return o_; }
private:
    cui_doc_tabs_opts o_ = cui_doc_tabs_opts();
};

/* Snapshot of what the doc-tabs strip asks the app to do. CUI never mutates
 * the tab array itself. */
class DocTabsResult {
public:
    DocTabsResult() : changed_(false), close_(-1), move_from_(-1), move_to_(-1) {}
    static DocTabsResult from(const cui_doc_tabs_result& r) {
        DocTabsResult out;
        out.changed_ = r.changed; out.close_ = r.close;
        out.move_from_ = r.move_from; out.move_to_ = r.move_to;
        return out;
    }
    bool changed() const    { return changed_; }
    int close() const       { return close_; }
    int moveFrom() const    { return move_from_; }
    int moveTo() const      { return move_to_; }
    bool hasClose() const   { return close_ >= 0; }
    bool hasMove() const    { return move_from_ >= 0 && move_to_ >= 0; }
private:
    bool changed_;
    int close_, move_from_, move_to_;
};

class DockspaceOptions {
public:
    DockspaceOptions& layout(std::string v)       { layout_ = std::move(v); return *this; }
    DockspaceOptions& width(Size v)               { o_.width = v.native(); return *this; }
    DockspaceOptions& height(Size v)              { o_.height = v.native(); return *this; }
    DockspaceOptions& minPanelWidth(float v)      { o_.min_panel_width = v; return *this; }
    DockspaceOptions& minPanelHeight(float v)     { o_.min_panel_height = v; return *this; }
    DockspaceOptions& shortcuts(bool v=true)      { o_.shortcuts = v; return *this; }
    const cui_dockspace_opts& native() const {
        o_.layout = layout_.empty() ? nullptr : layout_.c_str();
        return o_;
    }
private:
    mutable cui_dockspace_opts o_ = cui_dockspace_opts();
    std::string layout_;
};

class DockPanelOptions {
public:
    DockPanelOptions& icon(std::string v)    { icon_ = std::move(v); return *this; }
    DockPanelOptions& dirty(bool v = true)   { o_.dirty = v; return *this; }
    const cui_dock_panel_opts& native() const {
        o_.icon = icon_.empty() ? nullptr : icon_.c_str();
        return o_;
    }
private:
    mutable cui_dock_panel_opts o_ = cui_dock_panel_opts();
    std::string icon_;
};

class UserMenuOptions {
public:
    UserMenuOptions& detail(std::string v)   { detail_ = std::move(v); return *this; }
    UserMenuOptions& status(std::string v)   { status_ = std::move(v); return *this; }
    UserMenuOptions& avatar(Texture v)       { avatar_ = v; return *this; }
    UserMenuOptions& compact(bool v=true)    { o_.compact = v; return *this; }
    UserMenuOptions& placement(Placement v)  { o_.placement = detail::to_c(v); return *this; }
    UserMenuOptions& width(float v)          { o_.width = v; return *this; }
    const cui_user_menu_opts& native() const {
        o_.detail = detail_.empty() ? nullptr : detail_.c_str();
        o_.status = status_.empty() ? nullptr : status_.c_str();
        o_.avatar = avatar_.native();
        return o_;
    }
private:
    mutable cui_user_menu_opts o_ = cui_user_menu_opts();
    std::string detail_, status_;
    Texture avatar_;
};

/* A floating speed-dial action (icon + label). */
class SpeedAction {
public:
    SpeedAction() : a_() { sync(); }
    SpeedAction(std::string icon, std::string label)
        : a_(), icon_(std::move(icon)), label_(std::move(label)) { sync(); }
    void sync() {
        a_.icon = icon_.empty() ? nullptr : icon_.c_str();
        a_.label = label_.empty() ? nullptr : label_.c_str();
    }
    const std::string& label() const { return label_; }
    const cui_speed_action& native() const { return a_; }
private:
    mutable cui_speed_action a_;
    std::string icon_, label_;
};

class SpeedDialOptions {
public:
    SpeedDialOptions& icon(std::string v)       { icon_ = std::move(v); return *this; }
    SpeedDialOptions& tooltip(std::string v)    { tooltip_ = std::move(v); return *this; }
    SpeedDialOptions& placement(Placement v)    { o_.placement = detail::to_c(v); return *this; }
    const cui_speed_dial_opts& native() const {
        o_.icon = icon_.empty() ? nullptr : icon_.c_str();
        o_.tooltip = tooltip_.empty() ? nullptr : tooltip_.c_str();
        return o_;
    }
private:
    mutable cui_speed_dial_opts o_ = cui_speed_dial_opts();
    std::string icon_, tooltip_;
};

/* --------------------------------------------------------------------- */
/* Disclosure & presentation containers                                    */
/* --------------------------------------------------------------------- */

class SplitOptions {
public:
    SplitOptions& vertical(bool v=true)     { o_.vertical = v; return *this; }
    SplitOptions& minFirst(float v)         { o_.min_first = v; return *this; }
    SplitOptions& minSecond(float v)        { o_.min_second = v; return *this; }
    SplitOptions& width(Size v)             { o_.width = v.native(); return *this; }
    SplitOptions& height(Size v)            { o_.height = v.native(); return *this; }
    const cui_split_opts& native() const { return o_; }
private:
    cui_split_opts o_ = cui_split_opts();
};

class CarouselOptions {
public:
    CarouselOptions& height(float v)        { o_.height = v; return *this; }
    CarouselOptions& autoAdvance(float v)   { o_.auto_advance = v; return *this; }
    CarouselOptions& gap(float v)           { o_.gap = v; return *this; }
    CarouselOptions& noArrows(bool v=true)  { o_.no_arrows = v; return *this; }
    CarouselOptions& noDots(bool v=true)    { o_.no_dots = v; return *this; }
    CarouselOptions& loop(bool v=true)      { o_.loop = v; return *this; }
    const cui_carousel_opts& native() const { return o_; }
private:
    cui_carousel_opts o_ = cui_carousel_opts();
};

class CardStackOptions {
public:
    CardStackOptions& width(Size v)         { o_.width = v.native(); return *this; }
    CardStackOptions& height(float v)       { o_.height = v; return *this; }
    CardStackOptions& visible(int v)        { o_.visible = v; return *this; }
    const cui_card_stack_opts& native() const { return o_; }
private:
    cui_card_stack_opts o_ = cui_card_stack_opts();
};

class SpotlightOptions {
public:
    SpotlightOptions& width(Size v)         { o_.width = v.native(); return *this; }
    SpotlightOptions& height(Size v)        { o_.height = v.native(); return *this; }
    SpotlightOptions& pad(float v)          { o_.pad = v; return *this; }
    SpotlightOptions& gap(float v)          { o_.gap = v; return *this; }
    SpotlightOptions& color(Color v)        { color_ = v; has_color_ = true; return *this; }
    SpotlightOptions& beam(bool v=true)     { o_.beam = v; return *this; }
    const cui_spotlight_opts& native() const {
        o_.color = has_color_ ? color_.native() : cui_color();
        return o_;
    }
private:
    mutable cui_spotlight_opts o_ = cui_spotlight_opts();
    Color color_;
    bool has_color_ = false;
};

class HoverCardOptions {
public:
    HoverCardOptions& placement(Placement v) { o_.placement = detail::to_c(v); return *this; }
    HoverCardOptions& width(float v)         { o_.width = v; return *this; }
    HoverCardOptions& delay(float v)         { o_.delay = v; return *this; }
    const cui_hover_card_opts& native() const { return o_; }
private:
    cui_hover_card_opts o_ = cui_hover_card_opts();
};

class ConfirmPopoverOptions {
public:
    ConfirmPopoverOptions& title(std::string v)       { title_ = std::move(v); return *this; }
    ConfirmPopoverOptions& description(std::string v) { desc_ = std::move(v); return *this; }
    ConfirmPopoverOptions& confirmLabel(std::string v){ confirm_ = std::move(v); return *this; }
    ConfirmPopoverOptions& cancelLabel(std::string v) { cancel_ = std::move(v); return *this; }
    ConfirmPopoverOptions& danger(bool v=true)        { o_.danger = v; return *this; }
    ConfirmPopoverOptions& placement(Placement v)     { o_.placement = detail::to_c(v); return *this; }
    const cui_confirm_popover_opts& native() const {
        o_.title = title_.empty() ? nullptr : title_.c_str();
        o_.description = desc_.empty() ? nullptr : desc_.c_str();
        o_.confirm_label = confirm_.empty() ? nullptr : confirm_.c_str();
        o_.cancel_label = cancel_.empty() ? nullptr : cancel_.c_str();
        return o_;
    }
private:
    mutable cui_confirm_popover_opts o_ = cui_confirm_popover_opts();
    std::string title_, desc_, confirm_, cancel_;
};

class ExpandableTextOptions {
public:
    ExpandableTextOptions& lines(int v)       { o_.lines = v; return *this; }
    ExpandableTextOptions& size(float v)      { o_.size = v; return *this; }
    ExpandableTextOptions& color(Color v)     { color_ = v; has_color_ = true; return *this; }
    ExpandableTextOptions& fadeTo(Color v)    { fade_ = v; has_fade_ = true; return *this; }
    const cui_expandable_text_opts& native() const {
        o_.color = has_color_ ? color_.native() : cui_color();
        o_.fade_to = has_fade_ ? fade_.native() : cui_color();
        return o_;
    }
private:
    mutable cui_expandable_text_opts o_ = cui_expandable_text_opts();
    Color color_, fade_;
    bool has_color_ = false, has_fade_ = false;
};

class ExpandableCardOptions {
public:
    ExpandableCardOptions& description(std::string v) { desc_ = std::move(v); return *this; }
    ExpandableCardOptions& icon(std::string v)        { icon_ = std::move(v); return *this; }
    ExpandableCardOptions& badge(std::string v)       { badge_ = std::move(v); return *this; }
    ExpandableCardOptions& badgeTone(Tone v)          { o_.badge_tone = detail::to_c(v); return *this; }
    const cui_expandable_card_opts& native() const {
        o_.description = desc_.empty() ? nullptr : desc_.c_str();
        o_.icon = icon_.empty() ? nullptr : icon_.c_str();
        o_.badge = badge_.empty() ? nullptr : badge_.c_str();
        return o_;
    }
private:
    mutable cui_expandable_card_opts o_ = cui_expandable_card_opts();
    std::string desc_, icon_, badge_;
};

/* A table-of-contents entry; `anchor` matches a Toc::anchor() in the scroll area. */
class TocItem {
public:
    TocItem() : i_() { sync(); }
    TocItem(std::string title, std::string anchor, int level = 0)
        : i_(), title_(std::move(title)), anchor_(std::move(anchor)) {
        i_.level = level; sync();
    }
    void sync() {
        i_.title = title_.empty() ? nullptr : title_.c_str();
        i_.anchor = anchor_.empty() ? nullptr : anchor_.c_str();
    }
    const std::string& title() const { return title_; }
    const cui_toc_item& native() const { return i_; }
private:
    mutable cui_toc_item i_;
    std::string title_, anchor_;
};

/* A swipe action revealed by dragging a SwipeItem row sideways. */
class SwipeAction {
public:
    SwipeAction() : a_() { sync(); }
    SwipeAction(std::string icon, std::string label, Tone tone = Tone::Neutral)
        : a_(), icon_(std::move(icon)), label_(std::move(label)) {
        a_.tone = detail::to_c(tone); sync();
    }
    void sync() {
        a_.icon = icon_.empty() ? nullptr : icon_.c_str();
        a_.label = label_.empty() ? nullptr : label_.c_str();
    }
    const std::string& label() const { return label_; }
    const cui_swipe_action& native() const { return a_; }
private:
    mutable cui_swipe_action a_;
    std::string icon_, label_;
};

/* --------------------------------------------------------------------- */
/* More inputs - options / items / results                                */
/* --------------------------------------------------------------------- */

/* A key with modifiers, used by ShortcutRecorder and Keymap. */
class KeyCombo {
public:
    KeyCombo() : c_() {}
    KeyCombo(Key key, int mods = 0) : c_() { c_.key = detail::to_c(key); c_.mods = mods; }
    KeyCombo& key(Key v)  { c_.key = detail::to_c(v); return *this; }
    KeyCombo& mods(int v) { c_.mods = v; return *this; }
    KeyCombo& addMod(Mod v) { c_.mods |= detail::to_c(v); return *this; }
    Key key() const       { return detail::key_from(c_.key); }
    int mods() const      { return c_.mods; }
    bool has(Mod v) const { return (c_.mods & detail::to_c(v)) != 0; }
    cui_key_combo& nativeRef() { return c_; }
    const cui_key_combo& native() const { return c_; }
private:
    cui_key_combo c_;
};

class InlineEditOptions {
public:
    InlineEditOptions& font(FontRole v)     { o_.font = detail::to_c(v); return *this; }
    InlineEditOptions& size(float v)        { o_.size = v; return *this; }
    InlineEditOptions& placeholder(std::string v) { placeholder_ = std::move(v); return *this; }
    InlineEditOptions& width(Size v)        { o_.width = v.native(); return *this; }
    const cui_inline_edit_opts& native() const {
        o_.placeholder = placeholder_.empty() ? nullptr : placeholder_.c_str();
        return o_;
    }
private:
    mutable cui_inline_edit_opts o_ = cui_inline_edit_opts();
    std::string placeholder_;
};

/* Emoji picker. The recent-emoji buffer and skin tone are kept here so the
 * app can persist them; `recent()` / `tone()` read back the updated values. */
class EmojiPickerOptions {
public:
    EmojiPickerOptions& width(Size v)   { o_.width = v.native(); return *this; }
    EmojiPickerOptions& height(float v) { o_.height = v; return *this; }
    EmojiPickerOptions& size(float v)   { o_.size = v; return *this; }
    EmojiPickerOptions& placeholder(std::string v) { placeholder_ = std::move(v); return *this; }
    EmojiPickerOptions& emptyText(std::string v)   { empty_ = std::move(v); return *this; }
    EmojiPickerOptions& hint(std::string v)        { hint_ = std::move(v); return *this; }
    EmojiPickerOptions& noSearch()   { o_.no_search = true; return *this; }
    EmojiPickerOptions& noPreview()  { o_.no_preview = true; return *this; }
    EmojiPickerOptions& noTone()     { o_.no_tone = true; return *this; }
    EmojiPickerOptions& groupNames(const std::vector<std::string>& v) {
        groups_ = detail::cStringArray(v); return *this;
    }
    EmojiPickerOptions& tone(int v) { tone_ = v; return *this; }
    EmojiPickerOptions& recent(std::string v) {
        recent_.assign(v.begin(), v.end());
        recent_.push_back('\0');
        return *this;
    }
    int tone() const { return tone_; }
    std::string recent() const {
        if (recent_.empty()) return std::string();
        return std::string(recent_.data());
    }
    const cui_emoji_picker_opts& native() const {
        o_.placeholder = placeholder_.empty() ? nullptr : placeholder_.c_str();
        o_.empty_text  = empty_.empty() ? nullptr : empty_.c_str();
        o_.hint        = hint_.empty() ? nullptr : hint_.c_str();
        o_.recent      = recent_.empty() ? nullptr : recent_.data();
        o_.recent_cap  = recent_.size();
        o_.tone        = &tone_;
        o_.group_names = groups_.empty() ? nullptr : &groups_[0];
        return o_;
    }
private:
    mutable cui_emoji_picker_opts o_ = cui_emoji_picker_opts();
    std::string placeholder_, empty_, hint_;
    mutable std::vector<char> recent_;
    std::vector<const char*> groups_;
    mutable int tone_ = 0;
};

/* A reaction pill. `sync()` reads back count/active after a CUI paint. */
class Reaction {
public:
    Reaction() : r_() { sync_init(); }
    Reaction(std::string icon, int count = 0, bool active = false)
        : r_(), icon_(std::move(icon)) { r_.count = count; r_.active = active; sync_init(); }
    void sync() { r_.count = count_; r_.active = active_; sync_init(); }
    void syncFromNative() { count_ = r_.count; active_ = r_.active; }
    void syncInit() { sync_init(); }
    const std::string& icon() const { return icon_; }
    int count() const { return count_; }
    bool active() const { return active_; }
    void setCount(int v) { count_ = v; sync(); }
    void setActive(bool v) { active_ = v; sync(); }
    cui_reaction& nativeRef() { return r_; }
    const cui_reaction& native() const { return r_; }
private:
    void sync_init() { r_.icon = icon_.empty() ? nullptr : icon_.c_str(); }
    mutable cui_reaction r_;
    std::string icon_;
    int count_ = 0;
    bool active_ = false;
};

class WheelOptions {
public:
    WheelOptions& rows(int v)       { o_.rows = v; return *this; }
    WheelOptions& width(Size v)     { o_.width = v.native(); return *this; }
    WheelOptions& loop()            { o_.loop = true; return *this; }
    WheelOptions& joinLeft()        { o_.join_left = true; return *this; }
    WheelOptions& joinRight()       { o_.join_right = true; return *this; }
    const cui_wheel_opts& native() const { return o_; }
private:
    mutable cui_wheel_opts o_ = cui_wheel_opts();
};

class ShortcutRecorderOptions {
public:
    ShortcutRecorderOptions& placeholder(std::string v) { placeholder_ = std::move(v); return *this; }
    ShortcutRecorderOptions& width(Size v) { o_.width = v.native(); return *this; }
    const cui_shortcut_recorder_opts& native() const {
        o_.placeholder = placeholder_.empty() ? nullptr : placeholder_.c_str();
        return o_;
    }
private:
    mutable cui_shortcut_recorder_opts o_ = cui_shortcut_recorder_opts();
    std::string placeholder_;
};

class DropzoneOptions {
public:
    DropzoneOptions& title(std::string v)       { title_ = std::move(v); return *this; }
    DropzoneOptions& description(std::string v) { desc_ = std::move(v); return *this; }
    DropzoneOptions& icon(std::string v)        { icon_ = std::move(v); return *this; }
    DropzoneOptions& accept(std::string v)      { accept_ = std::move(v); return *this; }
    DropzoneOptions& height(float v)            { o_.height = v; return *this; }
    DropzoneOptions& width(Size v)              { o_.width = v.native(); return *this; }
    DropzoneOptions& compact()                  { o_.compact = true; return *this; }
    const cui_dropzone_opts& native() const {
        o_.title = title_.empty() ? nullptr : title_.c_str();
        o_.description = desc_.empty() ? nullptr : desc_.c_str();
        o_.icon = icon_.empty() ? nullptr : icon_.c_str();
        o_.accept = accept_.empty() ? nullptr : accept_.c_str();
        return o_;
    }
private:
    mutable cui_dropzone_opts o_ = cui_dropzone_opts();
    std::string title_, desc_, icon_, accept_;
};

class SignatureOptions {
public:
    SignatureOptions& width(Size v)         { o_.width = v.native(); return *this; }
    SignatureOptions& height(float v)       { o_.height = v; return *this; }
    SignatureOptions& placeholder(std::string v) { placeholder_ = std::move(v); return *this; }
    SignatureOptions& ink(Color v)          { o_.ink = v.native(); return *this; }
    const cui_signature_opts& native() const {
        o_.placeholder = placeholder_.empty() ? nullptr : placeholder_.c_str();
        return o_;
    }
private:
    mutable cui_signature_opts o_ = cui_signature_opts();
    std::string placeholder_;
};

/* A keyboard binding for Keymap. */
class KeymapBinding {
public:
    KeymapBinding() : b_() { sync(); }
    KeymapBinding(KeyCombo combo, std::string action, int category = 0)
        : b_(), combo_(combo), action_(std::move(action)) {
        b_.category = category; sync();
    }
    void sync() { b_.combo = combo_.native(); b_.action = action_.empty() ? nullptr : action_.c_str(); }
    const std::string& action() const { return action_; }
    const cui_keymap_binding& native() const { return b_; }
private:
    mutable cui_keymap_binding b_;
    KeyCombo combo_;
    std::string action_;
};

class KeymapOptions {
public:
    KeymapOptions& width(Size v) { o_.width = v.native(); return *this; }
    KeymapOptions& categories(const std::vector<std::string>& v) {
        cats_ = detail::cStringArray(v); return *this;
    }
    KeymapOptions& mods(int v) { mods_ = v; return *this; }
    KeymapOptions& noFunctionRow() { o_.no_function_row = true; return *this; }
    const cui_keymap_opts& native() const {
        o_.categories = cats_.empty() ? nullptr : &cats_[0];
        o_.category_count = static_cast<int>(cats_.size());
        o_.mods = &mods_;
        return o_;
    }
private:
    mutable cui_keymap_opts o_ = cui_keymap_opts();
    std::vector<const char*> cats_;
    mutable int mods_ = 0;
};

class KeymapResult {
public:
    KeymapResult() : clicked_(Key::None), conflicts_(0) {}
    static KeymapResult from(const cui_keymap_result& r) {
        KeymapResult out;
        out.clicked_ = detail::key_from(r.clicked);
        out.conflicts_ = r.conflicts;
        return out;
    }
    Key clicked() const { return clicked_; }
    int conflicts() const { return conflicts_; }
private:
    Key clicked_;
    int conflicts_;
};

/* --------------------------------------------------------------------- */
/* Capture / custom drawing - geometry, results and options               */
/* --------------------------------------------------------------------- */

/* A rectangle in points. */
class Rect {
public:
    Rect() : r_() {}
    Rect(float x, float y, float w, float h) : r_() { r_.x = x; r_.y = y; r_.w = w; r_.h = h; }
    static Rect from(cui_rect r) { Rect out; out.r_ = r; return out; }
    cui_rect native() const { return r_; }
    float x() const { return r_.x; }
    float y() const { return r_.y; }
    float w() const { return r_.w; }
    float h() const { return r_.h; }
    float width() const { return r_.w; }
    float height() const { return r_.h; }
    bool contains(float px, float py) const {
        return px >= r_.x && px < r_.x + r_.w && py >= r_.y && py < r_.y + r_.h;
    }
private:
    cui_rect r_;
};

/* Corner radii, in points. */
class Corners {
public:
    Corners() : c_() {}
    static Corners uniform(float r) { Corners out; out.c_ = CUI_CORNERS(r); return out; }
    static Corners of(float tl, float tr, float br, float bl) {
        Corners out; out.c_.tl = tl; out.c_.tr = tr; out.c_.br = br; out.c_.bl = bl; return out;
    }
    cui_corners native() const { return c_; }
private:
    cui_corners c_;
};

/* Text measurement result. */
class TextMetrics {
public:
    TextMetrics() : m_() {}
    static TextMetrics from(cui_text_metrics m) { TextMetrics out; out.m_ = m; return out; }
    float width() const       { return m_.width; }
    float height() const      { return m_.height; }
    float ascent() const      { return m_.ascent; }
    float descent() const     { return m_.descent; }
    float lineHeight() const  { return m_.line_height; }
private:
    cui_text_metrics m_;
};

/* Result of a custom canvas: its rect plus interaction state. Mouse is
 * relative to the canvas origin. */
class CanvasResult {
public:
    CanvasResult() : r_(), hovered_(false), pressed_(false), clicked_(false), mouse_(0, 0) {}
    static CanvasResult from(const cui_canvas_result& r) {
        CanvasResult out;
        out.r_ = Rect::from(r.rect);
        out.hovered_ = r.hovered;
        out.pressed_ = r.pressed;
        out.clicked_ = r.clicked;
        out.mouse_ = Vec2(r.mouse.x, r.mouse.y);
        return out;
    }
    const Rect& rect() const { return r_; }
    bool hovered() const { return hovered_; }
    bool pressed() const { return pressed_; }
    bool clicked() const { return clicked_; }
    Vec2 mouse() const { return mouse_; }
private:
    Rect r_;
    bool hovered_, pressed_, clicked_;
    Vec2 mouse_;
};

/* Dot-matrix display: text drawn with a 5x7 dot font. */
class DotDisplayOptions {
public:
    DotDisplayOptions& pitch(float v)  { o_.pitch = v; return *this; }
    DotDisplayOptions& color(Color v)  { color_ = v; has_color_ = true; return *this; }
    DotDisplayOptions& accent()        { o_.accent = true; return *this; }
    DotDisplayOptions& noDim()         { o_.no_dim = true; return *this; }
    DotDisplayOptions& marquee()       { o_.marquee = true; return *this; }
    DotDisplayOptions& align(TextAlign v) { o_.align = detail::to_c(v); return *this; }
    DotDisplayOptions& width(Size v)   { o_.width = v.native(); return *this; }
    const cui_dot_display_opts& native() const {
        if (has_color_) o_.color = color_.native();
        return o_;
    }
private:
    mutable cui_dot_display_opts o_ = cui_dot_display_opts();
    Color color_;
    bool has_color_ = false;
};

/* --------------------------------------------------------------------- */
/* Node editor - view, options and wire records                           */
/* --------------------------------------------------------------------- */

/* Pan / zoom state of a node canvas. The editor keeps one of these and
 * passes its address to CUI, which writes pan/drag updates back into it. */
class NodeView {
public:
    NodeView() : v_() {}   /* zoom 0 is interpreted as 1 by CUI */
    NodeView(float x, float y, float zoom = 1.0f) : v_() {
        v_.x = x; v_.y = y; v_.zoom = zoom;
    }
    static NodeView from(cui_node_view v) { NodeView out; out.v_ = v; return out; }

    const cui_node_view& native() const  { return v_; }
    cui_node_view& nativeRef()           { return v_; }
    float x() const                      { return v_.x; }
    float y() const                      { return v_.y; }
    float zoom() const                   { return v_.zoom; }
    void set(float px, float py)         { v_.x = px; v_.y = py; }
    void setZoom(float z)                { v_.zoom = z; }

private:
    cui_node_view v_;
};

class NodeEditorOptions {
public:
    /* Sizes follow Size::px() / Size::fill() semantics; 0 means CUI's
     * default (fill width, 440 points tall). */
    NodeEditorOptions& width(Size v)  { o_.width = v.native(); return *this; }
    NodeEditorOptions& height(Size v) { o_.height = v.native(); return *this; }
    NodeEditorOptions& zoomRange(float minZoom, float maxZoom) {
        o_.min_zoom = minZoom; o_.max_zoom = maxZoom; return *this;
    }
    NodeEditorOptions& noGrid(bool v = true)  { o_.no_grid = v; return *this; }
    NodeEditorOptions& minimap(bool v = true) { o_.minimap = v; return *this; }

    const cui_node_editor_opts& native() const { return o_; }
private:
    mutable cui_node_editor_opts o_ = cui_node_editor_opts();
};

/* Per-card options. `icon` is copied into a std::string and only exposed as
 * a const char* by native(), so callers never need to manage its lifetime. */
class NodeOptions {
public:
    NodeOptions& width(float v)        { o_.width = v; return *this; }
    NodeOptions& icon(std::string v)   { icon_ = std::move(v); return *this; }
    const cui_node_opts& native() const {
        o_.icon = icon_.empty() ? nullptr : icon_.c_str();
        return o_;
    }
private:
    mutable cui_node_opts o_ = cui_node_opts();
    std::string icon_;
};

/* Pin type 0 connects to any pin; equal non-zero types share a color and
 * can only be linked to each other. */
class PinOptions {
public:
    PinOptions& type(int v) { o_.type = v; return *this; }
    const cui_pin_opts& native() const { return o_; }
private:
    mutable cui_pin_opts o_ = cui_pin_opts();
};

/* A wire the application owns: its id is caller-chosen and stable, from is
 * an output pin and to is an input pin (both are integers unique in the
 * editor). */
class NodeLink {
public:
    NodeLink() : id_(-1), from_(-1), to_(-1) {}
    NodeLink(int id, int fromPin, int toPin) : id_(id), from_(fromPin), to_(toPin) {}

    int id() const      { return id_; }
    int from() const    { return from_; }
    int to() const      { return to_; }
    int fromPin() const { return from_; }
    int toPin() const   { return to_; }
private:
    int id_, from_, to_;
};

/* --------------------------------------------------------------------- */
/* Motion - text effect and loader options                                */
/* --------------------------------------------------------------------- */

/* Shared options for shimmer / typewriter / reveal / word rotate /
 * number roll. `speed` means sweeps per second for shimmer, characters per
 * second for the typewriter and words per second for text reveal. */
class TextFxOptions {
public:
    TextFxOptions& font(FontRole v)  { o_.font = detail::to_c(v); return *this; }
    TextFxOptions& size(float v)     { o_.size = v; return *this; }
    TextFxOptions& color(Color v)    { o_.color = v.native(); return *this; }
    TextFxOptions& width(Size v)     { o_.width = v.native(); return *this; }
    TextFxOptions& nowrap(bool v = true) { o_.nowrap = v; return *this; }
    TextFxOptions& speed(float v)    { o_.speed = v; return *this; }
    TextFxOptions& delay(float v)    { o_.delay = v; return *this; }
    TextFxOptions& caret(bool v = true) { o_.caret = v; return *this; }
    const cui_text_fx_opts& native() const { return o_; }
private:
    mutable cui_text_fx_opts o_ = cui_text_fx_opts();
};

/* Gradient text: colors at the left / right edge; `animate()` drifts it. */
class GradientTextOptions {
public:
    GradientTextOptions& font(FontRole v) { o_.font = detail::to_c(v); return *this; }
    GradientTextOptions& size(float v)    { o_.size = v; return *this; }
    GradientTextOptions& from(Color v)    { o_.from = v.native(); return *this; }
    GradientTextOptions& to(Color v)      { o_.to = v.native(); return *this; }
    GradientTextOptions& animate(bool v = true) { o_.animate = v; return *this; }
    GradientTextOptions& width(Size v)    { o_.width = v.native(); return *this; }
    const cui_gradient_text_opts& native() const { return o_; }
private:
    mutable cui_gradient_text_opts o_ = cui_gradient_text_opts();
};

/* Loading indicator: dots / bars / pulse / orbit / grid. */
class LoaderOptions {
public:
    LoaderOptions& style(LoaderStyle v) { o_.style = detail::to_c(v); return *this; }
    LoaderOptions& size(float v)        { o_.size = v; return *this; }
    LoaderOptions& color(Color v)       { o_.color = v.native(); return *this; }
    const cui_loader_opts& native() const { return o_; }
private:
    mutable cui_loader_opts o_ = cui_loader_opts();
};

/* --------------------------------------------------------------------- */
/* Media / playback - waveform, now playing, level meter, scrub, readout   */
/* --------------------------------------------------------------------- */

/* Bit flags returned by Frame::nowPlaying(); combine with hasPlayerAction(). */
enum class PlayerAction {
    None   = 0,
    Toggle = CUI_PLAYER_TOGGLE,
    Prev   = CUI_PLAYER_PREV,
    Next   = CUI_PLAYER_NEXT,
    Seek   = CUI_PLAYER_SEEK
};
inline bool hasPlayerAction(int flags, PlayerAction a) {
    return (flags & static_cast<int>(a)) != 0;
}

class WaveformOptions {
public:
    WaveformOptions& width(Size v)  { o_.width = v.native(); return *this; }
    WaveformOptions& height(float v){ o_.height = v; return *this; }
    WaveformOptions& bar(float v)   { o_.bar = v; return *this; }
    WaveformOptions& gap(float v)   { o_.gap = v; return *this; }
    WaveformOptions& color(Color v) { o_.color = v.native(); return *this; }
    const cui_waveform_opts& native() const { return o_; }
private:
    mutable cui_waveform_opts o_ = cui_waveform_opts();
};

/* Now-playing track state. CUI reads position/playing and writes them back
 * on seek / toggle, so keep this object alive across frames (as NowPlaying
 * does). `art` is a CUI texture handle; 0 shows a placeholder tile. */
class NowPlayingState {
public:
    NowPlayingState() : state_() {}
    NowPlayingState(std::string title, std::string artist,
                    float position = 0.0f, float duration = 0.0f,
                    bool playing = false)
        : state_(), title_(std::move(title)), artist_(std::move(artist)) {
        state_.position = position; state_.duration = duration;
        state_.playing = playing;
        sync();
    }
    void sync() {
        state_.title  = title_.empty()  ? nullptr : title_.c_str();
        state_.artist = artist_.empty() ? nullptr : artist_.c_str();
    }
    cui_now_playing& nativeRef() { sync(); return state_; }
    const cui_now_playing& native() const { return state_; }

    const std::string& title() const { return title_; }
    const std::string& artist() const { return artist_; }
    void setTitle(std::string v)  { title_ = std::move(v); }
    void setArtist(std::string v) { artist_ = std::move(v); }

    float position() const { return state_.position; }
    float duration() const { return state_.duration; }
    bool playing() const   { return state_.playing; }
    void setPosition(float v) { state_.position = v; }
    void setDuration(float v) { state_.duration = v; }
    void setPlaying(bool v)   { state_.playing = v; }

    NowPlayingState& art(cui_texture v)  { state_.art = v; return *this; }
    NowPlayingState& artColor(Color v)   { state_.art_color = v.native(); return *this; }

private:
    mutable cui_now_playing state_;
    std::string title_, artist_;
};

class NowPlayingOptions {
public:
    NowPlayingOptions& width(Size v)   { o_.width = v.native(); return *this; }
    NowPlayingOptions& compact(bool v=true) { o_.compact = v; return *this; }
    const cui_now_playing_opts& native() const { return o_; }
private:
    mutable cui_now_playing_opts o_ = cui_now_playing_opts();
};

class LevelMeterOptions {
public:
    LevelMeterOptions& range(float minDb, float maxDb) { o_.min_db = minDb; o_.max_db = maxDb; return *this; }
    LevelMeterOptions& length(float v)      { o_.length = v; return *this; }
    LevelMeterOptions& thickness(float v)   { o_.thickness = v; return *this; }
    LevelMeterOptions& horizontal(bool v=true) { o_.horizontal = v; return *this; }
    LevelMeterOptions& scale(bool v=true)   { o_.scale = v; return *this; }
    LevelMeterOptions& segmented(bool v=true){ o_.segmented = v; return *this; }
    LevelMeterOptions& hold(float v)        { o_.hold = v; return *this; }
    LevelMeterOptions& decay(float v)       { o_.decay = v; return *this; }
    const cui_level_meter_opts& native() const { return o_; }
private:
    mutable cui_level_meter_opts o_ = cui_level_meter_opts();
};

class ScrubOptions {
public:
    ScrubOptions& step(float v)        { o_.step = v; return *this; }
    ScrubOptions& format(std::string v){ format_ = std::move(v); return *this; }
    ScrubOptions& suffix(std::string v){ suffix_ = std::move(v); return *this; }
    ScrubOptions& icon(std::string v)  { icon_ = std::move(v); return *this; }
    ScrubOptions& width(Size v)        { o_.width = v.native(); return *this; }
    const cui_scrub_opts& native() const {
        o_.format = format_.empty() ? nullptr : format_.c_str();
        o_.suffix = suffix_.empty() ? nullptr : suffix_.c_str();
        o_.icon   = icon_.empty()   ? nullptr : icon_.c_str();
        return o_;
    }
private:
    mutable cui_scrub_opts o_ = cui_scrub_opts();
    std::string format_, suffix_, icon_;
};

class ReadoutOptions {
public:
    ReadoutOptions& unit(std::string v)   { unit_ = std::move(v); return *this; }
    ReadoutOptions& detail(std::string v) { detail_ = std::move(v); return *this; }
    ReadoutOptions& size(ControlSize v)   { o_.size = detail::to_c(v); return *this; }
    ReadoutOptions& tone(Tone v)          { o_.tone = detail::to_c(v); return *this; }
    ReadoutOptions& accent(bool v=true)   { o_.accent = v; return *this; }
    ReadoutOptions& align(TextAlign v)    { o_.align = detail::to_c(v); return *this; }
    ReadoutOptions& width(Size v)         { o_.width = v.native(); return *this; }
    const cui_readout_opts& native() const {
        o_.unit   = unit_.empty()   ? nullptr : unit_.c_str();
        o_.detail = detail_.empty() ? nullptr : detail_.c_str();
        return o_;
    }
private:
    mutable cui_readout_opts o_ = cui_readout_opts();
    std::string unit_, detail_;
};

/* One service on an uptime status page. `days` holds uptime fractions
 * (0..1; negative means no data), oldest first. */
class UptimeService {
public:
    UptimeService() : i_() { sync(); }
    UptimeService(std::string name, std::vector<float> days)
        : i_(), name_(std::move(name)), days_(std::move(days)) {
        i_.day_count = static_cast<int>(days_.size());
        sync();
    }
    void sync() {
        i_.name = name_.empty() ? nullptr : name_.c_str();
        i_.days = days_.empty() ? nullptr : &days_[0];
        i_.day_count = static_cast<int>(days_.size());
    }
    const std::string& name() const { return name_; }
    const std::vector<float>& days() const { return days_; }
    std::vector<float>& days() { return days_; }
    cui_uptime_service& nativeRef() { sync(); return i_; }
private:
    mutable cui_uptime_service i_;
    std::string name_;
    std::vector<float> days_;
};

class UptimeOptions {
public:
    UptimeOptions& width(Size v)   { o_.width = v.native(); return *this; }
    UptimeOptions& lastDay(Date v) { o_.last_day = v.native(); return *this; }
    const cui_uptime_opts& native() const { return o_; }
private:
    mutable cui_uptime_opts o_ = cui_uptime_opts();
};

class UptimeResult {
public:
    UptimeResult() : service_(-1), day_(-1) {}
    static UptimeResult from(const cui_uptime_result& r) {
        UptimeResult out; out.service_ = r.service; out.day_ = r.day; return out;
    }
    int service() const { return service_; }
    int day() const     { return day_; }
private:
    int service_, day_;
};

/* --------------------------------------------------------------------- */
/* Network / API client tools - request bar, response, URL params, KV     */
/* --------------------------------------------------------------------- */

/* HTTP methods match CUI_HTTP_* values; the request bar edits an int. */
enum class HttpMethod {
    Get = CUI_HTTP_GET, Post = CUI_HTTP_POST, Put = CUI_HTTP_PUT,
    Patch = CUI_HTTP_PATCH, Delete = CUI_HTTP_DELETE,
    Head = CUI_HTTP_HEAD, Options = CUI_HTTP_OPTIONS
};
inline int to_c(HttpMethod v) { return static_cast<int>(v); }

/* A key/value row as edited in place by the key-value editor. `key` and
 * `value` are fixed-size buffers (as in CUI), so CUI can write into them. */
class KvPair {
public:
    KvPair() : pair_() { pair_.enabled = true; }
    KvPair(std::string key, std::string value, bool enabled = true, bool secret = false)
        : pair_() {
        copy(pair_.key, sizeof pair_.key, key);
        copy(pair_.value, sizeof pair_.value, value);
        pair_.enabled = enabled; pair_.secret = secret;
    }
    static void copy(char* dst, std::size_t cap, const std::string& src) {
        std::size_t n = src.size() < cap - 1 ? src.size() : cap - 1;
        std::memcpy(dst, src.data(), n); dst[n] = '\0';
    }
    std::string key() const   { return std::string(pair_.key); }
    std::string value() const { return std::string(pair_.value); }
    void setKey(const std::string& v)   { copy(pair_.key, sizeof pair_.key, v); }
    void setValue(const std::string& v) { copy(pair_.value, sizeof pair_.value, v); }
    bool enabled() const { return pair_.enabled; }
    bool secret() const  { return pair_.secret; }
    void setEnabled(bool v) { pair_.enabled = v; }
    void setSecret(bool v)  { pair_.secret = v; }
    cui_kv_pair& nativeRef() { return pair_; }
private:
    cui_kv_pair pair_;
};

class KvEditorOptions {
public:
    KvEditorOptions& keyPlaceholder(std::string v)   { key_ = std::move(v); return *this; }
    KvEditorOptions& valuePlaceholder(std::string v) { value_ = std::move(v); return *this; }
    KvEditorOptions& noToggles(bool v=true)  { o_.no_toggles = v; return *this; }
    KvEditorOptions& noSecrets(bool v=true)  { o_.no_secrets = v; return *this; }
    KvEditorOptions& readOnly(bool v=true)   { o_.read_only = v; return *this; }
    KvEditorOptions& width(Size v)           { o_.width = v.native(); return *this; }
    const cui_kv_editor_opts& native() const {
        o_.key_placeholder = key_.empty() ? nullptr : key_.c_str();
        o_.value_placeholder = value_.empty() ? nullptr : value_.c_str();
        return o_;
    }
private:
    mutable cui_kv_editor_opts o_ = cui_kv_editor_opts();
    std::string key_, value_;
};

class RequestBarOptions {
public:
    RequestBarOptions& width(Size v)        { o_.width = v.native(); return *this; }
    RequestBarOptions& loading(bool v=true) { o_.loading = v; return *this; }
    RequestBarOptions& placeholder(std::string v) { placeholder_ = std::move(v); return *this; }
    const cui_request_bar_opts& native() const {
        o_.placeholder = placeholder_.empty() ? nullptr : placeholder_.c_str();
        return o_;
    }
private:
    mutable cui_request_bar_opts o_ = cui_request_bar_opts();
    std::string placeholder_;
};

class RequestResult {
public:
    RequestResult() : send_(false), cancel_(false), changed_(false) {}
    /* A synthetic result, useful for programmatic triggers in tests. */
    static RequestResult make(bool send, bool cancel, bool changed) {
        RequestResult r; r.send_ = send; r.cancel_ = cancel; r.changed_ = changed; return r;
    }
    static RequestResult from(const cui_request_bar_result& r) {
        RequestResult out; out.send_ = r.send; out.cancel_ = r.cancel; out.changed_ = r.changed; return out;
    }
    bool send() const    { return send_; }
    bool cancel() const  { return cancel_; }
    bool changed() const { return changed_; }
private:
    bool send_, cancel_, changed_;
};

/* --------------------------------------------------------------------- */
/* Profiling - flame graph / trace / stack / waterfall / event / histogram */
/* --------------------------------------------------------------------- */

/* A flame-graph span. Names are copied into CUI's deferred paint data, so a
 * temporary string is safe; the struct itself is kept by the widget. */
class FlameSpan {
public:
    FlameSpan() : i_() {}
    FlameSpan(std::string name, double start, double end, int depth,
              std::uint32_t colorKey = 0)
        : i_(), name_(std::move(name)) {
        i_.start = start; i_.end = end; i_.depth = depth; i_.color_key = colorKey;
        sync();
    }
    void sync() { i_.name = name_.empty() ? nullptr : name_.c_str(); }
    const std::string& name() const { return name_; }
    void setName(std::string v) { name_ = std::move(v); }
    double start() const { return i_.start; }
    double end() const   { return i_.end; }
    int depth() const    { return i_.depth; }
    cui_flame_span& nativeRef() { sync(); return i_; }
private:
    mutable cui_flame_span i_;
    std::string name_;
};

class FlameView {
public:
    FlameView() : v_() {}
    FlameView(double start, double end, float scroll = 0.0f) : v_() {
        v_.start = start; v_.end = end; v_.scroll = scroll;
    }
    double start() const { return v_.start; }
    double end() const   { return v_.end; }
    float scroll() const { return v_.scroll; }
    void set(double start, double end, float scroll = 0.0f) {
        v_.start = start; v_.end = end; v_.scroll = scroll;
    }
    cui_flame_view& nativeRef() { return v_; }
private:
    cui_flame_view v_;
};

class FlameOptions {
public:
    FlameOptions& width(Size v)      { o_.width = v.native(); return *this; }
    FlameOptions& height(float v)    { o_.height = v; return *this; }
    FlameOptions& rowHeight(float v) { o_.row_height = v; return *this; }
    FlameOptions& minRange(double v) { o_.min_range = v; return *this; }
    const cui_flame_opts& native() const { return o_; }
private:
    mutable cui_flame_opts o_ = cui_flame_opts();
};

class FlameResult {
public:
    FlameResult() : sel_(false), view_(false), hovered_(-1), zoomed_(-1) {}
    static FlameResult from(const cui_flame_result& r) {
        FlameResult out; out.sel_ = r.selection_changed; out.view_ = r.view_changed;
        out.hovered_ = r.hovered; out.zoomed_ = r.zoomed; return out;
    }
    bool selectionChanged() const { return sel_; }
    bool viewChanged() const { return view_; }
    int hovered() const { return hovered_; }
    int zoomed() const  { return zoomed_; }
private:
    bool sel_, view_;
    int hovered_, zoomed_;
};

class TraceTrack {
public:
    TraceTrack() : i_() { sync(); }
    explicit TraceTrack(std::string name, bool collapsed = false)
        : i_(), name_(std::move(name)) { i_.collapsed = collapsed; sync(); }
    void sync() { i_.name = name_.empty() ? nullptr : name_.c_str(); }
    const std::string& name() const { return name_; }
    bool collapsed() const { return i_.collapsed; }
    cui_trace_track& nativeRef() { sync(); return i_; }
private:
    mutable cui_trace_track i_;
    std::string name_;
};

class TraceSpan {
public:
    TraceSpan() : i_() {}
    TraceSpan(std::string name, double start, double end, int track, int depth,
              std::uint32_t colorKey = 0)
        : i_(), name_(std::move(name)) {
        i_.start = start; i_.end = end; i_.track = track;
        i_.depth = depth; i_.color_key = colorKey; sync();
    }
    void sync() { i_.name = name_.empty() ? nullptr : name_.c_str(); }
    const std::string& name() const { return name_; }
    cui_trace_span& nativeRef() { sync(); return i_; }
private:
    mutable cui_trace_span i_;
    std::string name_;
};

class TraceMarker {
public:
    TraceMarker() : i_() {}
    TraceMarker(std::string name, double time, Tone tone = Tone::Neutral)
        : i_(), name_(std::move(name)) {
        i_.time = time; i_.tone = detail::to_c(tone); sync();
    }
    void sync() const { i_.name = name_.empty() ? nullptr : name_.c_str(); }
    const std::string& name() const { return name_; }
    cui_trace_marker& nativeRef() { sync(); return i_; }
    const cui_trace_marker& native() const { sync(); return i_; }
private:
    mutable cui_trace_marker i_;
    std::string name_;
};

class TraceView {
public:
    TraceView() : v_() {}
    TraceView(double start, double end) : v_() {
        v_.start = start; v_.end = end; v_.mark_start = v_.mark_end = 0;
    }
    double start() const { return v_.start; }
    double end() const   { return v_.end; }
    void set(double start, double end) { v_.start = start; v_.end = end; }
    cui_trace_view& nativeRef() { return v_; }
private:
    cui_trace_view v_;
};

class TraceOptions {
public:
    TraceOptions& width(Size v)      { o_.width = v.native(); return *this; }
    TraceOptions& height(float v)    { o_.height = v; return *this; }
    TraceOptions& rowHeight(float v) { o_.row_height = v; return *this; }
    TraceOptions& markers(std::vector<TraceMarker> v) { markers_ = std::move(v); return *this; }
    const cui_trace_opts& native() const {
        native_.clear();
        for (std::size_t i = 0; i < markers_.size(); ++i)
            native_.push_back(markers_[i].native());
        o_.markers = native_.empty() ? nullptr : &native_[0];
        o_.marker_count = static_cast<int>(native_.size());
        return o_;
    }
private:
    mutable cui_trace_opts o_ = cui_trace_opts();
    std::vector<TraceMarker> markers_;
    mutable std::vector<cui_trace_marker> native_;
};

class TraceResult {
public:
    TraceResult() : sel_(false), view_(false), hovered_(-1) {}
    static TraceResult from(const cui_trace_result& r) {
        TraceResult out; out.sel_ = r.selection_changed; out.view_ = r.view_changed;
        out.hovered_ = r.hovered; return out;
    }
    bool selectionChanged() const { return sel_; }
    bool viewChanged() const { return view_; }
    int hovered() const { return hovered_; }
private:
    bool sel_, view_;
    int hovered_;
};

/* One frame of an exception stack; source lines are owned by the frame. */
class StackFrame {
public:
    StackFrame() : i_() {}
    StackFrame(std::string function, std::string file, int line = 0, int column = 0,
               bool external = false, std::vector<std::string> source = std::vector<std::string>(),
               int sourceFirst = 0)
        : i_(), function_(std::move(function)), file_(std::move(file)),
          source_(std::move(source)) {
        i_.line = line; i_.column = column; i_.external = external;
        i_.source_first = sourceFirst; sync();
    }
    void sync() {
        i_.function = function_.empty() ? nullptr : function_.c_str();
        i_.file = file_.empty() ? nullptr : file_.c_str();
        src_.clear();
        for (std::size_t k = 0; k < source_.size(); ++k) src_.push_back(source_[k].c_str());
        i_.source = src_.empty() ? nullptr : &src_[0];
        i_.source_count = static_cast<int>(src_.size());
    }
    const std::string& function() const { return function_; }
    cui_stack_frame& nativeRef() { sync(); return i_; }
private:
    mutable cui_stack_frame i_;
    std::string function_, file_;
    std::vector<std::string> source_;
    mutable std::vector<const char*> src_;
};

class StackTraceOptions {
public:
    StackTraceOptions& width(Size v)      { o_.width = v.native(); return *this; }
    StackTraceOptions& title(std::string v)   { title_ = std::move(v); return *this; }
    StackTraceOptions& message(std::string v) { message_ = std::move(v); return *this; }
    StackTraceOptions& lang(std::string v)    { lang_ = std::move(v); return *this; }
    const cui_stack_trace_opts& native() const {
        o_.title = title_.empty() ? nullptr : title_.c_str();
        o_.message = message_.empty() ? nullptr : message_.c_str();
        o_.lang = lang_.empty() ? nullptr : lang_.c_str();
        return o_;
    }
private:
    mutable cui_stack_trace_opts o_ = cui_stack_trace_opts();
    std::string title_, message_, lang_;
};

class StackTraceResult {
public:
    StackTraceResult() : clicked_(-1) {}
    static StackTraceResult from(const cui_stack_trace_result& r) {
        StackTraceResult out; out.clicked_ = r.clicked; return out;
    }
    int clicked() const { return clicked_; }
private:
    int clicked_;
};

/* A network request row for the waterfall. Timing array is in seconds:
 * queued, dns, connect, tls, waiting, download. */
class NetRequest {
public:
    NetRequest() : i_() {}
    NetRequest(std::string name, std::string method, int status, std::string type,
               double size, double start, double queued = 0, double dns = 0,
               double connect = 0, double tls = 0, double waiting = 0, double download = 0)
        : i_(), name_(std::move(name)), method_(std::move(method)), type_(std::move(type)) {
        i_.status = status; i_.size = size; i_.start = start;
        i_.timing[0] = queued; i_.timing[1] = dns; i_.timing[2] = connect;
        i_.timing[3] = tls; i_.timing[4] = waiting; i_.timing[5] = download;
        sync();
    }
    void sync() {
        i_.name = name_.empty() ? nullptr : name_.c_str();
        i_.method = method_.empty() ? nullptr : method_.c_str();
        i_.type = type_.empty() ? nullptr : type_.c_str();
    }
    const std::string& name() const { return name_; }
    cui_net_request& nativeRef() { sync(); return i_; }
private:
    mutable cui_net_request i_;
    std::string name_, method_, type_;
};

class WaterfallOptions {
public:
    WaterfallOptions& width(Size v)        { o_.width = v.native(); return *this; }
    WaterfallOptions& height(float v)      { o_.height = v; return *this; }
    WaterfallOptions& selection(int* v)    { o_.selected = v; return *this; }
    WaterfallOptions& marks(double dom, double loaded) { o_.dom_loaded = dom; o_.loaded = loaded; return *this; }
    const cui_waterfall_opts& native() const { return o_; }
private:
    mutable cui_waterfall_opts o_ = cui_waterfall_opts();
};

class WaterfallResult {
public:
    WaterfallResult() : clicked_(-1), activated_(-1), hovered_(-1) {}
    static WaterfallResult make(int clicked, int activated, int hovered) {
        WaterfallResult r; r.clicked_ = clicked; r.activated_ = activated; r.hovered_ = hovered; return r;
    }
    static WaterfallResult from(const cui_waterfall_result& r) {
        WaterfallResult out; out.clicked_ = r.clicked; out.activated_ = r.activated;
        out.hovered_ = r.hovered; return out;
    }
    int clicked() const   { return clicked_; }
    int activated() const { return activated_; }
    int hovered() const   { return hovered_; }
private:
    int clicked_, activated_, hovered_;
};

class EventTrackOptions {
public:
    EventTrackOptions& width(Size v)     { o_.width = v.native(); return *this; }
    EventTrackOptions& step(double v)    { o_.step = v; return *this; }
    EventTrackOptions& units(AxisUnits v){ o_.units = detail::to_c(v); return *this; }
    EventTrackOptions& format(std::string v) { format_ = std::move(v); return *this; }
    EventTrackOptions& labelStep(double v){ o_.label_step = v; return *this; }
    EventTrackOptions& selection(int* v) { o_.selected = v; return *this; }
    EventTrackOptions& noAdd(bool v=true)    { o_.no_add = v; return *this; }
    EventTrackOptions& noRemove(bool v=true) { o_.no_remove = v; return *this; }
    EventTrackOptions& noAxis(bool v=true)   { o_.no_axis = v; return *this; }
    const cui_event_track_opts& native() const {
        o_.format = format_.empty() ? nullptr : format_.c_str();
        return o_;
    }
private:
    mutable cui_event_track_opts o_ = cui_event_track_opts();
    std::string format_;
};

class EventTrackResult {
public:
    EventTrackResult() : changed_(false), dragging_(false), added_(-1), removed_(-1), selected_(-1) {}
    static EventTrackResult from(const cui_event_track_result& r) {
        EventTrackResult out; out.changed_ = r.changed; out.added_ = r.added;
        out.removed_ = r.removed; out.selected_ = r.selected; out.dragging_ = r.dragging; return out;
    }
    bool changed() const  { return changed_; }
    int added() const     { return added_; }
    int removed() const   { return removed_; }
    int selected() const  { return selected_; }
    bool dragging() const { return dragging_; }
private:
    bool changed_, dragging_;
    int added_, removed_, selected_;
};

/* One stacked series in a time histogram; counts has one entry per bucket. */
class HistogramSeries {
public:
    HistogramSeries() : i_() {}
    HistogramSeries(std::string name, std::vector<float> counts, Tone tone = Tone::Neutral)
        : i_(), name_(std::move(name)), counts_(std::move(counts)) {
        i_.tone = detail::to_c(tone); sync();
    }
    void sync() {
        i_.name = name_.empty() ? nullptr : name_.c_str();
        i_.counts = counts_.empty() ? nullptr : &counts_[0];
    }
    const std::string& name() const { return name_; }
    std::vector<float>& counts() { return counts_; }
    cui_histogram_series& nativeRef() { sync(); return i_; }
private:
    mutable cui_histogram_series i_;
    std::string name_;
    std::vector<float> counts_;
};

class TimeHistogramOptions {
public:
    TimeHistogramOptions& width(Size v)  { o_.width = v.native(); return *this; }
    TimeHistogramOptions& height(float v){ o_.height = v; return *this; }
    TimeHistogramOptions& utc(bool v=true) { o_.utc = v; return *this; }
    const cui_time_histogram_opts& native() const { return o_; }
private:
    mutable cui_time_histogram_opts o_ = cui_time_histogram_opts();
};

class TimeHistogramResult {
public:
    TimeHistogramResult() : changed_(false), hovered_(-1) {}
    static TimeHistogramResult from(const cui_time_histogram_result& r) {
        TimeHistogramResult out; out.changed_ = r.selection_changed; out.hovered_ = r.hovered; return out;
    }
    bool selectionChanged() const { return changed_; }
    int hovered() const { return hovered_; }
private:
    bool changed_;
    int hovered_;
};

/* --------------------------------------------------------------------- */
/* Code review / version control - metric, problems, blame, commits       */
/* --------------------------------------------------------------------- */

/* A KPI card. `spark` needs at least two samples to be drawn. */
class MetricOptions {
public:
    MetricOptions& delta(float v)              { o_.delta = v; return *this; }
    MetricOptions& deltaLabel(std::string v)   { delta_ = std::move(v); return *this; }
    MetricOptions& spark(std::vector<float> v) { spark_ = std::move(v); return *this; }
    MetricOptions& icon(const char* v)         { icon_ = v ? v : ""; return *this; }
    MetricOptions& width(Size v)               { o_.width = v.native(); return *this; }
    MetricOptions& lowerIsBetter(bool v=true)  { o_.lower_is_better = v; return *this; }
    const cui_metric_opts& native() const {
        o_.delta_label = delta_.empty() ? nullptr : delta_.c_str();
        o_.spark = spark_.empty() ? nullptr : &spark_[0];
        o_.spark_count = static_cast<int>(spark_.size());
        o_.icon = icon_.empty() ? nullptr : icon_.c_str();
        return o_;
    }
private:
    mutable cui_metric_opts o_ = cui_metric_opts();
    std::string delta_, icon_;
    std::vector<float> spark_;
};

/* Compiler / linter diagnostic. CUI only needs these strings during the
 * call, but keeping them here makes the widget self-contained. */
class Diagnostic {
public:
    Diagnostic() : i_() { sync(); }
    Diagnostic(Severity sev, std::string message, std::string file = std::string(),
               int line = 0, int column = 0, std::string source = std::string(),
               std::string code = std::string())
        : i_(), message_(std::move(message)), file_(std::move(file)),
          source_(std::move(source)), code_(std::move(code)) {
        i_.severity = detail::to_c(sev);
        i_.line = line; i_.column = column;
        sync();
    }
    void sync() const {
        i_.message = message_.empty() ? nullptr : message_.c_str();
        i_.file    = file_.empty() ? nullptr : file_.c_str();
        i_.source  = source_.empty() ? nullptr : source_.c_str();
        i_.code    = code_.empty() ? nullptr : code_.c_str();
    }
    cui_diagnostic& nativeRef() { sync(); return i_; }
    const cui_diagnostic& native() const { sync(); return i_; }
    const std::string& message() const { return message_; }
    const std::string& file() const    { return file_; }
    int line() const    { return i_.line; }
    int column() const  { return i_.column; }
    void setSeverity(Severity v)      { i_.severity = detail::to_c(v); }
    void setMessage(std::string v)    { message_ = std::move(v); }
    void setFile(std::string v)       { file_ = std::move(v); }
    void setPosition(int line, int column) { i_.line = line; i_.column = column; }
    void setSource(std::string v)     { source_ = std::move(v); }
    void setCode(std::string v)       { code_ = std::move(v); }
private:
    mutable cui_diagnostic i_;
    std::string message_, file_, source_, code_;
};

class ProblemsOptions {
public:
    ProblemsOptions& width(Size v)      { o_.width = v.native(); return *this; }
    ProblemsOptions& height(float v)    { o_.height = v; return *this; }
    ProblemsOptions& noToolbar(bool v=true) { o_.no_toolbar = v; return *this; }
    const cui_problems_opts& native() const { return o_; }
private:
    mutable cui_problems_opts o_ = cui_problems_opts();
};

class ProblemsResult {
public:
    ProblemsResult() : selected_(-1), activated_(-1), shown_(0) {}
    static ProblemsResult from(const cui_problems_result& r) {
        ProblemsResult out; out.selected_ = r.selected; out.activated_ = r.activated;
        out.shown_ = r.shown; return out;
    }
    static ProblemsResult make(int selected, int activated, int shown) {
        ProblemsResult out; out.selected_ = selected; out.activated_ = activated;
        out.shown_ = shown; return out;
    }
    int selected() const  { return selected_; }
    int activated() const { return activated_; }
    int shown() const     { return shown_; }
private:
    int selected_, activated_, shown_;
};

/* One row of a commit graph. Parent indices refer to rows, -1 for none. */
class Commit {
public:
    Commit() : i_() { i_.parent[0] = i_.parent[1] = -1; sync(); }
    Commit(std::string hash, std::string message, std::string author,
           std::string date = std::string(), std::string refs = std::string(),
           int parent0 = -1, int parent1 = -1)
        : i_(), hash_(std::move(hash)), message_(std::move(message)),
          author_(std::move(author)), date_(std::move(date)), refs_(std::move(refs)) {
        i_.parent[0] = parent0; i_.parent[1] = parent1;
        sync();
    }
    void sync() const {
        i_.hash    = hash_.empty() ? nullptr : hash_.c_str();
        i_.message = message_.empty() ? nullptr : message_.c_str();
        i_.author  = author_.empty() ? nullptr : author_.c_str();
        i_.date    = date_.empty() ? nullptr : date_.c_str();
        i_.refs    = refs_.empty() ? nullptr : refs_.c_str();
    }
    cui_commit& nativeRef() { sync(); return i_; }
    const cui_commit& native() const { sync(); return i_; }
    const std::string& hash() const    { return hash_; }
    const std::string& message() const { return message_; }
    const std::string& author() const  { return author_; }
    int parent(int n) const { return i_.parent[n ? 1 : 0]; }
    void setParents(int p0, int p1 = -1) { i_.parent[0] = p0; i_.parent[1] = p1; }
private:
    mutable cui_commit i_;
    std::string hash_, message_, author_, date_, refs_;
};

class CommitGraphOptions {
public:
    CommitGraphOptions& width(Size v)   { o_.width = v.native(); return *this; }
    CommitGraphOptions& height(float v) { o_.height = v; return *this; }
    /* Pass a stable member to keep the selection outside the component. */
    CommitGraphOptions& selected(int* v) { o_.selected = v; return *this; }
    const cui_commit_graph_opts& native() const { return o_; }
private:
    mutable cui_commit_graph_opts o_ = cui_commit_graph_opts();
};

class CommitGraphResult {
public:
    CommitGraphResult() : clicked_(-1), activated_(-1), hovered_(-1) {}
    static CommitGraphResult from(const cui_commit_graph_result& r) {
        CommitGraphResult out; out.clicked_ = r.clicked; out.activated_ = r.activated;
        out.hovered_ = r.hovered; return out;
    }
    static CommitGraphResult make(int clicked, int activated, int hovered) {
        CommitGraphResult out; out.clicked_ = clicked; out.activated_ = activated;
        out.hovered_ = hovered; return out;
    }
    int clicked() const   { return clicked_; }
    int activated() const { return activated_; }
    int hovered() const   { return hovered_; }
private:
    int clicked_, activated_, hovered_;
};

/* Per-file coverage row. Zero branches means "not measured". */
class CoverageFile {
public:
    CoverageFile() : i_() {}
    CoverageFile(std::string path, int lines, int linesHit,
                 int branches = 0, int branchesHit = 0,
                 int functions = 0, int functionsHit = 0)
        : i_(), path_(std::move(path)) {
        i_.lines = lines; i_.lines_hit = linesHit;
        i_.branches = branches; i_.branches_hit = branchesHit;
        i_.functions = functions; i_.functions_hit = functionsHit;
        sync();
    }
    void sync() const { i_.path = path_.empty() ? nullptr : path_.c_str(); }
    cui_coverage_file& nativeRef() { sync(); return i_; }
    const cui_coverage_file& native() const { sync(); return i_; }
    const std::string& path() const { return path_; }
    void setPath(std::string v) { path_ = std::move(v); }
    void setCounts(int lines, int linesHit, int branches = -1, int branchesHit = -1,
                   int functions = -1, int functionsHit = -1) {
        i_.lines = lines; i_.lines_hit = linesHit;
        if (branches >= 0) i_.branches = branches;
        if (branchesHit >= 0) i_.branches_hit = branchesHit;
        if (functions >= 0) i_.functions = functions;
        if (functionsHit >= 0) i_.functions_hit = functionsHit;
    }
private:
    mutable cui_coverage_file i_;
    std::string path_;
};

class CoverageOptions {
public:
    CoverageOptions& width(Size v) { o_.width = v.native(); return *this; }
    CoverageOptions& height(float v) { o_.height = v; return *this; }
    CoverageOptions& thresholds(float low, float high) {
        o_.low = low; o_.high = high; return *this;
    }
    const cui_coverage_opts& native() const { return o_; }
private:
    mutable cui_coverage_opts o_ = cui_coverage_opts();
};

class CoverageResult {
public:
    CoverageResult() : activated_(-1), lines_(0.0f) {}
    static CoverageResult from(const cui_coverage_result& r) {
        CoverageResult out; out.activated_ = r.activated; out.lines_ = r.lines; return out;
    }
    static CoverageResult make(int activated, float lines) {
        CoverageResult out; out.activated_ = activated; out.lines_ = lines; return out;
    }
    int activated() const { return activated_; }
    float lines() const   { return lines_; }
private:
    int activated_;
    float lines_;
};

/* A blame gutter entry; `time` is Unix seconds. */
class BlameCommit {
public:
    BlameCommit() : i_() { sync(); }
    BlameCommit(std::string hash, std::string author, std::string summary,
                std::int64_t time = 0)
        : i_(), hash_(std::move(hash)), author_(std::move(author)),
          summary_(std::move(summary)) {
        i_.time = time;
        sync();
    }
    void sync() const {
        i_.hash    = hash_.empty() ? nullptr : hash_.c_str();
        i_.author  = author_.empty() ? nullptr : author_.c_str();
        i_.summary = summary_.empty() ? nullptr : summary_.c_str();
    }
    cui_blame_commit& nativeRef() { sync(); return i_; }
    const cui_blame_commit& native() const { sync(); return i_; }
    const std::string& hash() const    { return hash_; }
    const std::string& author() const  { return author_; }
    const std::string& summary() const { return summary_; }
    std::int64_t time() const { return i_.time; }
    void setHash(std::string v)    { hash_ = std::move(v); }
    void setAuthor(std::string v)  { author_ = std::move(v); }
    void setSummary(std::string v) { summary_ = std::move(v); }
    void setTime(std::int64_t v)   { i_.time = v; }
private:
    mutable cui_blame_commit i_;
    std::string hash_, author_, summary_;
};

class BlameOptions {
public:
    BlameOptions& width(Size v)      { o_.width = v.native(); return *this; }
    BlameOptions& height(float v)    { o_.height = v; return *this; }
    BlameOptions& lang(std::string v){ lang_ = std::move(v); return *this; }
    BlameOptions& now(std::int64_t v){ o_.now = v; return *this; }
    BlameOptions& firstLine(int v)   { o_.first_line = v; return *this; }
    const cui_blame_opts& native() const {
        o_.lang = lang_.empty() ? nullptr : lang_.c_str();
        return o_;
    }
private:
    mutable cui_blame_opts o_ = cui_blame_opts();
    std::string lang_;
};

class BlameResult {
public:
    BlameResult() : clicked_(-1), hovered_(-1) {}
    static BlameResult from(const cui_blame_result& r) {
        BlameResult out; out.clicked_ = r.clicked; out.hovered_ = r.hovered; return out;
    }
    static BlameResult make(int clicked, int hovered) {
        BlameResult out; out.clicked_ = clicked; out.hovered_ = hovered; return out;
    }
    int clicked() const { return clicked_; }
    int hovered() const { return hovered_; }
private:
    int clicked_, hovered_;
};

/* --------------------------------------------------------------------- */
/* Query builder / regex tester - filters and pattern testing             */
/* --------------------------------------------------------------------- */

/* A selectable field of a query. Choice values are kept as strings and their
 * pointer array is rebuilt on native() so no temporary addresses escape. */
class QueryField {
public:
    QueryField() : i_() {}
    QueryField(std::string name, QueryType type,
               std::vector<std::string> choices = std::vector<std::string>())
        : i_(), name_(std::move(name)), choices_(std::move(choices)) {
        i_.type = detail::to_c(type);
        sync();
    }
    void sync() const {
        i_.name = name_.empty() ? nullptr : name_.c_str();
        ptrs_.clear();
        for (std::size_t k = 0; k < choices_.size(); ++k)
            ptrs_.push_back(choices_[k].c_str());
        i_.choices = ptrs_.empty() ? nullptr : &ptrs_[0];
        i_.choice_count = static_cast<int>(choices_.size());
    }
    cui_query_field& nativeRef() { sync(); return i_; }
    const cui_query_field& native() const { sync(); return i_; }
    const std::string& name() const { return name_; }
    QueryType type() const {
        switch (i_.type) {
            case CUI_QUERY_NUMBER: return QueryType::Number;
            case CUI_QUERY_CHOICE: return QueryType::Choice;
            case CUI_QUERY_BOOL:   return QueryType::Bool;
            default:               return QueryType::Text;
        }
    }
    const std::vector<std::string>& choices() const { return choices_; }
    void setName(std::string v) { name_ = std::move(v); }
    void setChoices(std::vector<std::string> v) { choices_ = std::move(v); }
private:
    mutable cui_query_field i_;
    mutable std::vector<const char*> ptrs_;
    std::string name_;
    std::vector<std::string> choices_;
};

/* A rule or a group. CUI edits nodes in place, so the widget keeps an array
 * of these wrappers and passes their native references directly. */
class QueryNode {
public:
    QueryNode() : i_() { reset(0, true); }
    static QueryNode group(int depth, bool any = false) {
        QueryNode n; n.reset(depth, true); n.i_.any = any; return n;
    }
    static QueryNode rule(int depth, int field, int op, std::string value) {
        QueryNode n; n.reset(depth, false); n.i_.field = field; n.i_.op = op;
        n.setValue(std::move(value)); return n;
    }
    void reset(int depth, bool isGroup) {
        i_.depth = depth; i_.group = isGroup; i_.any = false;
        i_.field = 0; i_.op = 0; i_.value[0] = '\0';
    }
    int depth() const { return i_.depth; }
    bool isGroup() const { return i_.group; }
    bool any() const { return i_.any; }
    int field() const { return i_.field; }
    int op() const { return i_.op; }
    std::string value() const { return std::string(i_.value); }
    void setValue(std::string v) {
        std::size_t n = v.size() < sizeof(i_.value) - 1 ? v.size() : sizeof(i_.value) - 1;
        std::memcpy(i_.value, v.data(), n); i_.value[n] = '\0';
    }
    cui_query_node& nativeRef() { return i_; }
    const cui_query_node& native() const { return i_; }
private:
    cui_query_node i_;
};

class QueryOptions {
public:
    QueryOptions& width(Size v)     { o_.width = v.native(); return *this; }
    QueryOptions& maxDepth(int v)   { o_.max_depth = v; return *this; }
    QueryOptions& readOnly(bool v=true) { o_.read_only = v; return *this; }
    const cui_query_opts& native() const { return o_; }
private:
    mutable cui_query_opts o_ = cui_query_opts();
};

class QueryResult {
public:
    QueryResult() : changed_(false) {}
    static QueryResult from(bool changed) { QueryResult r; r.changed_ = changed; return r; }
    bool changed() const { return changed_; }
private:
    bool changed_;
};

/* A regex match with the fixed-size capture data copied out of CUI. */
class RegexMatch {
public:
    RegexMatch() : i_() {}
    static RegexMatch from(const cui_regex_match& m) { RegexMatch r; r.i_ = m; return r; }
    int start() const { return i_.start; }
    int end() const   { return i_.end; }
    int groups() const { return i_.groups; }
    int groupStart(int i) const { return i_.group_start[i]; }
    int groupEnd(int i) const   { return i_.group_end[i]; }
    std::string groupName(int i) const { return std::string(i_.group_name[i]); }
    const cui_regex_match& native() const { return i_; }
private:
    cui_regex_match i_;
};

class RegexSearchResult {
public:
    RegexSearchResult() : code_(0) {}
    static RegexSearchResult from(int code, const RegexMatch& match, std::string error) {
        RegexSearchResult r; r.code_ = code; r.match_ = match; r.error_ = std::move(error); return r;
    }
    int code() const        { return code_; }
    bool found() const      { return code_ == 1; }
    bool noMatch() const    { return code_ == 0; }
    bool invalidPattern() const { return code_ == -1; }
    bool tooComplex() const { return code_ == -2; }
    const RegexMatch& match() const { return match_; }
    const std::string& error() const { return error_; }
private:
    int code_;
    RegexMatch match_;
    std::string error_;
};

class RegexTesterOptions {
public:
    RegexTesterOptions& width(Size v) { o_.width = v.native(); return *this; }
    RegexTesterOptions& height(float v) { o_.height = v; return *this; }
    /* Pass a stable member to let CUI edit the flags in place. */
    RegexTesterOptions& flags(int* v) { o_.flags = v; return *this; }
    const cui_regex_tester_opts& native() const { return o_; }
private:
    mutable cui_regex_tester_opts o_ = cui_regex_tester_opts();
};

class RegexTesterResult {
public:
    RegexTesterResult() : valid_(false), matches_(0) {}
    static RegexTesterResult from(const cui_regex_tester_result& r) {
        RegexTesterResult out; out.valid_ = r.valid; out.matches_ = r.matches;
        if (r.error) out.error_ = r.error;
        return out;
    }
    static RegexTesterResult make(bool valid, int matches, std::string error) {
        RegexTesterResult out; out.valid_ = valid; out.matches_ = matches;
        out.error_ = std::move(error); return out;
    }
    bool valid() const { return valid_; }
    int matches() const { return matches_; }
    const std::string& error() const { return error_; }
private:
    bool valid_;
    int matches_;
    std::string error_;
};

/* --------------------------------------------------------------------- */
/* Visual editors - curve, gradient and timeline                          */
/* --------------------------------------------------------------------- */

/* A curve keyframe, edited in place by the curve/timeline editor. */
class CurveKey {
public:
    CurveKey() : i_() { i_.mode = CUI_CURVE_SMOOTH; }
    CurveKey(float x, float y, CurveMode mode = CurveMode::Smooth) : i_() {
        i_.x = x; i_.y = y; i_.mode = detail::to_c(mode);
    }
    float x() const { return i_.x; }
    float y() const { return i_.y; }
    float inDx() const { return i_.in_dx; }
    float inDy() const { return i_.in_dy; }
    float outDx() const { return i_.out_dx; }
    float outDy() const { return i_.out_dy; }
    CurveMode mode() const { return static_cast<CurveMode>(i_.mode); }
    void setX(float v) { i_.x = v; }
    void setY(float v) { i_.y = v; }
    void setHandles(float inDx, float inDy, float outDx, float outDy) {
        i_.in_dx = inDx; i_.in_dy = inDy; i_.out_dx = outDx; i_.out_dy = outDy;
    }
    void setMode(CurveMode v) { i_.mode = detail::to_c(v); }
    cui_curve_key& nativeRef() { return i_; }
    const cui_curve_key& native() const { return i_; }
private:
    cui_curve_key i_;
};

class CurveEditorOptions {
public:
    CurveEditorOptions& range(float xMin, float xMax, float yMin, float yMax) {
        o_.x_min = xMin; o_.x_max = xMax; o_.y_min = yMin; o_.y_max = yMax; return *this;
    }
    CurveEditorOptions& width(Size v)  { o_.width = v.native(); return *this; }
    CurveEditorOptions& height(float v){ o_.height = v; return *this; }
    CurveEditorOptions& formats(std::string x, std::string y) {
        xFormat_ = std::move(x); yFormat_ = std::move(y); return *this;
    }
    CurveEditorOptions& labels(std::string x, std::string y) {
        xLabel_ = std::move(x); yLabel_ = std::move(y); return *this;
    }
    CurveEditorOptions& selected(int* v) { o_.selected = v; return *this; }
    CurveEditorOptions& snap(bool v=true) { o_.snap = v; return *this; }
    CurveEditorOptions& playhead(float v, bool show = true) {
        o_.playhead = v; o_.show_playhead = show; return *this;
    }
    const cui_curve_opts& native() const {
        o_.x_format = xFormat_.empty() ? nullptr : xFormat_.c_str();
        o_.y_format = yFormat_.empty() ? nullptr : yFormat_.c_str();
        o_.x_label = xLabel_.empty() ? nullptr : xLabel_.c_str();
        o_.y_label = yLabel_.empty() ? nullptr : yLabel_.c_str();
        return o_;
    }
private:
    mutable cui_curve_opts o_ = cui_curve_opts();
    std::string xFormat_, yFormat_, xLabel_, yLabel_;
};

class CurveEditorResult {
public:
    CurveEditorResult() : changed_(false), hovered_(false), added_(-1), removed_(-1),
                          selected_(-1), hoverX_(0.0f), hoverY_(0.0f) {}
    static CurveEditorResult from(const cui_curve_result& r) {
        CurveEditorResult out; out.changed_ = r.changed; out.added_ = r.added;
        out.removed_ = r.removed; out.selected_ = r.selected; out.hovered_ = r.hovered;
        out.hoverX_ = r.hover_x; out.hoverY_ = r.hover_y; return out;
    }
    bool changed() const { return changed_; }
    int added() const { return added_; }
    int removed() const { return removed_; }
    int selected() const { return selected_; }
    bool hovered() const { return hovered_; }
    float hoverX() const { return hoverX_; }
    float hoverY() const { return hoverY_; }
private:
    bool changed_, hovered_;
    int added_, removed_, selected_;
    float hoverX_, hoverY_;
};

/* A gradient stop. The color is stored as a native CUI color. */
class GradientStop {
public:
    GradientStop() : i_() {}
    GradientStop(float pos, Color color) : i_() {
        i_.pos = pos; i_.color = color.native();
    }
    float pos() const { return i_.pos; }
    Color color() const { return Color::fromNative(i_.color); }
    void setPos(float v) { i_.pos = v; }
    void setColor(Color v) { i_.color = v.native(); }
    cui_gradient_stop& nativeRef() { return i_; }
    const cui_gradient_stop& native() const { return i_; }
private:
    cui_gradient_stop i_;
};

class GradientEditorOptions {
public:
    GradientEditorOptions& width(Size v)   { o_.width = v.native(); return *this; }
    GradientEditorOptions& height(float v) { o_.height = v; return *this; }
    GradientEditorOptions& selected(int* v){ o_.selected = v; return *this; }
    const cui_gradient_opts& native() const { return o_; }
private:
    mutable cui_gradient_opts o_ = cui_gradient_opts();
};

class GradientEditorResult {
public:
    GradientEditorResult() : changed_(false), added_(-1), removed_(-1), selected_(-1) {}
    static GradientEditorResult from(const cui_gradient_result& r) {
        GradientEditorResult out; out.changed_ = r.changed; out.added_ = r.added;
        out.removed_ = r.removed; out.selected_ = r.selected; return out;
    }
    bool changed() const { return changed_; }
    int added() const { return added_; }
    int removed() const { return removed_; }
    int selected() const { return selected_; }
private:
    bool changed_;
    int added_, removed_, selected_;
};

/* A timeline clip. CUI edits start/end/offset/selected in place. */
class TimelineClip {
public:
    TimelineClip() : i_() {}
    TimelineClip(std::string name, float start, float end, float offset = 0.0f)
        : i_(), name_(std::move(name)) {
        i_.start = start; i_.end = end; i_.offset = offset; sync();
    }
    void sync() const { i_.name = name_.empty() ? nullptr : name_.c_str(); }
    const std::string& name() const { return name_; }
    void setName(std::string v) { name_ = std::move(v); }
    float start() const  { return i_.start; }
    float end() const    { return i_.end; }
    float offset() const { return i_.offset; }
    bool selected() const { return i_.selected; }
    void setRange(float start, float end) { i_.start = start; i_.end = end; }
    void setSelected(bool v) { i_.selected = v; }
    cui_timeline_clip& nativeRef() { sync(); return i_; }
    const cui_timeline_clip& native() const { sync(); return i_; }
private:
    mutable cui_timeline_clip i_;
    std::string name_;
};

class TimelineView {
public:
    TimelineView() : v_() {}
    TimelineView(float start, float end, float scroll = 0.0f) : v_() {
        v_.start = start; v_.end = end; v_.scroll = scroll;
    }
    float start() const { return v_.start; }
    float end() const { return v_.end; }
    float scroll() const { return v_.scroll; }
    void set(float start, float end, float scroll = 0.0f) {
        v_.start = start; v_.end = end; v_.scroll = scroll;
    }
    cui_timeline_view& nativeRef() { return v_; }
private:
    cui_timeline_view v_;
};

/* A timeline track owns key and clip arrays plus the parallel bool selection
 * array. Arrays are preallocated to their capacity; `pull()` reads the counts
 * CUI wrote back after an edit. */
class TimelineTrack {
public:
    TimelineTrack(std::string name = std::string(), std::string icon = std::string(),
                  int depth = 0, int keyCapacity = 32, int clipCapacity = 16)
        : i_(), name_(std::move(name)), icon_(std::move(icon)),
          keys_(keyCapacity > 0 ? static_cast<std::size_t>(keyCapacity) : 1),
          clips_(clipCapacity > 0 ? static_cast<std::size_t>(clipCapacity) : 1),
          clipNames_(clipCapacity > 0 ? static_cast<std::size_t>(clipCapacity) : 1),
          keySelected_(new bool[keyCapacity > 0 ? static_cast<std::size_t>(keyCapacity) : 1]()),
          keyCapacity_(keyCapacity > 0 ? keyCapacity : 1),
          clipCapacity_(clipCapacity > 0 ? clipCapacity : 1),
          keyCount_(0), clipCount_(0) {
        i_.depth = depth;
        for (int k = 0; k < keyCapacity_; ++k) keySelected_[k] = false;
        sync();
    }
    void sync() {
        i_.name = name_.empty() ? nullptr : name_.c_str();
        i_.icon = icon_.empty() ? nullptr : icon_.c_str();
        i_.keys = keys_.empty() ? nullptr : &keys_[0].nativeRef();
        i_.key_count = keyCount_;
        i_.key_capacity = keyCapacity_;
        i_.key_selected = keySelected_.get();
        i_.clips = clips_.empty() ? nullptr : &clips_[0];
        for (int k = 0; k < clipCount_; ++k)
            clips_[k].name = clipNames_[k].empty() ? nullptr : clipNames_[k].c_str();
        i_.clip_count = clipCount_;
    }
    void pull() { keyCount_ = i_.key_count; clipCount_ = i_.clip_count; }
    void setNative(const cui_timeline_track& n) { i_ = n; }
    const std::string& name() const { return name_; }
    const std::string& icon() const { return icon_; }
    void setName(std::string v) { name_ = std::move(v); }
    void setIcon(std::string v) { icon_ = std::move(v); }
    int depth() const { return i_.depth; }
    void setDepth(int v) { i_.depth = v; }
    bool collapsed() const { return i_.collapsed; }
    bool muted() const { return i_.muted; }
    bool locked() const { return i_.locked; }
    void setCollapsed(bool v) { i_.collapsed = v; }
    void setMuted(bool v) { i_.muted = v; }
    void setLocked(bool v) { i_.locked = v; }
    int color() const { return i_.color; }
    void setColor(int series) { i_.color = static_cast<std::uint8_t>(series); }
    std::vector<CurveKey>& keys() { return keys_; }
    std::vector<cui_timeline_clip>& clips() { return clips_; }
    std::string clipName(int i) const { return clipNames_[i]; }
    int keyCount() const { return keyCount_; }
    int clipCount() const { return clipCount_; }
    void setKeyCount(int v) { keyCount_ = v; }
    void setClipCount(int v) { clipCount_ = v; }
    bool keySelected(int i) const { return keySelected_[i]; }
    void setKeySelected(int i, bool v) { keySelected_[i] = v; }
    bool addKey(CurveKey k) {
        if (keyCount_ >= keyCapacity_) return false;
        keys_[keyCount_++] = k; return true;
    }
    bool addClip(TimelineClip c) {
        if (clipCount_ >= clipCapacity_) return false;
        clips_[clipCount_] = c.native();
        clipNames_[clipCount_] = c.name();
        ++clipCount_;
        sync();
        return true;
    }
    cui_timeline_track& nativeRef() { sync(); return i_; }
private:
    mutable cui_timeline_track i_;
    std::string name_, icon_;
    std::vector<CurveKey> keys_;
    std::vector<cui_timeline_clip> clips_;
    std::vector<std::string> clipNames_;
    std::unique_ptr<bool[]> keySelected_;
    int keyCapacity_, clipCapacity_, keyCount_, clipCount_;
};

class TimelineEditorOptions {
public:
    TimelineEditorOptions& range(float start, float end) {
        o_.start = start; o_.end = end; return *this;
    }
    TimelineEditorOptions& fps(float v) { o_.fps = v; return *this; }
    TimelineEditorOptions& ruler(TimelineRuler v) { o_.ruler = detail::to_c(v); return *this; }
    TimelineEditorOptions& view(TimelineView* v) { o_.view = v ? &v->nativeRef() : nullptr; return *this; }
    TimelineEditorOptions& playRange(float* in, float* out) {
        o_.in = in; o_.out = out; return *this;
    }
    TimelineEditorOptions& current(int* track, int* key) {
        o_.current_track = track; o_.current_key = key; return *this;
    }
    TimelineEditorOptions& width(Size v)     { o_.width = v.native(); return *this; }
    TimelineEditorOptions& height(float v)   { o_.height = v; return *this; }
    TimelineEditorOptions& rowHeight(float v){ o_.row_height = v; return *this; }
    TimelineEditorOptions& trackWidth(float v){ o_.track_width = v; return *this; }
    TimelineEditorOptions& toggles(bool v=true) { o_.toggles = v; return *this; }
    TimelineEditorOptions& freeDrag(bool v=true){ o_.free_drag = v; return *this; }
    const cui_timeline_editor_opts& native() const { return o_; }
private:
    mutable cui_timeline_editor_opts o_ = cui_timeline_editor_opts();
};

class TimelineEditorResult {
public:
    TimelineEditorResult() {}
    static TimelineEditorResult from(const cui_timeline_editor_result& r) {
        TimelineEditorResult out; out.r_ = r; return out;
    }
    bool changed() const { return r_.changed; }
    bool timeChanged() const { return r_.time_changed; }
    bool scrubbing() const { return r_.scrubbing; }
    bool playToggled() const { return r_.play_toggled; }
    bool selectionChanged() const { return r_.selection_changed; }
    bool viewChanged() const { return r_.view_changed; }
    bool keysMoved() const { return r_.keys_moved; }
    int addedTrack() const { return r_.added_track; }
    int addedKey() const { return r_.added_key; }
    int removedKeys() const { return r_.removed_keys; }
    int removedClips() const { return r_.removed_clips; }
    int clipTrack() const { return r_.clip_track; }
    int clip() const { return r_.clip; }
    int toggled() const { return r_.toggled; }
    int currentTrack() const { return r_.current_track; }
    int currentKey() const { return r_.current_key; }
    int hoveredTrack() const { return r_.hovered_track; }
    int hoveredKey() const { return r_.hovered_key; }
private:
    cui_timeline_editor_result r_ = cui_timeline_editor_result();
};

/* --------------------------------------------------------------------- */
/* Developer panels (batch 27): pipeline, graph, tests, flags, API        */
/* --------------------------------------------------------------------- */

/* One CI/CD job. The widget keeps a contiguous native array of these. */
class PipelineJob {
public:
    PipelineJob() : stage_(0), status_(JobStatus::Pending), duration_(-1.0f),
                    allowFailure_(false) {}
    PipelineJob(std::string name, int stage, JobStatus status = JobStatus::Pending,
                float duration = -1.0f, bool allowFailure = false)
        : name_(std::move(name)), stage_(stage), status_(status),
          duration_(duration), allowFailure_(allowFailure) {}
    cui_pipeline_job native() const {
        cui_pipeline_job j = cui_pipeline_job();
        j.name = name_.empty() ? nullptr : name_.c_str();
        j.stage = stage_;
        j.status = to_c(status_);
        j.duration = duration_;
        j.allow_failure = allowFailure_;
        return j;
    }
    const std::string& name() const { return name_; }
    int stage() const { return stage_; }
    JobStatus status() const { return status_; }
    float duration() const { return duration_; }
    bool allowFailure() const { return allowFailure_; }
    void setName(std::string v)      { name_ = std::move(v); }
    void setStage(int v)             { stage_ = v; }
    void setStatus(JobStatus v)      { status_ = v; }
    void setDuration(float v)        { duration_ = v; }
    void setAllowFailure(bool v)     { allowFailure_ = v; }
private:
    std::string name_;
    int stage_;
    JobStatus status_;
    float duration_;
    bool allowFailure_;
};

class PipelineOptions {
public:
    PipelineOptions& width(Size v)   { o_.width = v.native(); return *this; }
    PipelineOptions& selected(int* v){ o_.selected = v; return *this; }
    const cui_pipeline_opts& native() const { return o_; }
private:
    mutable cui_pipeline_opts o_ = cui_pipeline_opts();
};

class PipelineResult {
public:
    PipelineResult() : clicked_(-1), hovered_(-1) {}
    static PipelineResult from(const cui_pipeline_result& r) {
        PipelineResult out; out.clicked_ = r.clicked; out.hovered_ = r.hovered; return out;
    }
    static PipelineResult make(int clicked, int hovered) {
        PipelineResult out; out.clicked_ = clicked; out.hovered_ = hovered; return out;
    }
    int clicked() const { return clicked_; }
    int hovered() const { return hovered_; }
private:
    int clicked_, hovered_;
};

/* A node of a dependency / call graph. Strings are held by the widget. */
class GraphNode {
public:
    GraphNode() : tone_(Tone::Neutral) {}
    GraphNode(std::string label, std::string detail = std::string(),
              Tone tone = Tone::Neutral)
        : label_(std::move(label)), detail_(std::move(detail)), tone_(tone) {}
    cui_graph_node native() const {
        cui_graph_node n = cui_graph_node();
        n.label = label_.empty() ? nullptr : label_.c_str();
        n.detail = detail_.empty() ? nullptr : detail_.c_str();
        n.tone = detail::to_c(tone_);
        return n;
    }
    const std::string& label() const  { return label_; }
    const std::string& detail() const { return detail_; }
    Tone tone() const { return tone_; }
    void setLabel(std::string v)  { label_ = std::move(v); }
    void setDetail(std::string v) { detail_ = std::move(v); }
    void setTone(Tone v)          { tone_ = v; }
private:
    std::string label_, detail_;
    Tone tone_;
};

class GraphEdge {
public:
    GraphEdge(int from = -1, int to = -1) : from_(from), to_(to) {}
    cui_graph_edge native() const {
        cui_graph_edge e = cui_graph_edge();
        e.from = from_; e.to = to_; return e;
    }
    int from() const { return from_; }
    int to() const   { return to_; }
    void setFrom(int v) { from_ = v; }
    void setTo(int v)   { to_ = v; }
private:
    int from_, to_;
};

class GraphOptions {
public:
    GraphOptions& width(Size v)    { o_.width = v.native(); return *this; }
    GraphOptions& height(float v)  { o_.height = v; return *this; }
    GraphOptions& topDown(bool v=true) { o_.top_down = v; return *this; }
    GraphOptions& selected(int* v) { o_.selected = v; return *this; }
    const cui_graph_opts& native() const { return o_; }
private:
    mutable cui_graph_opts o_ = cui_graph_opts();
};

class GraphResult {
public:
    GraphResult() : clicked_(-1), activated_(-1), hovered_(-1) {}
    static GraphResult from(const cui_graph_result& r) {
        GraphResult out; out.clicked_ = r.clicked; out.activated_ = r.activated;
        out.hovered_ = r.hovered; return out;
    }
    static GraphResult make(int clicked, int activated, int hovered) {
        GraphResult out; out.clicked_ = clicked; out.activated_ = activated;
        out.hovered_ = hovered; return out;
    }
    int clicked() const   { return clicked_; }
    int activated() const { return activated_; }
    int hovered() const   { return hovered_; }
private:
    int clicked_, activated_, hovered_;
};

/* A suite or test row. The widget keeps a contiguous native array. */
class TestItem {
public:
    TestItem() : depth_(0), status_(JobStatus::Pending), duration_(-1.0f) {}
    TestItem(std::string name, int depth, JobStatus status = JobStatus::Pending,
             float duration = -1.0f, std::string message = std::string())
        : name_(std::move(name)), message_(std::move(message)),
          depth_(depth), status_(status), duration_(duration) {}
    cui_test_item native() const {
        cui_test_item t = cui_test_item();
        t.name = name_.empty() ? nullptr : name_.c_str();
        t.depth = depth_;
        t.status = to_c(status_);
        t.duration = duration_;
        t.message = message_.empty() ? nullptr : message_.c_str();
        return t;
    }
    const std::string& name() const { return name_; }
    int depth() const { return depth_; }
    JobStatus status() const { return status_; }
    float duration() const { return duration_; }
    const std::string& message() const { return message_; }
    void setName(std::string v)     { name_ = std::move(v); }
    void setDepth(int v)            { depth_ = v; }
    void setStatus(JobStatus v)     { status_ = v; }
    void setDuration(float v)       { duration_ = v; }
    void setMessage(std::string v)  { message_ = std::move(v); }
private:
    std::string name_, message_;
    int depth_;
    JobStatus status_;
    float duration_;
};

class TestExplorerOptions {
public:
    TestExplorerOptions& width(Size v)   { o_.width = v.native(); return *this; }
    TestExplorerOptions& height(float v) { o_.height = v; return *this; }
    const cui_test_explorer_opts& native() const { return o_; }
private:
    mutable cui_test_explorer_opts o_ = cui_test_explorer_opts();
};

class TestExplorerResult {
public:
    TestExplorerResult()
        : selected_(-1), activated_(-1), run_(-1), runAll_(false),
          passed_(0), failed_(0), skipped_(0), total_(0) {}
    static TestExplorerResult from(const cui_test_explorer_result& r) {
        TestExplorerResult out;
        out.selected_ = r.selected; out.activated_ = r.activated; out.run_ = r.run;
        out.runAll_ = r.run_all; out.passed_ = r.passed; out.failed_ = r.failed;
        out.skipped_ = r.skipped; out.total_ = r.total;
        return out;
    }
    static TestExplorerResult make(int selected, int activated, int run, bool runAll,
                                   int passed, int failed, int skipped, int total) {
        TestExplorerResult out;
        out.selected_ = selected; out.activated_ = activated; out.run_ = run;
        out.runAll_ = runAll; out.passed_ = passed; out.failed_ = failed;
        out.skipped_ = skipped; out.total_ = total;
        return out;
    }
    int selected() const  { return selected_; }
    int activated() const { return activated_; }
    int run() const       { return run_; }
    bool runAll() const   { return runAll_; }
    int passed() const    { return passed_; }
    int failed() const    { return failed_; }
    int skipped() const   { return skipped_; }
    int total() const     { return total_; }
private:
    int selected_, activated_, run_;
    bool runAll_;
    int passed_, failed_, skipped_, total_;
};

/* A feature flag. CUI edits `on` / `rollout` in place, so the widget passes a
 * contiguous native array and syncs the changes back with pull(). */
class FeatureFlag {
public:
    enum { MaxEnvs = CUI_FLAG_ENVS };

    FeatureFlag() : on_(), rollout_() {}
    FeatureFlag(std::string key, std::string description = std::string())
        : key_(std::move(key)), description_(std::move(description)), on_(), rollout_() {}
    cui_feature_flag native() const {
        cui_feature_flag f = cui_feature_flag();
        f.key = key_.empty() ? nullptr : key_.c_str();
        f.description = description_.empty() ? nullptr : description_.c_str();
        for (int i = 0; i < MaxEnvs; ++i) { f.on[i] = on_[i]; f.rollout[i] = rollout_[i]; }
        return f;
    }
    void pull(const cui_feature_flag& f) {
        for (int i = 0; i < MaxEnvs; ++i) { on_[i] = f.on[i]; rollout_[i] = f.rollout[i]; }
    }
    const std::string& key() const         { return key_; }
    const std::string& description() const { return description_; }
    bool on(int env) const {
        return env >= 0 && env < MaxEnvs ? on_[env] : false;
    }
    int rollout(int env) const {
        return env >= 0 && env < MaxEnvs ? rollout_[env] : 0;
    }
    void setKey(std::string v)         { key_ = std::move(v); }
    void setDescription(std::string v) { description_ = std::move(v); }
    void setOn(int env, bool v)        { if (env >= 0 && env < MaxEnvs) on_[env] = v; }
    void setRollout(int env, int v)    { if (env >= 0 && env < MaxEnvs) rollout_[env] = v; }
private:
    std::string key_, description_;
    bool on_[MaxEnvs];
    int rollout_[MaxEnvs];
};

class FeatureFlagsOptions {
public:
    FeatureFlagsOptions& width(Size v)   { o_.width = v.native(); return *this; }
    FeatureFlagsOptions& height(float v) { o_.height = v; return *this; }
    const cui_feature_flags_opts& native() const { return o_; }
private:
    mutable cui_feature_flags_opts o_ = cui_feature_flags_opts();
};

class FeatureFlagsResult {
public:
    FeatureFlagsResult() : flag_(-1), env_(-1) {}
    static FeatureFlagsResult from(const cui_feature_flags_result& r) {
        FeatureFlagsResult out; out.flag_ = r.flag; out.env_ = r.env; return out;
    }
    static FeatureFlagsResult make(int flag, int env) {
        FeatureFlagsResult out; out.flag_ = flag; out.env_ = env; return out;
    }
    int flag() const { return flag_; }
    int env() const  { return env_; }
private:
    int flag_, env_;
};

/* One parameter of an API endpoint. */
class ApiParam {
public:
    ApiParam() : required_(false) {}
    ApiParam(std::string name, std::string in = std::string(),
             std::string type = std::string(), bool required = false,
             std::string description = std::string())
        : name_(std::move(name)), in_(std::move(in)), type_(std::move(type)),
          description_(std::move(description)), required_(required) {}
    cui_api_param native() const {
        cui_api_param p = cui_api_param();
        p.name = name_.empty() ? nullptr : name_.c_str();
        p.in = in_.empty() ? nullptr : in_.c_str();
        p.type = type_.empty() ? nullptr : type_.c_str();
        p.required = required_;
        p.description = description_.empty() ? nullptr : description_.c_str();
        return p;
    }
    const std::string& name() const        { return name_; }
    const std::string& in() const          { return in_; }
    const std::string& type() const        { return type_; }
    bool required() const                  { return required_; }
    const std::string& description() const { return description_; }
    void setName(std::string v)        { name_ = std::move(v); }
    void setIn(std::string v)          { in_ = std::move(v); }
    void setType(std::string v)        { type_ = std::move(v); }
    void setRequired(bool v)           { required_ = v; }
    void setDescription(std::string v) { description_ = std::move(v); }
private:
    std::string name_, in_, type_, description_;
    bool required_;
};

/* An endpoint grouped by tag. The native param array is rebuilt on demand. */
class ApiEndpoint {
public:
    ApiEndpoint()
        : deprecated_(false), i_() { i_.param_count = 0; }
    ApiEndpoint(std::string method, std::string path,
                std::string summary = std::string(), std::string tag = std::string(),
                bool deprecated = false, std::vector<ApiParam> params = std::vector<ApiParam>())
        : method_(std::move(method)), path_(std::move(path)),
          summary_(std::move(summary)), tag_(std::move(tag)),
          deprecated_(deprecated), params_(std::move(params)), i_() { i_.param_count = 0; }
    const cui_api_endpoint& native() const {
        i_.method = method_.empty() ? nullptr : method_.c_str();
        i_.path = path_.empty() ? nullptr : path_.c_str();
        i_.summary = summary_.empty() ? nullptr : summary_.c_str();
        i_.tag = tag_.empty() ? nullptr : tag_.c_str();
        i_.deprecated = deprecated_;
        nparams_.clear();
        for (std::size_t k = 0; k < params_.size(); ++k) nparams_.push_back(params_[k].native());
        i_.params = nparams_.empty() ? nullptr : &nparams_[0];
        i_.param_count = static_cast<int>(nparams_.size());
        return i_;
    }
    const std::string& method() const  { return method_; }
    const std::string& path() const    { return path_; }
    const std::string& summary() const { return summary_; }
    const std::string& tag() const     { return tag_; }
    bool deprecated() const            { return deprecated_; }
    const std::vector<ApiParam>& params() const { return params_; }
    std::vector<ApiParam>& params() { return params_; }
    void setMethod(std::string v)   { method_ = std::move(v); }
    void setPath(std::string v)     { path_ = std::move(v); }
    void setSummary(std::string v)  { summary_ = std::move(v); }
    void setTag(std::string v)      { tag_ = std::move(v); }
    void setDeprecated(bool v)      { deprecated_ = v; }
private:
    std::string method_, path_, summary_, tag_;
    bool deprecated_;
    std::vector<ApiParam> params_;
    mutable std::vector<cui_api_param> nparams_;
    mutable cui_api_endpoint i_;
};

class ApiExplorerOptions {
public:
    ApiExplorerOptions& width(Size v)   { o_.width = v.native(); return *this; }
    ApiExplorerOptions& height(float v) { o_.height = v; return *this; }
    ApiExplorerOptions& selected(int* v){ o_.selected = v; return *this; }
    const cui_api_explorer_opts& native() const { return o_; }
private:
    mutable cui_api_explorer_opts o_ = cui_api_explorer_opts();
};

class ApiExplorerResult {
public:
    ApiExplorerResult() : selected_(-1), tryIt_(-1) {}
    static ApiExplorerResult from(const cui_api_explorer_result& r) {
        ApiExplorerResult out; out.selected_ = r.selected; out.tryIt_ = r.try_it; return out;
    }
    static ApiExplorerResult make(int selected, int tryIt) {
        ApiExplorerResult out; out.selected_ = selected; out.tryIt_ = tryIt; return out;
    }
    int selected() const { return selected_; }
    int tryIt() const    { return tryIt_; }
private:
    int selected_, tryIt_;
};

/* --------------------------------------------------------------------- */
/* Foundations (batch 28): fonts, theme, localization, file dialog        */
/* --------------------------------------------------------------------- */

/* A loaded font handle. Built-in roles are available via Font::role(). */
class Font {
public:
    Font() : id_(-1) {}
    static Font fromNative(cui_font v) { Font f; f.id_ = v; return f; }
    static Font role(FontRole r)       { return fromNative(detail::to_c(r)); }
    cui_font native() const { return id_; }
    bool valid() const      { return id_ >= 0; }
private:
    explicit Font(cui_font v) : id_(v) {}
    cui_font id_;
};

/* Localization table. CUI keeps the pointer and reads it every frame, so a
 * Strings object must outlive the Frame::setStrings() call that uses it.
 * App::setStrings() stores a copy and applies it automatically each frame. */
class Strings {
public:
    Strings() : o_() { sync(); }
    Strings& months(const std::vector<std::string>& v)      { copy(month_, 12, v); sync(); return *this; }
    Strings& monthsShort(const std::vector<std::string>& v) { copy(monthShort_, 12, v); sync(); return *this; }
    Strings& weekdays(const std::vector<std::string>& v)    { copy(weekday_, 7, v); sync(); return *this; }
    Strings& weekdaysShort(const std::vector<std::string>& v) { copy(weekdayShort_, 7, v); sync(); return *this; }
    Strings& weekdaysMin(const std::vector<std::string>& v) { copy(weekdayMin_, 7, v); sync(); return *this; }
    Strings& today(std::string v) { today_ = std::move(v); sync(); return *this; }

    const std::string& month(int i) const      { return at(month_, 12, i); }
    const std::string& weekday(int i) const    { return at(weekday_, 7, i); }
    const std::string& today() const           { return today_; }

    static Strings fromNative(const cui_strings* s) {
        Strings out;
        if (!s) return out;
        for (int i = 0; i < 12; ++i) {
            if (s->month[i])       out.month_[i] = s->month[i];
            if (s->month_short[i]) out.monthShort_[i] = s->month_short[i];
        }
        for (int i = 0; i < 7; ++i) {
            if (s->weekday[i])       out.weekday_[i] = s->weekday[i];
            if (s->weekday_short[i]) out.weekdayShort_[i] = s->weekday_short[i];
            if (s->weekday_min[i])   out.weekdayMin_[i] = s->weekday_min[i];
        }
        if (s->today) out.today_ = s->today;
        out.sync();
        return out;
    }
    const cui_strings& native() const { sync(); return o_; }
private:
    void sync() const {
        for (int i = 0; i < 12; ++i) {
            o_.month[i]       = month_[i].empty() ? nullptr : month_[i].c_str();
            o_.month_short[i] = monthShort_[i].empty() ? nullptr : monthShort_[i].c_str();
        }
        for (int i = 0; i < 7; ++i) {
            o_.weekday[i]       = weekday_[i].empty() ? nullptr : weekday_[i].c_str();
            o_.weekday_short[i] = weekdayShort_[i].empty() ? nullptr : weekdayShort_[i].c_str();
            o_.weekday_min[i]   = weekdayMin_[i].empty() ? nullptr : weekdayMin_[i].c_str();
        }
        o_.today = today_.empty() ? nullptr : today_.c_str();
    }
    static void copy(std::string* dst, int n, const std::vector<std::string>& src) {
        for (int i = 0; i < n; ++i) dst[i] = i < static_cast<int>(src.size()) ? src[i] : std::string();
    }
    static const std::string& at(const std::string* a, int n, int i) {
        static const std::string empty;
        return i >= 0 && i < n ? a[i] : empty;
    }
    std::string month_[12], monthShort_[12];
    std::string weekday_[7], weekdayShort_[7], weekdayMin_[7];
    std::string today_;
    mutable cui_strings o_;
};

/* Non-owning view over the live cui_theme. Changes apply on the next frame.
 * Obtain it with Frame::theme(); the pointer belongs to the CUI context. */
class ThemeStyle {
public:
    explicit ThemeStyle(cui_theme* t = nullptr) : t_(t) {}
    bool valid() const    { return t_ != nullptr; }
    cui_theme* native() const { return t_; }

    ThemeStyle& radius(float control, float panel, float surface) {
        if (t_) { t_->radius_control = control; t_->radius_panel = panel; t_->radius_surface = surface; }
        return *this;
    }
    /* Corner radius of modal dialog / sheet panels, independent of card
     * surfaces so a dense UI can tighten dialogs without shrinking cards. */
    ThemeStyle& radiusDialog(float v) { if (t_) t_->radius_dialog = v; return *this; }
    ThemeStyle& controlHeights(float sm, float md, float lg) {
        if (t_) { t_->control_sm = sm; t_->control_md = md; t_->control_lg = lg; }
        return *this;
    }
    /* Density of input/select/scrub fields: horizontal text padding and the
     * padding on the icon side (usually kept a little wider). */
    ThemeStyle& fieldPadding(float text, float icon) {
        if (t_) { t_->field_pad = text; t_->field_pad_icon = icon; }
        return *this;
    }
    /* Density of property inspectors: row height, the width below which rows
     * stack label-over-editor, and the gap between the two columns. */
    ThemeStyle& inspector(float rowHeight, float stackWidth, float labelGap) {
        if (t_) { t_->insp_row = rowHeight; t_->insp_stack_width = stackWidth; t_->insp_gap = labelGap; }
        return *this;
    }
    ThemeStyle& textSizes(float xs, float sm, float body, float lg) {
        if (t_) { t_->text_xs = xs; t_->text_sm = sm; t_->text_body = body; t_->text_lg = lg; }
        return *this;
    }
    ThemeStyle& heading(int i, float size) {
        if (t_ && i >= 0 && i < 4) t_->heading[i] = size;
        return *this;
    }
    ThemeStyle& motion(float v)     { if (t_) t_->motion = v; return *this; }
    ThemeStyle& fontScale(float v)  { if (t_) t_->font_scale = v; return *this; }
    ThemeStyle& color(cui_token token, Color c) {
        if (t_ && token > CUI_TOKEN_NONE && token < CUI_TOKEN_COUNT) t_->colors[token] = c.native();
        return *this;
    }
    Color color(cui_token token) const {
        if (t_ && token > CUI_TOKEN_NONE && token < CUI_TOKEN_COUNT)
            return Color::fromNative(t_->colors[token]);
        return Color();
    }
    ThemeStyle& toneSky(Color c)    { if (t_) t_->tone_sky = c.native(); return *this; }
    ThemeStyle& toneTeal(Color c)   { if (t_) t_->tone_teal = c.native(); return *this; }
    ThemeStyle& toneGreen(Color c)  { if (t_) t_->tone_green = c.native(); return *this; }
    ThemeStyle& toneAmber(Color c)  { if (t_) t_->tone_amber = c.native(); return *this; }
    ThemeStyle& toneRose(Color c)   { if (t_) t_->tone_rose = c.native(); return *this; }
    ThemeStyle& toneOrchid(Color c) { if (t_) t_->tone_orchid = c.native(); return *this; }
    ThemeStyle& toneViolet(Color c) { if (t_) t_->tone_violet = c.native(); return *this; }

    float radiusControl() const  { return t_ ? t_->radius_control : 0.0f; }
    float radiusPanel() const    { return t_ ? t_->radius_panel : 0.0f; }
    float radiusSurface() const  { return t_ ? t_->radius_surface : 0.0f; }
    float radiusDialog() const   { return t_ ? t_->radius_dialog : 0.0f; }
    float fieldPadding() const   { return t_ ? t_->field_pad : 0.0f; }
    float fieldIconPadding() const { return t_ ? t_->field_pad_icon : 0.0f; }
    float inspectorRowHeight() const { return t_ ? t_->insp_row : 0.0f; }
    float inspectorStackWidth() const { return t_ ? t_->insp_stack_width : 0.0f; }
    float inspectorGap() const   { return t_ ? t_->insp_gap : 0.0f; }
    float motion() const         { return t_ ? t_->motion : 0.0f; }
    float fontScale() const      { return t_ ? t_->font_scale : 0.0f; }
    float textBody() const       { return t_ ? t_->text_body : 0.0f; }
private:
    cui_theme* t_;
};

enum class FileDialogKind { Open, Save, Folder };
inline cui_file_dialog_kind to_c(FileDialogKind v) {
    switch (v) {
        case FileDialogKind::Save:   return CUI_FILE_SAVE;
        case FileDialogKind::Folder: return CUI_FILE_FOLDER;
        default:                     return CUI_FILE_OPEN;
    }
}

class FileDialogOptions {
public:
    FileDialogOptions& kind(FileDialogKind v) { kind_ = v; return *this; }
    FileDialogOptions& title(std::string v) { title_ = std::move(v); return *this; }
    FileDialogOptions& filterName(std::string v) { filterName_ = std::move(v); return *this; }
    FileDialogOptions& filter(std::string v) { filter_ = std::move(v); return *this; }
    FileDialogOptions& defaultName(std::string v) { defaultName_ = std::move(v); return *this; }
    const cui_file_dialog_opts& native() const {
        o_.kind = to_c(kind_);
        o_.title = title_.empty() ? nullptr : title_.c_str();
        o_.filter_name = filterName_.empty() ? nullptr : filterName_.c_str();
        o_.filter = filter_.empty() ? nullptr : filter_.c_str();
        o_.default_name = defaultName_.empty() ? nullptr : defaultName_.c_str();
        return o_;
    }
private:
    FileDialogKind kind_ = FileDialogKind::Open;
    std::string title_, filterName_, filter_, defaultName_;
    mutable cui_file_dialog_opts o_ = cui_file_dialog_opts();
};

/* --------------------------------------------------------------------- */
/* Batch 30: DotChart / tool widgets / inspector / log line              */
/* --------------------------------------------------------------------- */

/* One dot-chart series: owned values + name, native() builds the view. */
class DotSeries {
public:
    DotSeries(std::vector<float> values, std::string name = std::string(), bool accent = false)
        : values_(std::move(values)), name_(std::move(name)), accent_(accent) {}
    cui_dot_series native() const {
        cui_dot_series s = cui_dot_series();
        s.values = values_.empty() ? nullptr : &values_[0];
        s.name = name_.empty() ? nullptr : name_.c_str();
        s.accent = accent_;
        return s;
    }
    std::vector<float>& values() { return values_; }
    const std::vector<float>& values() const { return values_; }
private:
    std::vector<float> values_;
    std::string name_;
    bool accent_;
};

class DotChartOptions {
public:
    DotChartOptions& width(Size v)       { o_.width = v.native(); return *this; }
    DotChartOptions& height(float v)     { o_.height = v; return *this; }
    DotChartOptions& rangeX(double lo, double hi) { o_.x_min = lo; o_.x_max = hi; return *this; }
    DotChartOptions& xUnits(AxisUnits v) { o_.x_units = detail::to_c(v); return *this; }
    DotChartOptions& xFormat(std::string v) { xFormat_ = std::move(v); return *this; }
    DotChartOptions& xStep(double v)     { o_.x_step = v; return *this; }
    DotChartOptions& range(float lo, float hi) { o_.min = lo; o_.max = hi; return *this; }
    DotChartOptions& format(std::string v){ format_ = std::move(v); return *this; }
    DotChartOptions& unit(std::string v) { unit_ = std::move(v); return *this; }
    DotChartOptions& pitch(float v)      { o_.pitch = v; return *this; }
    DotChartOptions& noGrid(bool v=true) { o_.no_grid = v; return *this; }
    DotChartOptions& noAxis(bool v=true) { o_.no_axis = v; return *this; }
    DotChartOptions& noReadout(bool v=true){ o_.no_readout = v; return *this; }
    DotChartOptions& annotations(std::vector<ChartAnnotation> v) { annotations_ = std::move(v); return *this; }
    const cui_dot_chart_opts& native() const {
        o_.x_format = xFormat_.empty() ? nullptr : xFormat_.c_str();
        o_.format = format_.empty() ? nullptr : format_.c_str();
        o_.unit = unit_.empty() ? nullptr : unit_.c_str();
        ann_native_.clear();
        for (std::size_t i = 0; i < annotations_.size(); ++i)
            ann_native_.push_back(annotations_[i].native());
        o_.annotations = ann_native_.empty() ? nullptr : &ann_native_[0];
        o_.annotation_count = static_cast<int>(ann_native_.size());
        return o_;
    }
private:
    mutable cui_dot_chart_opts o_ = cui_dot_chart_opts();
    std::string xFormat_, format_, unit_;
    std::vector<ChartAnnotation> annotations_;
    mutable std::vector<cui_chart_annotation> ann_native_;
};

class DotChartResult {
public:
    explicit DotChartResult(const cui_dot_chart_result& r = cui_dot_chart_result())
        : hovered_(r.hovered), x_(r.x), value_(r.value), clicked_(r.clicked) {}
    int hovered() const { return hovered_; }
    double x() const { return x_; }
    float value() const { return value_; }
    bool clicked() const { return clicked_; }
private:
    int hovered_; double x_; float value_; bool clicked_;
};

/* Dock item options: icon button with running dot + badge. */
class DockItemOptions {
public:
    DockItemOptions& color(Color v)  { color_ = v; return *this; }
    DockItemOptions& running(bool v=true) { o_.running = v; return *this; }
    DockItemOptions& badge(int v)    { o_.badge = v; return *this; }
    const cui_dock_item_opts& native() const {
        o_.color = color_.native();
        return o_;
    }
private:
    Color color_;
    mutable cui_dock_item_opts o_ = cui_dock_item_opts();
};

/* Control tile options. */
class TileOptions {
public:
    TileOptions& icon(std::string v)  { icon_ = std::move(v); return *this; }
    TileOptions& detail(std::string v){ detail_ = std::move(v); return *this; }
    TileOptions& color(Color v)       { color_ = v; return *this; }
    TileOptions& width(Size v)        { o_.width = v.native(); return *this; }
    TileOptions& wide(bool v=true)    { o_.wide = v; return *this; }
    const cui_tile_opts& native() const {
        o_.icon = icon_.empty() ? nullptr : icon_.c_str();
        o_.detail = detail_.empty() ? nullptr : detail_.c_str();
        o_.color = color_.native();
        return o_;
    }
private:
    std::string icon_, detail_;
    Color color_;
    mutable cui_tile_opts o_ = cui_tile_opts();
};

/* A log line read back from a LogBuffer: level + timestamp + owned text. */
class LogLine {
public:
    LogLine(LogLevel level, double time, std::string text)
        : level_(level), time_(time), text_(std::move(text)) {}
    LogLevel level() const { return level_; }
    double time() const { return time_; }
    const std::string& text() const { return text_; }
private:
    LogLevel level_; double time_; std::string text_;
};

/* --------------------------------------------------------------------- */
/* ContextDesc - descriptor for a headless cui_create context (batch 31)   */
/* --------------------------------------------------------------------- */
/* Use with Context to drive CUI without App: embed in Qt widgets, game
 * loops or custom main loops. Renderer/allocator are C ifaces supplied by
 * the caller (e.g. cui_sw_iface); ownership stays with the caller. */
class ContextDesc {
public:
    ContextDesc& theme(Theme v)         { d_.theme = detail::to_c(v); return *this; }
    ContextDesc& accent(Accent v)       { d_.accent = detail::to_c(v); return *this; }
    ContextDesc& direction(TextDirection v) { d_.direction = detail::to_c(v); return *this; }
    ContextDesc& noDefaultFonts(bool v) { d_.no_default_fonts = v; return *this; }
    ContextDesc& renderer(cui_renderer_iface r) { d_.renderer = r; return *this; }
    ContextDesc& allocator(cui_allocator a)     { d_.allocator = a; return *this; }

    /* Copy the desc into CUI's struct. The renderer/allocator ifaces are
     * plain value structs; their referenced user data must outlive ctx. */
    cui_ctx_desc native() const { return d_; }

private:
    cui_ctx_desc d_ = cui_ctx_desc();
};

/* --------------------------------------------------------------------- */
/* BoxStyle - fluent options for Column / Row / Card containers           */
/* --------------------------------------------------------------------- */
class BoxStyle {
public:
    BoxStyle& id(const char* v)       { o_.id = v; return *this; }
    BoxStyle& width(Size v)           { o_.width = v.native(); return *this; }
    BoxStyle& height(Size v)          { o_.height = v.native(); return *this; }
    BoxStyle& pad(float v)            { o_.pad = v; return *this; }
    BoxStyle& padX(float v)           { o_.pad_x = v; return *this; }
    BoxStyle& padY(float v)           { o_.pad_y = v; return *this; }
    BoxStyle& gap(float v)            { o_.gap = v; return *this; }
    BoxStyle& align(Align v)          { o_.align = detail::to_c(v); return *this; }
    BoxStyle& justify(Justify v)      { o_.justify = detail::to_c(v); return *this; }
    BoxStyle& bg(Color v)             { o_.bg = v.native(); return *this; }
    BoxStyle& borderColor(Color v)    { o_.border_color = v.native(); return *this; }
    BoxStyle& border(float v)         { o_.border = v; return *this; }
    BoxStyle& radius(float v)         { o_.radius = v; o_.radius_tl = o_.radius_tr =
                                          o_.radius_br = o_.radius_bl = v; return *this; }
    BoxStyle& scrollY(bool v = true)  { o_.scroll_y = v; return *this; }
    BoxStyle& clip(bool v = true)     { o_.clip = v; return *this; }
    BoxStyle& wrap(bool v = true)     { o_.wrap = v; return *this; }
    /* Constraint layout: min/max in logical pixels, plus grid column rules. */
    BoxStyle& minWidth(float v)       { o_.min_width = v; return *this; }
    BoxStyle& maxWidth(float v)       { o_.max_width = v; return *this; }
    BoxStyle& minHeight(float v)      { o_.min_height = v; return *this; }
    BoxStyle& maxHeight(float v)      { o_.max_height = v; return *this; }
    BoxStyle& columns(int v)          { o_.columns = v; return *this; }
    BoxStyle& minColumnWidth(float v) { o_.min_column_width = v; return *this; }
    BoxStyle& direction(LayoutDirection v) { o_.dir = detail::to_c(v); return *this; }
    BoxStyle& scrollX(bool v = true)  { o_.scroll_x = v; return *this; }

    const cui_box& native() const { return o_; }

private:
    // Value-initialization zeroes all fields, including the reserved '_'.
    cui_box o_ = cui_box();
};

/* --------------------------------------------------------------------- */
/* AppConfig - window/application creation options                        */
/* --------------------------------------------------------------------- */
class AppConfig {
public:
    AppConfig()
        : title_("CUI++ App"), width_(900), height_(620),
          min_width_(360), min_height_(280), fixed_size_(false),
          continuous_(false), follow_system_theme_(false), hidden_(false),
          theme_(Theme::Light), accent_(Accent::Violet) {}

    AppConfig& title(std::string v)              { title_ = std::move(v); return *this; }
    AppConfig& size(int w, int h)                { width_ = w; height_ = h; return *this; }
    AppConfig& minSize(int w, int h)             { min_width_ = w; min_height_ = h; return *this; }
    AppConfig& fixedSize(bool v = true)          { fixed_size_ = v; return *this; }
    AppConfig& continuous(bool v = true)         { continuous_ = v; return *this; }
    AppConfig& followSystemTheme(bool v = true)  { follow_system_theme_ = v; return *this; }
    AppConfig& hidden(bool v = true)             { hidden_ = v; return *this; }
    AppConfig& theme(Theme v)                    { theme_ = v; return *this; }
    AppConfig& accent(Accent v)                  { accent_ = v; return *this; }

    // CUI reads title only while creating the window; the returned view is
    // valid as long as this AppConfig (kept as a member of App) lives.
    cui_app_desc native() const {
        cui_app_desc d = cui_app_desc();
        d.title = title_.c_str();
        d.width = width_;
        d.height = height_;
        d.min_width = min_width_;
        d.min_height = min_height_;
        d.fixed_size = fixed_size_;
        d.continuous = continuous_;
        d.follow_system_theme = follow_system_theme_;
        d.hidden = hidden_;
        d.renderer = CUI_RENDERER_AUTO;
        d.theme = detail::to_c(theme_);
        d.accent = detail::to_c(accent_);
        return d;
    }

    const std::string& appTitle() const { return title_; }

private:
    std::string title_;
    int width_, height_;
    int min_width_, min_height_;
    bool fixed_size_, continuous_, follow_system_theme_, hidden_;
    Theme theme_;
    Accent accent_;
};

} // namespace cuiplus

#endif // CUIPLUS_TYPES_HPP
