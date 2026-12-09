/*
 * CUI++ - an OOP C++ wrapper for the CUI immediate-mode UI library
 * ================================================================
 *
 * Include this single header to use the whole framework:
 *
 *     #include <cui++/cui++.hpp>
 *
 * Design goals
 *   - Pure C++11. No Qt, no compiler-specific extensions.
 *   - Compiles with MSVC / MinGW-w64 / GCC / Clang and can be dropped into a
 *     Qt project (just add include/ to INCLUDEPATH and link libcui).
 *   - Retained widget tree for state + callbacks, with an optional per-frame
 *     immediate-mode hook for advanced cases.
 *
 * Layering (each header is self-contained):
 *   types.hpp   -> enums, Size, Color, BoxStyle, AppConfig
 *   frame.hpp   -> Frame (per-frame drawing context, the "cui_frame")
 *   widget.hpp  -> Widget / Container base classes, accessibility metadata,
 *                  tree services (find / remove / reparent)
 *   focus.hpp   -> FocusManager (retained-tree focus semantics, callbacks)
 *   widgets.hpp -> Button, Label, Toggle, Slider, TextInput, ...
 *   layout.hpp  -> Column, Row, Box, Flex, Grid, Stack, Card, ScrollView
 *   window.hpp  -> Window (root container)
 *   app.hpp     -> App (event loop around cui_app)
 *   context.hpp -> Context + SoftwareRenderer / GlRenderer (headless / embed)
 *
 * Opt-in add-ons (include explicitly when needed):
 *   binding.hpp -> Property<T>, ObservableVector<T>, BindingGroup, FormModel
 *   focus.hpp -> retained-tree focus semantics and accessibility metadata
 *   theme_sheet.hpp -> lightweight stylesheet + INI / flat-JSON serialization
 *   i18n.hpp -> catalogs, plural rules, locale number/date, RTL hooks
 *   settings.hpp -> scoped settings with INI / JSON persistence + migration
 *   undo.hpp -> command stack, mergeable commands, property/form tracking
 *   svg.hpp     -> text SVG rasterizer and Svg widget
 *   svg_binary.hpp -> .cuivg binary display-list runtime (no XML parsing)
 */
#ifndef CUIPLUS_HPP
#define CUIPLUS_HPP

#include "types.hpp"
#include "frame.hpp"
#include "widget.hpp"
#include "widgets.hpp"
#include "layout.hpp"
#include "window.hpp"
#include "app.hpp"
#include "context.hpp"

#endif // CUIPLUS_HPP
