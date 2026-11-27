/*
 * CUI++ - Window: the root content container of a native window
 * --------------------------------------------------------------
 * A Window is the single root widget mounted into an App. It is just a Column
 * with a title bar concept; the native chrome is owned by App/cui_app.
 */
#ifndef CUIPLUS_WINDOW_HPP
#define CUIPLUS_WINDOW_HPP

#include "layout.hpp"

namespace cuiplus {

class Window : public Column {
public:
    /* The native window already owns its pixel area. The root container must
     * fill it, otherwise a `Size::fill()` child resolves to zero height and
     * layout containers such as Dockspace silently render nothing. */
    explicit Window(std::string title = "",
                    BoxStyle style = BoxStyle().width(Size::fill()).height(Size::fill()))
        : Column(std::move(style)), title_(std::move(title)) {}

    const std::string& title() const { return title_; }
    void setTitle(std::string v) { title_ = std::move(v); }

private:
    std::string title_;
};

} // namespace cuiplus

#endif // CUIPLUS_WINDOW_HPP
