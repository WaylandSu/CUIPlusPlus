/*
 * CUI++ - Frame: the per-frame drawing context (the "cui_frame")
 * --------------------------------------------------------------
 * CUI is an immediate-mode library: every frame you call functions on a
 * cui_ctx*. Frame wraps that pointer in a typed, C++-friendly facade.
 *
 * Normal applications use the widget classes (Button, Label, Column, ...)
 * instead of calling Frame directly - each widget's paint() receives a Frame.
 * Frame is exposed so custom widgets can be written by deriving from Widget.
 */
#ifndef CUIPLUS_FRAME_HPP
#define CUIPLUS_FRAME_HPP

#include "types.hpp"

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace cuiplus {

/* --------------------------------------------------------------------- */
/* Scoped container guard - RAII around cui_*_begin / cui_*_end            */
/* --------------------------------------------------------------------- */
class BoxScope {
public:
    BoxScope(cui_ctx* ctx, const cui_box& opts, cui_dir dir) : ctx_(ctx) {
        cui_box o = opts;
        o.dir = dir;
        cui_box_begin(ctx_, &o);
    }
    ~BoxScope() { cui_box_end(ctx_); }

    BoxScope(const BoxScope&) = delete;
    BoxScope& operator=(const BoxScope&) = delete;

private:
    cui_ctx* ctx_;
};

class ScrollScope {
public:
    ScrollScope(cui_ctx* ctx, const cui_scroll_opts& opts) : ctx_(ctx) {
        cui_scroll_begin(ctx_, &opts);
    }
    ~ScrollScope() { cui_scroll_end(ctx_); }

    ScrollScope(const ScrollScope&) = delete;
    ScrollScope& operator=(const ScrollScope&) = delete;

private:
    cui_ctx* ctx_;
};

/* RAII around cui_button_group_begin / end (connected buttons). */
class ButtonGroupScope {
public:
    explicit ButtonGroupScope(cui_ctx* ctx) : ctx_(ctx) { cui_button_group_begin(ctx_); }
    ~ButtonGroupScope() { cui_button_group_end(ctx_); }

    ButtonGroupScope(const ButtonGroupScope&) = delete;
    ButtonGroupScope& operator=(const ButtonGroupScope&) = delete;

private:
    cui_ctx* ctx_;
};

/* RAII around the popup-style begin/end pairs used by menus and popovers.
 * CUI's `SCOPE_IF` macro runs both body and `end` only when `begin` returned
 * true; these guards reproduce exactly that rule. */
class PopoverScope {
public:
    PopoverScope(cui_ctx* ctx, const char* id, const cui_popover_opts& opts)
        : ctx_(cui_popover_begin(ctx, id, &opts) ? ctx : nullptr) {}
    ~PopoverScope() { if (ctx_) cui_popover_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    PopoverScope(const PopoverScope&) = delete;
    PopoverScope& operator=(const PopoverScope&) = delete;
private:
    cui_ctx* ctx_;
};

class MenuScope {
public:
    MenuScope(cui_ctx* ctx, const char* label, const cui_menu_opts& opts)
        : ctx_(cui_menu_begin(ctx, label, &opts) ? ctx : nullptr) {}
    ~MenuScope() { if (ctx_) cui_menu_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    MenuScope(const MenuScope&) = delete;
    MenuScope& operator=(const MenuScope&) = delete;
private:
    cui_ctx* ctx_;
};

class ContextMenuScope {
public:
    ContextMenuScope(cui_ctx* ctx, const char* id)
        : ctx_(cui_context_menu_begin(ctx, id) ? ctx : nullptr) {}
    ~ContextMenuScope() { if (ctx_) cui_context_menu_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    ContextMenuScope(const ContextMenuScope&) = delete;
    ContextMenuScope& operator=(const ContextMenuScope&) = delete;
private:
    cui_ctx* ctx_;
};

class MenuBarScope {
public:
    MenuBarScope(cui_ctx* ctx, const char* id, const cui_menu_bar_opts& opts)
        : ctx_(ctx) { cui_menu_bar_begin(ctx_, id, &opts); }
    ~MenuBarScope() { cui_menu_bar_end(ctx_); }
    MenuBarScope(const MenuBarScope&) = delete;
    MenuBarScope& operator=(const MenuBarScope&) = delete;
private:
    cui_ctx* ctx_;
};

class MenuBarMenuScope {
public:
    MenuBarMenuScope(cui_ctx* ctx, const char* label, const cui_menu_bar_menu_opts& opts)
        : ctx_(cui_menu_bar_menu_begin(ctx, label, &opts) ? ctx : nullptr) {}
    ~MenuBarMenuScope() { if (ctx_) cui_menu_bar_menu_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    MenuBarMenuScope(const MenuBarMenuScope&) = delete;
    MenuBarMenuScope& operator=(const MenuBarMenuScope&) = delete;
private:
    cui_ctx* ctx_;
};

/* Modal dialogs and sheets: `open` is owned by the widget and CUI writes
 * false into it when the user closes the overlay. */
class DialogScope {
public:
    DialogScope(cui_ctx* ctx, const char* title, bool* open, const cui_dialog_opts& opts)
        : ctx_(cui_dialog_begin(ctx, title, open, &opts) ? ctx : nullptr) {}
    ~DialogScope() { if (ctx_) cui_dialog_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    DialogScope(const DialogScope&) = delete;
    DialogScope& operator=(const DialogScope&) = delete;
private:
    cui_ctx* ctx_;
};

class DialogFooterScope {
public:
    explicit DialogFooterScope(cui_ctx* ctx) : ctx_(ctx) { cui_dialog_footer_begin(ctx_); }
    ~DialogFooterScope() { cui_dialog_footer_end(ctx_); }
    DialogFooterScope(const DialogFooterScope&) = delete;
    DialogFooterScope& operator=(const DialogFooterScope&) = delete;
private:
    cui_ctx* ctx_;
};

class SheetScope {
public:
    SheetScope(cui_ctx* ctx, const char* title, bool* open, const cui_sheet_opts& opts)
        : ctx_(cui_sheet_begin(ctx, title, open, &opts) ? ctx : nullptr) {}
    ~SheetScope() { if (ctx_) cui_sheet_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    SheetScope(const SheetScope&) = delete;
    SheetScope& operator=(const SheetScope&) = delete;
private:
    cui_ctx* ctx_;
};

/* Data display scopes: accordion / tree / virtual list / table. */
class AccordionScope {
public:
    AccordionScope(cui_ctx* ctx, const char* title, bool* open)
        : ctx_(cui_accordion_begin(ctx, title, open) ? ctx : nullptr) {}
    ~AccordionScope() { if (ctx_) cui_accordion_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    AccordionScope(const AccordionScope&) = delete;
    AccordionScope& operator=(const AccordionScope&) = delete;
private:
    cui_ctx* ctx_;
};

class TreeScope {
public:
    TreeScope(cui_ctx* ctx, const char* label, bool* open, const cui_tree_opts& opts)
        : ctx_(cui_tree_begin(ctx, label, open, &opts) ? ctx : nullptr) {}
    ~TreeScope() { if (ctx_) cui_tree_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    TreeScope(const TreeScope&) = delete;
    TreeScope& operator=(const TreeScope&) = delete;
private:
    cui_ctx* ctx_;
};

class VirtualListScope {
public:
    VirtualListScope(cui_ctx* ctx, const char* id, int count, float rowHeight,
                     Size height, int& first, int& last)
        : ctx_(ctx) {
        cui_virtual_list_begin(ctx_, id, count, rowHeight, height.native(), &first, &last);
    }
    ~VirtualListScope() { cui_virtual_list_end(ctx_); }
    VirtualListScope(const VirtualListScope&) = delete;
    VirtualListScope& operator=(const VirtualListScope&) = delete;
private:
    cui_ctx* ctx_;
};

class TableScope {
public:
    TableScope(cui_ctx* ctx, const char* id, const cui_table_column* columns,
               int columnCount, const cui_table_opts& opts)
        : ctx_(cui_table_begin_ex(ctx, id, columns, columnCount, &opts) ? ctx : nullptr) {}
    ~TableScope() { if (ctx_) cui_table_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    TableScope(const TableScope&) = delete;
    TableScope& operator=(const TableScope&) = delete;
private:
    cui_ctx* ctx_;
};

class ReasoningScope {
public:
    ReasoningScope(cui_ctx* ctx, const char* id, const cui_reasoning_opts& opts)
        : ctx_(cui_reasoning_begin(ctx, id, &opts) ? ctx : nullptr) {}
    ~ReasoningScope() { if (ctx_) cui_reasoning_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    ReasoningScope(const ReasoningScope&) = delete;
    ReasoningScope& operator=(const ReasoningScope&) = delete;
private:
    cui_ctx* ctx_;
};

class DataGridScope {
public:
    DataGridScope(cui_ctx* ctx, const char* id, const cui_grid_column* columns,
                  int columnCount, int rowCount, int* first, int* last,
                  const cui_grid_opts& opts)
        : ctx_(cui_data_grid_begin_ex(ctx, id, columns, columnCount, rowCount,
                                      first, last, &opts) ? ctx : nullptr) {}
    ~DataGridScope() { if (ctx_) cui_data_grid_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    DataGridScope(const DataGridScope&) = delete;
    DataGridScope& operator=(const DataGridScope&) = delete;
private:
    cui_ctx* ctx_;
};

class TreeTableScope {
public:
    TreeTableScope(cui_ctx* ctx, const char* id, const cui_grid_column* columns,
                   int columnCount, cui_tree_node* nodes, int nodeCount,
                   const cui_tree_table_opts& opts, cui_tree_table_events* events = nullptr)
        : ctx_(ctx), events_(events) {
        cui_tree_table_begin_ex(ctx, id, columns, columnCount, nodes, nodeCount, &opts);
    }
    ~TreeTableScope() {
        if (ctx_) {
            cui_tree_table_events ev = cui_tree_table_end(ctx_);
            if (events_) *events_ = ev;
        }
    }
    TreeTableScope(const TreeTableScope&) = delete;
    TreeTableScope& operator=(const TreeTableScope&) = delete;
private:
    cui_ctx* ctx_;
    cui_tree_table_events* events_;
};

class PathBarMenuScope {
public:
    PathBarMenuScope(cui_ctx* ctx, const char* id, int* segment)
        : ctx_(cui_path_bar_menu_begin(ctx, id, segment) ? ctx : nullptr) {}
    ~PathBarMenuScope() { if (ctx_) cui_path_bar_menu_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    PathBarMenuScope(const PathBarMenuScope&) = delete;
    PathBarMenuScope& operator=(const PathBarMenuScope&) = delete;
private:
    cui_ctx* ctx_;
};

/* Kanban board: the move is captured on destruction (cui_kanban_end).
 * Pass output pointers that stay alive past the scope's destructor. */
class KanbanScope {
public:
    KanbanScope(cui_ctx* ctx, const char* id, bool* moved, KanbanMove* move)
        : ctx_(ctx), moved_(moved), move_(move) { cui_kanban_begin(ctx_, id); }
    ~KanbanScope() {
        if (ctx_) {
            cui_kanban_move mv = cui_kanban_move();
            bool moved = cui_kanban_end(ctx_, &mv);
            if (moved_) *moved_ = moved;
            if (moved && move_) *move_ = KanbanMove(mv);
        }
    }
    KanbanScope(const KanbanScope&) = delete;
    KanbanScope& operator=(const KanbanScope&) = delete;
private:
    cui_ctx* ctx_;
    bool* moved_;
    KanbanMove* move_;
};

class KanbanColumnScope {
public:
    KanbanColumnScope(cui_ctx* ctx, const char* title, int cardCount,
                      const cui_kanban_column_opts& opts)
        : ctx_(ctx), add_(cui_kanban_column_begin_ex(ctx, title, cardCount, &opts)) {}
    ~KanbanColumnScope() { if (ctx_) cui_kanban_column_end(ctx_); }
    bool addClicked() const { return add_; }
    KanbanColumnScope(const KanbanColumnScope&) = delete;
    KanbanColumnScope& operator=(const KanbanColumnScope&) = delete;
private:
    cui_ctx* ctx_;
    bool add_;
};

class KanbanCardScope {
public:
    KanbanCardScope(cui_ctx* ctx, int cardId)
        : ctx_(ctx), clicked_(cui_kanban_card_begin(ctx, cardId)) {}
    ~KanbanCardScope() { if (ctx_) cui_kanban_card_end(ctx_); }
    bool clicked() const { return clicked_; }
    KanbanCardScope(const KanbanCardScope&) = delete;
    KanbanCardScope& operator=(const KanbanCardScope&) = delete;
private:
    cui_ctx* ctx_;
    bool clicked_;
};

/* --------------------------------------------------------------------- */
/* App chrome scopes: toolbar / status bar / dockspace / user menu         */
/* --------------------------------------------------------------------- */
class ToolbarScope {
public:
    ToolbarScope(cui_ctx* ctx, const char* id, const cui_toolbar_opts& opts)
        : ctx_(ctx) { cui_toolbar_begin(ctx_, id, &opts); }
    ~ToolbarScope() { cui_toolbar_end(ctx_); }
    ToolbarScope(const ToolbarScope&) = delete;
    ToolbarScope& operator=(const ToolbarScope&) = delete;
private:
    cui_ctx* ctx_;
};

class StatusBarScope {
public:
    StatusBarScope(cui_ctx* ctx, const char* id, const cui_status_bar_opts& opts)
        : ctx_(ctx) { cui_status_bar_begin(ctx_, id, &opts); }
    ~StatusBarScope() { cui_status_bar_end(ctx_); }
    StatusBarScope(const StatusBarScope&) = delete;
    StatusBarScope& operator=(const StatusBarScope&) = delete;
private:
    cui_ctx* ctx_;
};

class DockspaceScope {
public:
    DockspaceScope(cui_ctx* ctx, const char* id, const cui_dockspace_opts& opts)
        : ctx_(ctx) { cui_dockspace_begin_ex(ctx_, id, &opts); }
    ~DockspaceScope() { cui_dockspace_end(ctx_); }
    DockspaceScope(const DockspaceScope&) = delete;
    DockspaceScope& operator=(const DockspaceScope&) = delete;
private:
    cui_ctx* ctx_;
};

class DockPanelScope {
public:
    DockPanelScope(cui_ctx* ctx, const char* title, bool* open,
                   const cui_dock_panel_opts& opts)
        : ctx_(cui_dock_panel_begin_ex(ctx, title, open, &opts) ? ctx : nullptr) {}
    ~DockPanelScope() { if (ctx_) cui_dock_panel_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    DockPanelScope(const DockPanelScope&) = delete;
    DockPanelScope& operator=(const DockPanelScope&) = delete;
private:
    cui_ctx* ctx_;
};

class UserMenuScope {
public:
    UserMenuScope(cui_ctx* ctx, const char* name, const cui_user_menu_opts& opts)
        : ctx_(cui_user_menu_begin(ctx, name, &opts) ? ctx : nullptr) {}
    ~UserMenuScope() { if (ctx_) cui_user_menu_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    UserMenuScope(const UserMenuScope&) = delete;
    UserMenuScope& operator=(const UserMenuScope&) = delete;
private:
    cui_ctx* ctx_;
};

/* --------------------------------------------------------------------- */
/* Disclosure / presentation scopes                                        */
/* --------------------------------------------------------------------- */
class SplitScope {
public:
    SplitScope(cui_ctx* ctx, const char* id, float* ratio, const cui_split_opts& opts)
        : ctx_(ctx) { cui_split_begin(ctx_, id, ratio, &opts); }
    ~SplitScope() { cui_split_end(ctx_); }
    void next() { cui_split_next(ctx_); }
    SplitScope(const SplitScope&) = delete;
    SplitScope& operator=(const SplitScope&) = delete;
private:
    cui_ctx* ctx_;
};

class CarouselScope {
public:
    CarouselScope(cui_ctx* ctx, const char* id, int count, int* index,
                  const cui_carousel_opts& opts)
        : ctx_(cui_carousel_begin(ctx, id, count, index, &opts) ? ctx : nullptr) {}
    ~CarouselScope() { if (ctx_) cui_carousel_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    void slideBegin() { if (ctx_) cui_carousel_slide_begin(ctx_); }
    void slideEnd()   { if (ctx_) cui_carousel_slide_end(ctx_); }
    CarouselScope(const CarouselScope&) = delete;
    CarouselScope& operator=(const CarouselScope&) = delete;
private:
    cui_ctx* ctx_;
};

/* Card stack end reports the direction the top card was flicked (-1/1). */
class CardStackScope {
public:
    CardStackScope(cui_ctx* ctx, const char* id, int count,
                   const cui_card_stack_opts& opts, int* flick)
        : ctx_(ctx), flick_(flick) { cui_card_stack_begin(ctx_, id, count, &opts); }
    ~CardStackScope() {
        if (ctx_) {
            int f = cui_card_stack_end(ctx_);
            if (flick_) *flick_ = f;
        }
    }
    static void itemBegin(cui_ctx* ctx, int depth) { cui_card_stack_item_begin(ctx, depth); }
    static void itemEnd(cui_ctx* ctx)              { cui_card_stack_item_end(ctx); }
    CardStackScope(const CardStackScope&) = delete;
    CardStackScope& operator=(const CardStackScope&) = delete;
private:
    cui_ctx* ctx_;
    int* flick_;
};

class SpotlightScope {
public:
    SpotlightScope(cui_ctx* ctx, const char* id, const cui_spotlight_opts& opts)
        : ctx_(ctx) { cui_spotlight_begin(ctx_, id, &opts); }
    ~SpotlightScope() { cui_spotlight_end(ctx_); }
    SpotlightScope(const SpotlightScope&) = delete;
    SpotlightScope& operator=(const SpotlightScope&) = delete;
private:
    cui_ctx* ctx_;
};

class HoverCardScope {
public:
    HoverCardScope(cui_ctx* ctx, const char* id, const cui_hover_card_opts& opts)
        : ctx_(cui_hover_card_begin(ctx, id, &opts) ? ctx : nullptr) {}
    ~HoverCardScope() { if (ctx_) cui_hover_card_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    HoverCardScope(const HoverCardScope&) = delete;
    HoverCardScope& operator=(const HoverCardScope&) = delete;
private:
    cui_ctx* ctx_;
};

/* macOS-style dock: a row of icons that magnify under the pointer. */
class DockScope {
public:
    DockScope(cui_ctx* ctx, const char* id, float size, float magnify)
        : ctx_(ctx) {
        cui_dock_opts o = cui_dock_opts();
        o.size = size; o.magnify = magnify;
        cui_dock_begin(ctx_, id, &o);
    }
    ~DockScope() { cui_dock_end(ctx_); }
    /* Returns true when the item was clicked this frame. */
    bool item(const char* icon, const char* label, const DockItemOptions& opts) {
        return cui_dock_item_ex(ctx_, icon, label, &opts.native());
    }
    void separator() { cui_dock_separator(ctx_); }
    DockScope(const DockScope&) = delete;
    DockScope& operator=(const DockScope&) = delete;
private:
    cui_ctx* ctx_;
};

class ExpandableCardScope {
public:
    ExpandableCardScope(cui_ctx* ctx, const char* title, bool* open,
                        const cui_expandable_card_opts& opts)
        : ctx_(cui_expandable_card_begin(ctx, title, open, &opts) ? ctx : nullptr) {}
    ~ExpandableCardScope() { if (ctx_) cui_expandable_card_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    ExpandableCardScope(const ExpandableCardScope&) = delete;
    ExpandableCardScope& operator=(const ExpandableCardScope&) = delete;
private:
    cui_ctx* ctx_;
};

/* Reorder end reports whether the order array changed. */
class ReorderScope {
public:
    ReorderScope(cui_ctx* ctx, const char* id, int* order, int count, bool* changed)
        : ctx_(ctx), changed_(changed) { cui_reorder_begin(ctx_, id, order, count); }
    ~ReorderScope() {
        if (ctx_ && changed_) *changed_ = cui_reorder_end(ctx_);
    }
    static void itemBegin(cui_ctx* ctx, int position) { cui_reorder_item_begin(ctx, position); }
    static void itemEnd(cui_ctx* ctx)                 { cui_reorder_item_end(ctx); }
    ReorderScope(const ReorderScope&) = delete;
    ReorderScope& operator=(const ReorderScope&) = delete;
private:
    cui_ctx* ctx_;
    bool* changed_;
};

/* Swipe end reports the chosen action index. */
class SwipeItemScope {
public:
    SwipeItemScope(cui_ctx* ctx, const char* id,
                   const cui_swipe_action* left, int left_count,
                   const cui_swipe_action* right, int right_count, int* action)
        : ctx_(ctx), action_(action) {
        cui_swipe_item_begin(ctx_, id, left, left_count, right, right_count);
    }
    ~SwipeItemScope() {
        if (ctx_ && action_) *action_ = cui_swipe_item_end(ctx_);
    }
    SwipeItemScope(const SwipeItemScope&) = delete;
    SwipeItemScope& operator=(const SwipeItemScope&) = delete;
private:
    cui_ctx* ctx_;
    int* action_;
};

/* --------------------------------------------------------------------- */
/* Node editor scopes: editor -> node -> pin / content rows                */
/* --------------------------------------------------------------------- */

/* Editors do not nest in CUI; begin_ex returns false in that case and no
 * matching end must be called. */
class NodeEditorScope {
public:
    /* C++ convenience overload: the view is updated in place. */
    NodeEditorScope(cui_ctx* ctx, const char* id, NodeView& view,
                    const NodeEditorOptions& opts)
        : ctx_(cui_node_editor_begin_ex(ctx, id, &view.nativeRef(), &opts.native())
                   ? ctx : nullptr) {}
    /* Native escape hatch for callers holding CUI structs directly. */
    NodeEditorScope(cui_ctx* ctx, const char* id, cui_node_view* view,
                    const cui_node_editor_opts& opts)
        : ctx_(cui_node_editor_begin_ex(ctx, id, view, &opts) ? ctx : nullptr) {}
    ~NodeEditorScope() { if (ctx_) cui_node_editor_end(ctx_); }
    bool open() const { return ctx_ != nullptr; }
    NodeEditorScope(const NodeEditorScope&) = delete;
    NodeEditorScope& operator=(const NodeEditorScope&) = delete;
private:
    cui_ctx* ctx_;
};

/* A card on the canvas. begin always opens a scope (even outside an editor,
 * where it becomes inert); its bool result is the selection state. */
class NodeScope {
public:
    NodeScope(cui_ctx* ctx, int nodeId, float* x, float* y, const char* title,
              const NodeOptions& opts)
        : ctx_(ctx), selected_(cui_node_begin_ex(ctx, nodeId, x, y, title, &opts.native())) {}
    NodeScope(cui_ctx* ctx, int nodeId, float* x, float* y, const char* title,
              const cui_node_opts& opts)
        : ctx_(ctx), selected_(cui_node_begin_ex(ctx, nodeId, x, y, title, &opts)) {}
    ~NodeScope() { if (ctx_) cui_node_end(ctx_); }
    bool selected() const { return selected_; }
    NodeScope(const NodeScope&) = delete;
    NodeScope& operator=(const NodeScope&) = delete;
private:
    cui_ctx* ctx_;
    bool selected_;
};

/* A row inside a card for ordinary widgets; they are laid out at 100% and
 * scaled with the editor zoom. */
class NodeContentScope {
public:
    explicit NodeContentScope(cui_ctx* ctx) : ctx_(ctx) { cui_node_content_begin(ctx_); }
    ~NodeContentScope() { cui_node_content_end(ctx_); }
    NodeContentScope(const NodeContentScope&) = delete;
    NodeContentScope& operator=(const NodeContentScope&) = delete;
private:
    cui_ctx* ctx_;
};

/* RAII clip region: cui_push_clip / cui_pop_clip are always balanced. */
class ClipScope {
public:
    explicit ClipScope(cui_ctx* ctx, cui_rect r) : ctx_(ctx) { cui_push_clip(ctx_, r); }
    explicit ClipScope(cui_ctx* ctx, const Rect& r) : ctx_(ctx) { cui_push_clip(ctx_, r.native()); }
    ~ClipScope() { if (ctx_) cui_pop_clip(ctx_); }
    ClipScope(const ClipScope&) = delete;
    ClipScope& operator=(const ClipScope&) = delete;
private:
    cui_ctx* ctx_;
};

class Frame; // forward declaration for the canvas painter callback

/* Callback for Canvas: paint yourself into the given rectangle. */
typedef std::function<void(Frame&, const Rect&)> CanvasPainter;

/* --------------------------------------------------------------------- */
/* Frame - the immediate-mode context for one frame                       */
/* --------------------------------------------------------------------- */
class Frame {
public:
    explicit Frame(cui_ctx* ctx) : ctx_(ctx) {}

    /* ---------- native access (escape hatch for advanced users) -------- */
    cui_ctx* native() const { return ctx_; }

    /* ---------- frame / input queries ---------------------------------- */
    float deltaTime() const          { return cui_delta_time(ctx_); }
    double time() const              { return cui_time(ctx_); }
    cui_vec2 mousePos() const        { return cui_mouse_pos(ctx_); }
    cui_vec2 viewportSize() const    { return cui_viewport_size(ctx_); }
    cui_id lastId() const            { return cui_last_id(ctx_); }
    bool keyPressed(cui_key k) const { return cui_key_pressed(ctx_, k); }
    bool keyDown(cui_key k) const    { return cui_key_down(ctx_, k); }
    bool shortcut(int mods, cui_key k) const { return cui_shortcut(ctx_, mods, k); }
    bool mouseClicked(cui_mouse_button b) const { return cui_mouse_clicked(ctx_, b); }
    void redraw()                    { cui_request_redraw(ctx_); }

    /* ---------- foundations: context / scheduling queries -------------- */
    std::uint64_t frameCount() const { return cui_frame_count(ctx_); }
    bool needsRedraw() const         { return cui_needs_redraw(ctx_); }
    float nextWakeup() const         { return cui_next_wakeup(ctx_); }
    void requestWakeup(float seconds){ cui_request_wakeup(ctx_, seconds); }
    int keyMods() const              { return cui_key_mods(ctx_); }
    bool mouseDown(MouseButton b) const   { return cui_mouse_down(ctx_, detail::to_c(b)); }
    bool mouseClicked(MouseButton b) const{ return cui_mouse_clicked(ctx_, detail::to_c(b)); }
    bool wantsKeyboard() const       { return cui_wants_keyboard(ctx_); }
    bool wantsMouse() const          { return cui_wants_mouse(ctx_); }
    bool isDisabled() const          { return cui_is_disabled(ctx_); }
    int droppedFileCount() const     { return cui_dropped_file_count(ctx_); }
    const char* droppedFile(int i) const { return cui_dropped_file(ctx_, i); }
    bool fileDragActive() const      { return cui_file_drag_active(ctx_); }

    /* Identity scopes: push/pop id so children get namespaced identities. */
    /* Move-only so it can be returned from idScope() in C++11. */
    class IdScope {
    public:
        IdScope(cui_ctx* ctx, const char* id) : ctx_(ctx) { cui_push_id(ctx_, id); }
        ~IdScope() { if (ctx_) cui_pop_id(ctx_); }
        IdScope(IdScope&& other) : ctx_(other.ctx_) { other.ctx_ = nullptr; }
        IdScope& operator=(IdScope&& other) {
            if (this != &other) { if (ctx_) cui_pop_id(ctx_); ctx_ = other.ctx_; other.ctx_ = nullptr; }
            return *this;
        }
        IdScope(const IdScope&) = delete;
        IdScope& operator=(const IdScope&) = delete;
    private:
        cui_ctx* ctx_;
    };
    IdScope idScope(const char* id) { return IdScope(ctx_, id); }
    void pushIdInt(int v) { cui_push_id_int(ctx_, v); }

    /* Disable scope: every widget drawn inside is non-interactive. Move-only
     * so it can be returned from disabledScope() in C++11. */
    class DisabledScope {
    public:
        DisabledScope(cui_ctx* ctx, bool disabled) : ctx_(ctx) { cui_push_disabled(ctx_, disabled); }
        ~DisabledScope() { if (ctx_) cui_pop_disabled(ctx_); }
        DisabledScope(DisabledScope&& other) : ctx_(other.ctx_) { other.ctx_ = nullptr; }
        DisabledScope& operator=(DisabledScope&& other) {
            if (this != &other) { if (ctx_) cui_pop_disabled(ctx_); ctx_ = other.ctx_; other.ctx_ = nullptr; }
            return *this;
        }
        DisabledScope(const DisabledScope&) = delete;
        DisabledScope& operator=(const DisabledScope&) = delete;
    private:
        cui_ctx* ctx_;
    };
    DisabledScope disabledScope(bool disabled) { return DisabledScope(ctx_, disabled); }

    /* Persistent per-id storage: zeroed on first use, freed after ~300 idle
     * frames. Great for cached data owned by custom widgets. */
    void* state(cui_id id, std::size_t size) { return cui_state(ctx_, id, size); }
    /* Register a destructor invoked when an idle state block is freed.
     * Keep the callback alive for at least as long as the state id. */
    void stateOnFree(cui_id id, void (*fn)(cui_ctx*, void*)) { cui_state_on_free(ctx_, id, fn); }

    /* ---------- input injection / platform services (batch 29) ---------- */
    /* Synthetic input for headless tests / automation. */
    void injectMouseMove(float x, float y) { cui_input_mouse_move(ctx_, x, y); }
    void injectMouseButton(MouseButton b, bool down) { cui_input_mouse_button(ctx_, detail::to_c(b), down); }
    void injectMouseLeave() { cui_input_mouse_leave(ctx_); }
    void injectScroll(float dx, float dy) { cui_input_scroll(ctx_, dx, dy); } /* lines; +dy up */
    void injectKey(Key k, bool down, int mods = 0) { cui_input_key(ctx_, detail::to_c(k), down, mods); }
    void injectText(const std::string& utf8) { cui_input_text(ctx_, utf8.c_str()); }
    void injectFocus(bool focused) { cui_input_focus(ctx_, focused); }
    void injectFileHover(bool hovering, float x, float y) { cui_input_file_hover(ctx_, hovering, x, y); }
    /* Paths are UTF-8 and copied by CUI, but the pointer table must be stable
     * during the call — build it from a local vector of stable c_str(). */
    void injectFileDrop(const std::vector<std::string>& paths, float x, float y) {
        std::vector<const char*> ptrs;
        ptrs.reserve(paths.size());
        for (std::size_t i = 0; i < paths.size(); ++i) ptrs.push_back(paths[i].c_str());
        cui_input_file_drop(ctx_, ptrs.empty() ? 0 : &ptrs[0], static_cast<int>(ptrs.size()), x, y);
    }

    /* Clipboard + cursor live near the end of this class (setClipboard /
     * getClipboard / cursor) and go through the platform iface installed by
     * the backend. */

    /* Low-level escape hatch: override the renderer / platform / viewport.
     * Ownership of the iface structs stays with the caller. */
    void setViewport(float w, float h, float scale) { cui_set_viewport(ctx_, w, h, scale); }
    void setRenderer(const cui_renderer_iface* r) { cui_set_renderer(ctx_, r); }
    void setPlatform(const cui_platform_iface* p) { cui_set_platform(ctx_, p); }

    /* ---------- text ---------------------------------------------------- */
    void text(const std::string& s) {
        cui_text_opts o = cui_text_opts();
        cui_text_ex(ctx_, s.c_str(), &o);
    }
    void text(const std::string& s, const TextStyle& style) {
        cui_text_ex(ctx_, s.c_str(), &style.native());
    }
    void heading(const std::string& s, int level = 1) { cui_heading(ctx_, s.c_str(), level); }
    void label(const std::string& s)                  { cui_label(ctx_, s.c_str()); }
    void secondary(const std::string& s)              { cui_secondary(ctx_, s.c_str()); }
    void muted(const std::string& s)                  { cui_muted(ctx_, s.c_str()); }
    void code(const std::string& s)                   { cui_code(ctx_, s.c_str()); }
    void kbd(const std::string& keys)                 { cui_kbd(ctx_, keys.c_str()); }
    bool link(const std::string& s)                   { return cui_link(ctx_, s.c_str()); }
    void icon(const char* name, float size = 16.0f, Color color = Color::unset()) {
        cui_icon(ctx_, name, size, color.native());
    }
    void textf(const char* fmt, ...) {
        char buf[1024];
        va_list ap;
        va_start(ap, fmt);
        std::vsnprintf(buf, sizeof buf, fmt, ap);
        va_end(ap);
        text(buf);
    }

    /* ---------- buttons ------------------------------------------------- */
    bool button(const std::string& label, ButtonStyle style = ButtonStyle::Default,
                ControlSize size = ControlSize::Medium, const char* icon = nullptr,
                const char* tooltip = nullptr, bool disabled = false) {
        ButtonOptions o;
        o.variant(style).size(size).icon(icon).tooltip(tooltip).disabled(disabled);
        return button(label, o);
    }
    bool button(const std::string& label, const ButtonOptions& opts) {
        return cui_button_ex(ctx_, label.c_str(), &opts.native());
    }
    bool iconButton(const char* icon, const char* tooltip = nullptr,
                    ButtonStyle style = ButtonStyle::Ghost, bool disabled = false) {
        ButtonOptions o;
        o.variant(style).tooltip(tooltip).disabled(disabled);
        return iconButton(icon, o);
    }
    bool iconButton(const char* icon, const ButtonOptions& opts) {
        return cui_icon_button_ex(ctx_, icon, &opts.native());
    }
    bool copyButton(const char* id, const char* text) {
        return cui_copy_button(ctx_, id, text);
    }

    /* Segmented control: index is updated in place, returns true on change. */
    bool segmented(const char* id, const char* const* items, int count, int& index,
                   ControlSize size = ControlSize::Medium, bool fullWidth = false,
                   const char* const* icons = nullptr) {
        cui_segmented_opts o = cui_segmented_opts();
        o.size = detail::to_c(size);
        o.full_width = fullWidth;
        o.icons = icons;
        return cui_segmented_ex(ctx_, id, items, count, &index, &o);
    }

    /* Hold-to-confirm: returns true once the hold completes. */
    bool holdButton(const std::string& label, float duration = 1.2f,
                    const char* icon = nullptr, ButtonStyle style = ButtonStyle::Secondary) {
        cui_hold_opts o = cui_hold_opts();
        o.duration = duration;
        o.icon = icon;
        o.variant = detail::to_c(style);
        return cui_hold_button_ex(ctx_, label.c_str(), &o);
    }

    /* Split button: 0 = main action, 1+i = menu item i, -1 = nothing. */
    int splitButton(const std::string& label, const char* const* items, int count,
                    ButtonStyle style = ButtonStyle::Primary, ControlSize size = ControlSize::Medium,
                    const char* icon = nullptr, bool disabled = false,
                    const char* const* itemIcons = nullptr) {
        cui_split_button_opts o = cui_split_button_opts();
        o.variant = detail::to_c(style);
        o.size = detail::to_c(size);
        o.icon = icon;
        o.disabled = disabled;
        o.item_icons = itemIcons;
        return cui_split_button_ex(ctx_, label.c_str(), items, count, &o);
    }

    /* Toggle group: values[i] flipped on click; returns true on change. */
    bool toggleGroup(const char* id, const char* const* labels, int count, bool* values,
                     const char* const* icons = nullptr, bool exclusive = false,
                     bool iconOnly = false, ControlSize size = ControlSize::Medium) {
        cui_toggle_group_opts o = cui_toggle_group_opts();
        o.icons = icons;
        o.exclusive = exclusive;
        o.icon_only = iconOnly;
        o.size = detail::to_c(size);
        return cui_toggle_group_ex(ctx_, id, labels, count, values, &o);
    }

    /* Two-step destructive button: returns true once confirmed. */
    bool confirmButton(const std::string& label, const char* confirmLabel = nullptr,
                       const char* icon = nullptr, ButtonStyle style = ButtonStyle::Secondary,
                       ControlSize size = ControlSize::Medium, float timeout = 3.0f) {
        cui_confirm_opts o = cui_confirm_opts();
        o.confirm_label = confirmLabel;
        o.icon = icon;
        o.variant = detail::to_c(style);
        o.size = detail::to_c(size);
        o.timeout = timeout;
        return cui_confirm_button_ex(ctx_, label.c_str(), &o);
    }

    /* Status button: returns true when clicked while idle. */
    bool statusButton(const std::string& label, Status status,
                      const char* busyLabel = nullptr, const char* successLabel = nullptr,
                      const char* errorLabel = nullptr, const char* icon = nullptr,
                      ButtonStyle style = ButtonStyle::Primary, ControlSize size = ControlSize::Medium) {
        cui_status_button_opts o = cui_status_button_opts();
        o.busy_label = busyLabel;
        o.success_label = successLabel;
        o.error_label = errorLabel;
        o.icon = icon;
        o.variant = detail::to_c(style);
        o.size = detail::to_c(size);
        return cui_status_button_ex(ctx_, label.c_str(), detail::to_c(status), &o);
    }

    /* ---------- selection controls -------------------------------------- */
    bool checkBox(const std::string& label, bool& value, const char* description = nullptr,
                  bool disabled = false) {
        CheckOptions o;
        if (description) o.description(description);
        o.disabled(disabled);
        return checkBox(label, value, o);
    }
    bool checkBox(const std::string& label, bool& value, const CheckOptions& opts) {
        return cui_checkbox_ex(ctx_, label.c_str(), &value, &opts.native());
    }
    bool toggle(const std::string& label, bool& value, const char* description = nullptr,
                bool disabled = false) {
        CheckOptions o;
        if (description) o.description(description);
        o.disabled(disabled);
        return toggle(label, value, o);
    }
    bool toggle(const std::string& label, bool& value, const CheckOptions& opts) {
        return cui_switch_ex(ctx_, label.c_str(), &value, &opts.native());
    }
    bool radio(const std::string& label, int& value, int option, const CheckOptions& opts) {
        return cui_radio_ex(ctx_, label.c_str(), &value, option, &opts.native());
    }
    bool radioGroup(const char* id, const char* const* items, int count, int& index) {
        return cui_radio_group(ctx_, id, items, count, &index);
    }
    bool radioCards(const char* id, const cui_choice* choices, int count, int& index,
                    int columns = 0) {
        cui_radio_cards_opts o = cui_radio_cards_opts();
        o.columns = columns;
        return cui_radio_cards_ex(ctx_, id, choices, count, &index, &o);
    }
    bool chip(const std::string& label, bool& selected,
              const char* icon = nullptr, bool disabled = false) {
        cui_chip_opts o = cui_chip_opts();
        o.icon = icon; o.disabled = disabled;
        return cui_chip_ex(ctx_, label.c_str(), &selected, &o);
    }
    bool slider(const std::string& label, float& value, float min, float max,
                float step = 0.0f, bool show_value = true) {
        SliderOptions o;
        o.step(step).showValue(show_value);
        return slider(label, value, min, max, o);
    }
    bool slider(const std::string& label, float& value, float min, float max,
                const SliderOptions& opts) {
        return cui_slider_ex(ctx_, label.c_str(), &value, min, max, &opts.native());
    }
    bool rangeSlider(const std::string& label, float& lo, float& hi, float min, float max) {
        return cui_range_slider(ctx_, label.c_str(), &lo, &hi, min, max);
    }
    bool rating(const char* id, int& value, int max) {
        return cui_rating(ctx_, id, &value, max);
    }

    /* Audio / instrument style controls. */
    bool rulerSlider(const std::string& label, float& value, float min, float max,
                     float step = 0.0f, int majorEvery = 10, float spacing = 0.0f,
                     const char* format = nullptr, const char* unit = nullptr,
                     Size width = Size()) {
        cui_ruler_opts o = cui_ruler_opts();
        o.step = step; o.major_every = majorEvery; o.spacing = spacing;
        o.format = format; o.unit = unit; o.width = width.native();
        return cui_ruler_slider_ex(ctx_, label.c_str(), &value, min, max, &o);
    }
    bool histogramSlider(const std::string& label, const float* bins, int binCount,
                         float& lo, float& hi, float min, float max,
                         float height = 0.0f, const char* format = nullptr) {
        cui_histogram_opts o = cui_histogram_opts();
        o.height = height; o.format = format;
        return cui_histogram_slider_ex(ctx_, label.c_str(), bins, binCount,
                                       &lo, &hi, min, max, &o);
    }
    bool knob(const char* id, float& value, float min, float max,
              const cui_knob_opts& opts) {
        return cui_knob_ex(ctx_, id, &value, min, max, &opts);
    }
    bool fader(const char* id, float& value, float min, float max,
               const cui_fader_opts& opts) {
        return cui_fader_ex(ctx_, id, &value, min, max, &opts);
    }
    bool multiSelect(const char* id, const char* const* items, int count, bool* selected,
                     const cui_multi_select_opts& opts) {
        return cui_multi_select_ex(ctx_, id, items, count, selected, &opts);
    }

    /* ---------- input --------------------------------------------------- */
    /* Legacy overload kept for compatibility (returns raw CUI flags). */
    int input(const char* id, char* buf, size_t cap, const char* placeholder = nullptr) {
        cui_input_opts o = cui_input_opts();
        o.placeholder = placeholder;
        return cui_input_ex(ctx_, id, buf, cap, &o);
    }
    InputResult input(const char* id, char* buf, size_t cap, const InputOptions& opts) {
        return InputResult(cui_input_ex(ctx_, id, buf, cap, &opts.native()));
    }
    InputResult textArea(const char* id, char* buf, size_t cap, const InputOptions& opts) {
        return InputResult(cui_textarea_ex(ctx_, id, buf, cap, &opts.native()));
    }
    InputResult search(const char* id, char* buf, size_t cap, const InputOptions& opts) {
        return InputResult(cui_search_ex(ctx_, id, buf, cap, &opts.native()));
    }
    bool number(const char* id, double& value, double min, double max,
                const NumberOptions& opts) {
        return cui_number_ex(ctx_, id, &value, min, max, &opts.native());
    }
    bool tagInput(const char* id, char* buf, size_t cap, const TagOptions& opts) {
        return cui_tag_input_ex(ctx_, id, buf, cap, &opts.native());
    }
    bool otpInput(const char* id, char* code, int length) {
        return cui_otp_input(ctx_, id, code, length);
    }
    bool moneyInput(const char* id, double& value, const MoneyOptions& opts) {
        return cui_money_input_ex(ctx_, id, &value, &opts.native());
    }

    /* ---------- select / combo / date / time / color -------------------- */
    bool select(const char* id, const char* const* items, int count, int& index,
                const SelectOptions& opts) {
        return cui_select_ex(ctx_, id, items, count, &index, &opts.native());
    }
    bool calendar(const char* id, Date& value) {
        return cui_calendar(ctx_, id, &value.nativeRef());
    }
    bool datePicker(const char* id, Date& value, const DateOptions& opts) {
        return cui_date_picker_ex(ctx_, id, &value.nativeRef(), &opts.native());
    }
    bool colorPicker(const char* id, Color& value) {
        return cui_color_picker(ctx_, id, &value.nativeRef());
    }
    bool rangeCalendar(const char* id, DateRange& range, int months) {
        return cui_range_calendar(ctx_, id, &range.nativeRef(), months);
    }
    bool dateRangePicker(const char* id, DateRange& range, const DateRangeOptions& opts) {
        return cui_date_range_picker_ex(ctx_, id, &range.nativeRef(), &opts.native());
    }
    bool timePicker(const char* id, int& hour, int& minute, const TimeOptions& opts) {
        return cui_time_picker_ex(ctx_, id, &hour, &minute, &opts.native());
    }
    bool timeDial(const char* id, int& hour, int& minute, float size) {
        return cui_time_dial(ctx_, id, &hour, &minute, size);
    }
    MonthResult monthCalendar(const char* id, Date& month,
                              const cui_month_event* events, int count,
                              const MonthOptions& opts) {
        return MonthResult(cui_month_calendar_ex(ctx_, id, &month.nativeRef(),
                                                 events, count, &opts.native()));
    }

    /* ---------- navigation --------------------------------------------- */
    bool tabs(const char* id, const char* const* items, int count, int& index,
              const TabsOptions& opts) {
        return cui_tabs_ex(ctx_, id, items, count, &index, &opts.native());
    }
    bool navItem(const char* label, const NavOptions& opts) {
        return cui_nav_item_ex(ctx_, label, &opts.native());
    }
    void navSection(const char* title) { cui_nav_section(ctx_, title); }
    int breadcrumb(const char* const* items, int count) {
        return cui_breadcrumb(ctx_, items, count);
    }
    bool pagination(const char* id, int& page, int pageCount) {
        return cui_pagination(ctx_, id, &page, pageCount);
    }
    void stepper(const char* const* steps, int count, int current) {
        cui_stepper(ctx_, steps, count, current);
    }
    bool tabBar(const char* id, const cui_tab_bar_item* items, int count,
                int& selected, const TabBarOptions& opts) {
        return cui_tab_bar_ex(ctx_, id, items, count, &selected, &opts.native());
    }

    /* ---------- menus & popovers ---------------------------------------- */
    bool popoverBegin(const char* id, const PopoverOptions& opts) {
        return cui_popover_begin(ctx_, id, &opts.native());
    }
    void popoverEnd()                       { cui_popover_end(ctx_); }
    void popoverOpen(const char* id)        { cui_popover_open(ctx_, id); }
    void popoverClose(const char* id)       { cui_popover_close(ctx_, id); }
    void popoverToggle(const char* id)      { cui_popover_toggle(ctx_, id); }
    bool popoverIsOpen(const char* id)      { return cui_popover_is_open(ctx_, id); }

    bool menuBegin(const char* label, const MenuOptions& opts) {
        return cui_menu_begin(ctx_, label, &opts.native());
    }
    void menuEnd()                          { cui_menu_end(ctx_); }
    bool contextMenuBegin(const char* id)   { return cui_context_menu_begin(ctx_, id); }
    void contextMenuEnd()                   { cui_context_menu_end(ctx_); }
    bool menuItem(const std::string& label, const MenuItemOptions& opts) {
        return cui_menu_item_ex(ctx_, label.c_str(), &opts.native());
    }
    void menuSeparator()                    { cui_menu_separator(ctx_); }
    void menuLabel(const std::string& text) { cui_menu_label(ctx_, text.c_str()); }
    void tooltip(const std::string& text)   { cui_tooltip(ctx_, text.c_str()); }

    void menuBarBegin(const char* id, const MenuBarOptions& opts) {
        cui_menu_bar_begin(ctx_, id, &opts.native());
    }
    void menuBarEnd()                       { cui_menu_bar_end(ctx_); }
    bool menuBarMenuBegin(const char* label, const MenuBarMenuOptions& opts) {
        return cui_menu_bar_menu_begin(ctx_, label, &opts.native());
    }
    void menuBarMenuEnd()                   { cui_menu_bar_menu_end(ctx_); }

    /* Guided tour; call after the controls it points at, every frame while
     * step >= 0. Returns what happened this frame. */
    TourEvent tour(const char* id, const cui_tour_step* steps, int count,
                   int& step, const TourOptions& opts) {
        return detail::tour_event(cui_tour_ex(ctx_, id, steps, count, &step, &opts.native()));
    }

    /* ---------- dialogs ------------------------------------------------- */
    bool dialogBegin(const char* title, bool& open, const DialogOptions& opts) {
        return cui_dialog_begin(ctx_, title, &open, &opts.native());
    }
    void dialogEnd()                        { cui_dialog_end(ctx_); }
    void dialogFooterBegin()                { cui_dialog_footer_begin(ctx_); }
    void dialogFooterEnd()                  { cui_dialog_footer_end(ctx_); }
    bool sheetBegin(const char* title, bool& open, const SheetOptions& opts) {
        return cui_sheet_begin(ctx_, title, &open, &opts.native());
    }
    void sheetEnd()                         { cui_sheet_end(ctx_); }

    /* ---------- feedback ------------------------------------------------ */
    /* Toast queues a notification and returns a handle; call
     * toastActionClicked(handle) on later frames to see if its action fired. */
    int toast(const std::string& title, const ToastOptions& opts) {
        return cui_toast_ex(ctx_, title.c_str(), &opts.native());
    }
    bool toastActionClicked(int handle)     { return cui_toast_action_clicked(ctx_, handle); }
    void toastDismiss(int handle)           { cui_toast_dismiss(ctx_, handle); }
    bool alert(const std::string& title, const AlertOptions& opts) {
        return cui_alert_ex(ctx_, title.c_str(), &opts.native());
    }
    void progress(float value, const ProgressOptions& opts) {
        cui_progress_ex(ctx_, value, &opts.native());
    }
    void progressRing(const std::string& label, float value, float size) {
        cui_progress_ring(ctx_, label.c_str(), value, size);
    }
    void spinner(float size)                { cui_spinner(ctx_, size); }
    void skeleton(Size width, float height) { cui_skeleton(ctx_, width.native(), height); }
    void badge(const std::string& text, const BadgeOptions& opts) {
        cui_badge_ex(ctx_, text.c_str(), &opts.native());
    }
    bool banner(const std::string& text, bool& open, const BannerOptions& opts) {
        return cui_banner_ex(ctx_, text.c_str(), &open, &opts.native());
    }
    void toast(const std::string& title, const std::string& description = "",
               Tone tone = Tone::Info, float duration = 4.0f) {
        cui_toast_opts o = cui_toast_opts();
        o.description = description.empty() ? nullptr : description.c_str();
        o.tone = detail::to_c(tone);
        o.duration = duration;
        cui_toast_ex(ctx_, title.c_str(), &o);
    }

    /* ---------- data display ------------------------------------------- */
    bool accordionBegin(const char* title, bool& open) {
        return cui_accordion_begin(ctx_, title, &open);
    }
    void accordionEnd() { cui_accordion_end(ctx_); }
    bool treeBegin(const char* label, bool& open, const TreeOptions& opts) {
        return cui_tree_begin(ctx_, label, &open, &opts.native());
    }
    void treeEnd()             { cui_tree_end(ctx_); }
    bool treeClicked() const   { return cui_tree_clicked(ctx_); }
    void virtualListBegin(const char* id, int count, float rowHeight,
                          Size height, int& first, int& last) {
        cui_virtual_list_begin(ctx_, id, count, rowHeight, height.native(), &first, &last);
    }
    void virtualListEnd()      { cui_virtual_list_end(ctx_); }
    bool listItem(const std::string& title, const ListItemOptions& opts) {
        return cui_list_item_ex(ctx_, title.c_str(), &opts.native());
    }
    bool tableBegin(const char* id, const cui_table_column* columns, int count,
                    const cui_table_opts& opts) {
        return cui_table_begin_ex(ctx_, id, columns, count, &opts);
    }
    bool tableRow(bool selected) { return cui_table_row(ctx_, selected); }
    void tableCell()             { cui_table_cell(ctx_); }
    void tableCellText(const std::string& text) { cui_table_cell_text(ctx_, text.c_str()); }
    void tableCellTextf(const char* fmt, ...) {
        char buf[1024];
        va_list ap;
        va_start(ap, fmt);
        std::vsnprintf(buf, sizeof buf, fmt, ap);
        va_end(ap);
        cui_table_cell_text(ctx_, buf);
    }
    void tableEnd()              { cui_table_end(ctx_); }
    bool emptyState(const std::string& title, const EmptyOptions& opts) {
        return cui_empty_state_ex(ctx_, title.c_str(), &opts.native());
    }
    void timelineItem(const std::string& title, const TimelineOptions& opts) {
        cui_timeline_item_ex(ctx_, title.c_str(), &opts.native());
    }

    /* ---------- charts -------------------------------------------------- */
    void lineChart(const char* id, const cui_series* series, int count,
                   const ChartOptions& opts) {
        cui_line_chart_ex(ctx_, id, series, count, &opts.native());
    }
    void barChart(const char* id, const cui_series* series, int count,
                  const ChartOptions& opts) {
        cui_bar_chart_ex(ctx_, id, series, count, &opts.native());
    }
    void donutChart(const char* id, const float* values, const char* const* labels,
                    int count, const ChartOptions& opts) {
        cui_donut_chart_ex(ctx_, id, values, labels, count, &opts.native());
    }
    /* Dot-matrix chart: returns hovered sample, x value, stacked value and click. */
    DotChartResult dotChart(const char* id, const std::vector<DotSeries>& series,
                            int count, const DotChartOptions& opts) {
        std::vector<cui_dot_series> ns;
        ns.reserve(series.size());
        for (std::size_t i = 0; i < series.size(); ++i) ns.push_back(series[i].native());
        return DotChartResult(cui_dot_chart_ex(ctx_, id,
                   ns.empty() ? nullptr : &ns[0], static_cast<int>(ns.size()),
                   count, &opts.native()));
    }
    void sparkline(const float* values, int count, Size width, float height, Color color) {
        cui_sparkline(ctx_, values, count, width.native(), height, color.native());
    }

    /* Large toggle tile with icon + state line. */
    bool controlTile(const char* label, bool& on, const TileOptions& opts) {
        return cui_control_tile_ex(ctx_, label, &on, &opts.native());
    }
    /* Avatar with an upload affordance; returns true when clicked (image is
     * filled by the platform file dialog, owned by the caller). */
    int avatarUpload(const char* id, const char* name, cui_texture* image, float size) {
        return cui_avatar_upload(ctx_, id, name, image, size);
    }
    void gauge(const char* label, float value, float size) {
        cui_gauge(ctx_, label, value, size);
    }
    void radialGauge(const char* id, float value, float min, float max,
                     const RadialGaugeOptions& opts) {
        cui_radial_gauge_ex(ctx_, id, value, min, max, &opts.native());
    }
    int heatmap(const char* id, const float* values, int rows, int cols,
                const HeatmapOptions& opts) {
        return cui_heatmap_ex(ctx_, id, values, rows, cols, &opts.native());
    }
    int calendarHeatmap(const char* id, cui_date start, const float* values, int days,
                        const CalendarHeatmapOptions& opts) {
        return cui_calendar_heatmap_ex(ctx_, id, start, values, days, &opts.native());
    }
    int treemap(const char* id, const cui_viz_item* items, int count,
                const TreemapOptions& opts) {
        return cui_treemap_ex(ctx_, id, items, count, &opts.native());
    }
    int radarChart(const char* id, const cui_series* series, int count,
                   const char* const* axes, int axis_count, const RadarOptions& opts) {
        return cui_radar_chart_ex(ctx_, id, series, count, axes, axis_count, &opts.native());
    }
    int funnel(const char* id, const cui_viz_item* stages, int count,
               const FunnelOptions& opts) {
        return cui_funnel_ex(ctx_, id, stages, count, &opts.native());
    }
    int sankey(const char* id, const char* const* nodes, int node_count,
               const cui_sankey_link* links, int link_count, const SankeyOptions& opts) {
        return cui_sankey_ex(ctx_, id, nodes, node_count, links, link_count, &opts.native());
    }
    int waffle(const char* id, const cui_viz_item* items, int count,
               const WaffleOptions& opts) {
        return cui_waffle_ex(ctx_, id, items, count, &opts.native());
    }
    int splitBar(const char* id, const cui_viz_item* items, int count,
                 const SplitBarOptions& opts) {
        return cui_split_bar_ex(ctx_, id, items, count, &opts.native());
    }
    int barList(const char* id, const cui_viz_item* items, int count,
                const BarListOptions& opts) {
        return cui_bar_list_ex(ctx_, id, items, count, &opts.native());
    }
    int activityRings(const char* id, const cui_viz_item* rings, int count,
                      const RingsOptions& opts) {
        return cui_activity_rings_ex(ctx_, id, rings, count, &opts.native());
    }
    int scatterChart(const char* id, const cui_scatter_series* series, int count,
                     const ScatterOptions& opts) {
        return cui_scatter_chart_ex(ctx_, id, series, count, &opts.native());
    }
    int candlestick(const char* id, const cui_candle* candles, int count,
                    const CandlestickOptions& opts) {
        return cui_candlestick_ex(ctx_, id, candles, count, &opts.native());
    }

    /* ---------- images -------------------------------------------------- */
    Texture imageCreate(int w, int h, const void* rgba) {
        return Texture(cui_image_create(ctx_, w, h, rgba), w, h);
    }
    Texture imageLoad(const char* path) {
        int w = 0, h = 0;
        return Texture(cui_image_load(ctx_, path, &w, &h), w, h);
    }
    void imageDestroy(cui_texture tex) { cui_image_destroy(ctx_, tex); }
    void image(cui_texture tex, const ImageOptions& opts) {
        cui_image_ex(ctx_, tex, &opts.native());
    }
    bool imageViewer(const char* id, cui_texture tex, int w, int h,
                     cui_image_view& view, const ImageViewOptions& opts) {
        return cui_image_viewer_ex(ctx_, id, tex, w, h, &view, &opts.native());
    }
    bool imageCompare(const char* id, cui_texture before, cui_texture after,
                      float& pos, const CompareOptions& opts) {
        return cui_image_compare_ex(ctx_, id, before, after, &pos, &opts.native());
    }
    bool cropper(const char* id, cui_texture tex, int w, int h,
                 cui_rect& crop, const CropperOptions& opts) {
        return cui_cropper_ex(ctx_, id, tex, w, h, &crop, &opts.native());
    }
    void avatar(const char* name, const AvatarOptions& opts) {
        cui_avatar_ex(ctx_, name, &opts.native());
    }
    void avatarGroup(const char* const* names, int count, int max_visible, float size) {
        cui_avatar_group(ctx_, names, count, max_visible, size);
    }

    /* ---------- developer tools ---------------------------------------- */
    int commandPalette(bool& open, const cui_command* commands, int count) {
        return cui_command_palette(ctx_, &open, commands, count);
    }
    void codeBlock(const char* id, const char* code, const CodeOptions& opts) {
        cui_code_block_ex(ctx_, id, code, &opts.native());
    }
    bool jsonView(const char* id, const char* json, const JsonOptions& opts) {
        return cui_json_view_ex(ctx_, id, json, &opts.native());
    }
    MarkdownResult markdown(const char* id, const char* text, const MarkdownOptions& opts) {
        return MarkdownResult::from(cui_markdown_ex(ctx_, id, text, &opts.native()));
    }
    static bool markdownApplyTask(std::string& text, const MarkdownResult& result) {
        return result.applyTask(text);
    }
    void codeEditorGoto(const char* id, int line, int column) {
        cui_code_editor_goto(ctx_, id, line, column);
    }
    void codeEditorSelect(const char* id, int anchor, int cursor) {
        cui_code_editor_select(ctx_, id, anchor, cursor);
    }
    void codeEditorFind(const char* id, const char* query) {
        cui_code_editor_find(ctx_, id, query);
    }
    CodeEditorResult codeEditor(const char* id, char* buf, std::size_t cap,
                                const CodeEditorOptions& opts) {
        return CodeEditorResult::from(cui_code_editor_ex(ctx_, id, buf, cap, &opts.native()));
    }
    DiffResult diffView(const char* id, const char* old_text, const char* new_text,
                        int& current, const DiffOptions& opts) {
        cui_diff_opts o = opts.native();
        o.current = &current;
        return DiffResult::from(cui_diff_view_ex(ctx_, id, old_text, new_text, &o));
    }
    int diffViewRows(const char* id, cui_diff_row* rows, int first, int cap) {
        return cui_diff_view_rows(ctx_, id, rows, first, cap);
    }
    static int diffCompute(const std::string& old_text, const std::string& new_text,
                           unsigned flags, std::vector<DiffHunk>& hunks, DiffStats& stats) {
        const int cap = static_cast<int>(hunks.size());
        std::vector<cui_diff_hunk> native(cap);
        cui_diff_stats s = cui_diff_stats();
        int n = cui_diff_compute(old_text.data(), old_text.size(), new_text.data(),
                                 new_text.size(), flags,
                                 cap ? &native[0] : nullptr, cap, &s);
        if (n > 0) {
            for (int i = 0; i < n && i < cap; ++i) {
                hunks[i].old_start = native[i].old_start;
                hunks[i].old_count = native[i].old_count;
                hunks[i].new_start = native[i].new_start;
                hunks[i].new_count = native[i].new_count;
            }
        }
        stats.added = s.added; stats.removed = s.removed; stats.hunks = s.hunks;
        stats.old_lines = s.old_lines; stats.new_lines = s.new_lines;
        stats.approximate = s.approximate;
        return n;
    }
    static bool diffWords(const std::string& old_line, const std::string& new_line,
                          std::vector<DiffRange>& old_ranges, std::vector<DiffRange>& new_ranges) {
        const int cap = static_cast<int>(old_ranges.size());
        std::vector<cui_diff_range> on(cap), nn(cap);
        int oc = cap, nc = cap;
        bool ok = cui_diff_words(old_line.data(), (int)old_line.size(),
                                 new_line.data(), (int)new_line.size(),
                                 cap ? &on[0] : nullptr, &oc,
                                 cap ? &nn[0] : nullptr, &nc, cap);
        if (ok) {
            for (int i = 0; i < oc && i < cap; ++i) {
                old_ranges[i].start = on[i].start; old_ranges[i].length = on[i].length;
            }
            for (int i = 0; i < nc && i < cap; ++i) {
                new_ranges[i].start = nn[i].start; new_ranges[i].length = nn[i].length;
            }
        }
        return ok;
    }
    bool inspectorBegin(const char* id, const InspectorOptions& opts) {
        return cui_inspector_begin_ex(ctx_, id, &opts.native());
    }
    void inspectorEnd() { cui_inspector_end(ctx_); }
    bool inspectorGroup(const char* title, bool& open) {
        return cui_inspector_group(ctx_, title, &open);
    }
    bool propFloat(const char* label, float& value, const PropOptions& opts) {
        return cui_prop_float_ex(ctx_, label, &value, &opts.native());
    }
    bool propInt(const char* label, int& value, const PropOptions& opts) {
        return cui_prop_int_ex(ctx_, label, &value, &opts.native());
    }
    bool propText(const char* label, char* buf, std::size_t cap, const PropOptions& opts) {
        return cui_prop_text_ex(ctx_, label, buf, cap, &opts.native());
    }
    bool propBool(const char* label, bool& value, const PropOptions& opts) {
        return cui_prop_bool_ex(ctx_, label, &value, &opts.native());
    }
    bool propEnum(const char* label, const char* const* items, int count,
                  int& index, const PropOptions& opts) {
        return cui_prop_enum_ex(ctx_, label, items, count, &index, &opts.native());
    }
    bool propColor(const char* label, cui_color& value, const PropOptions& opts) {
        return cui_prop_color_ex(ctx_, label, &value, &opts.native());
    }
    bool propVec(const char* label, float* value, int components, const PropOptions& opts) {
        return cui_prop_vec_ex(ctx_, label, value, components, &opts.native());
    }
    void logView(const char* id, cui_log_buffer* buf, const LogOptions& opts) {
        cui_log_view_ex(ctx_, id, buf, &opts.native());
    }
    TerminalResult terminal(const char* id, cui_terminal_buffer* buf,
                            const TerminalOptions& opts) {
        return TerminalResult::from(cui_terminal_ex(ctx_, id, buf, &opts.native()));
    }
    HexResult hexView(const char* id, const uint8_t* data, std::size_t size,
                      cui_hex_selection* sel, const HexOptions& opts) {
        return HexResult::from(cui_hex_view_ex(ctx_, id, data, size, sel, &opts.native()));
    }
    void hexViewGoto(const char* id, std::size_t offset) {
        cui_hex_view_goto(ctx_, id, offset);
    }

    /* ---------- conversation / AI --------------------------------------- */
    void chatMessage(const char* text, const ChatOptions& opts) {
        cui_chat_message_ex(ctx_, text, &opts.native());
    }
    void chatDivider(const char* label) { cui_chat_divider(ctx_, label); }
    void typingIndicator(const char* name) { cui_typing_indicator(ctx_, name); }
    CommentAction comment(const char* id, const char* author, const char* text,
                          const CommentOptions& opts) {
        return detail::comment_action(cui_comment_ex(ctx_, id, author, text, &opts.native()));
    }
    void presence(const char* id, const cui_presence_user* users, int count,
                  int max_visible, float size) {
        cui_presence(ctx_, id, users, count, max_visible, size);
    }
    void toolCall(const char* id, const char* name, const ToolCallOptions& opts) {
        cui_tool_call_ex(ctx_, id, name, &opts.native());
    }
    int agentPlan(const char* id, const cui_plan_step* steps, int count,
                  const AgentPlanOptions& opts) {
        return cui_agent_plan_ex(ctx_, id, steps, count, &opts.native());
    }
    void agentStatus(const char* text, const AgentStatusOptions& opts) {
        cui_agent_status_ex(ctx_, text, &opts.native());
    }
    int sourceList(const char* id, const cui_source* sources, int count) {
        return cui_source_list(ctx_, id, sources, count);
    }
    bool citation(int number, const cui_source& source) {
        return cui_citation(ctx_, number, &source);
    }
    void contextMeter(const char* id, float used, float limit, const ContextOptions& opts) {
        cui_context_meter_ex(ctx_, id, used, limit, &opts.native());
    }
    ResponseAction responseActions(const char* id, const ResponseActionsOptions& opts) {
        return detail::response_action(cui_response_actions_ex(ctx_, id, &opts.native()));
    }
    int promptSuggestions(const char* id, const cui_prompt_suggestion* items, int count,
                          const PromptSuggestionsOptions& opts) {
        return cui_prompt_suggestions_ex(ctx_, id, items, count, &opts.native());
    }
    bool modelPicker(const char* id, const cui_model* models, int count, int& selected,
                     const ModelPickerOptions& opts) {
        return cui_model_picker_ex(ctx_, id, models, count, &selected, &opts.native());
    }
    ComposerAction chatComposer(const char* id, char* buf, std::size_t cap,
                                const ComposerOptions& opts, ComposerBuffer* state = nullptr) {
        return detail::composer_action(cui_chat_composer_ex(ctx_, id, buf, cap, &opts.native(state)));
    }
    bool voiceOrb(const char* id, VoiceState state, float level, const VoiceOrbOptions& opts) {
        return cui_voice_orb_ex(ctx_, id, detail::to_c(state), level, &opts.native());
    }

    /* ---------- data grid & file dialogs -------------------------------- */
    bool dataGridRow(int row) { return cui_data_grid_row(ctx_, row); }
    void dataGridCell()       { cui_data_grid_cell(ctx_); }
    void dataGridCellText(const char* text) { cui_data_grid_cell_text(ctx_, text); }
    bool dataGridCellEdit(char* buf, std::size_t cap) {
        return cui_data_grid_cell_edit(ctx_, buf, cap);
    }
    bool dataGridEdit(char* buf, std::size_t cap) {
        return cui_data_grid_edit(ctx_, buf, cap);
    }
    bool treeCell(const char* label, int depth, bool has_children, bool& open,
                  const char* icon) {
        return cui_tree_cell(ctx_, label, depth, has_children, &open, icon);
    }
    bool filterBar(const char* id, const cui_filter_field* fields, int count,
                   uint32_t* selected, char* search, std::size_t search_cap) {
        return cui_filter_bar(ctx_, id, fields, count, selected, search, search_cap);
    }
    int treeTableRow() { return cui_tree_table_row(ctx_); }
    void treeTableName(const char* label, const char* icon) {
        cui_tree_table_name(ctx_, label, icon);
    }
    int treeTableDepth() { return cui_tree_table_depth(ctx_); }
    TreeTableEvents treeTableEnd() { return TreeTableEvents::from(cui_tree_table_end(ctx_)); }
    static int treeSort(cui_tree_node* nodes, int node_count, int root,
                        int (*cmp)(void*, int, int), void* user) {
        return cui_tree_sort(nodes, node_count, root, cmp, user);
    }
    PathBarResult pathBar(const char* id, const char* const* segments, int count,
                          const PathBarOptions& opts) {
        return PathBarResult::from(cui_path_bar_ex(ctx_, id, segments, count, &opts.native()));
    }
    FileBrowserResult fileBrowser(const char* id, char* path, std::size_t path_cap,
                                  const FileBrowserOptions& opts) {
        return FileBrowserResult::from(cui_file_browser_ex(ctx_, id, path, path_cap, &opts.native()));
    }
    bool filePicker(const char* id, bool& open, char* out, std::size_t out_cap,
                    const FilePickerOptions& opts) {
        return cui_file_picker_ex(ctx_, id, &open, out, out_cap, &opts.native());
    }
    static int fsList(void* user, const char* path, cui_file_entry* out, int cap,
                      char* names, std::size_t names_cap, bool hidden) {
        return cui_fs_list(user, path, out, cap, names, names_cap, hidden);
    }

    /* ---------- planning & scheduling ----------------------------------- */
    int weekCalendar(const char* id, Date week_start, cui_cal_event* events, int count,
                     const WeekOptions& opts) {
        return cui_week_calendar_ex(ctx_, id, week_start.native(), events, count, &opts.native());
    }
    int gantt(const char* id, cui_gantt_task* tasks, int count, Date origin, int days,
              const GanttOptions& opts) {
        return cui_gantt_ex(ctx_, id, tasks, count, origin.native(), days, &opts.native());
    }
    int checklist(const char* id, cui_check_step* steps, int count,
                  const ChecklistOptions& opts) {
        return cui_checklist_ex(ctx_, id, steps, count, &opts.native());
    }
    ScheduleResult schedulePicker(const char* id, char* cron, std::size_t cap,
                                  const ScheduleOptions& opts) {
        return ScheduleResult(cui_schedule_picker_ex(ctx_, id, cron, cap, &opts.native()));
    }
    static bool cronNext(const char* cron, std::int64_t after, int utc_offset,
                         std::int64_t& next) {
        return cui_cron_next(cron, after, utc_offset, &next);
    }
    std::string cronDescribe(const char* cron) {
        const char* s = cui_cron_describe(ctx_, cron);
        return s ? std::string(s) : std::string();
    }
    void countdown(const char* id, double seconds_left, const CountdownOptions& opts) {
        cui_countdown_ex(ctx_, id, seconds_left, &opts.native());
    }
    void counter(const char* id, double value, const CounterOptions& opts) {
        cui_counter_ex(ctx_, id, value, &opts.native());
    }
    void ticker(const char* id, const cui_ticker_item* items, int count,
                const TickerOptions& opts) {
        cui_ticker_ex(ctx_, id, items, count, &opts.native());
    }

    /* ---------- layout primitives --------------------------------------- */
    void spacer()    { cui_spacer(ctx_); }
    void gap(float v){ cui_gap(ctx_, v); }
    void separator() { cui_separator(ctx_); }
    void pushId(const char* id)   { cui_push_id(ctx_, id); }
    void popId()                  { cui_pop_id(ctx_); }

    /* ---------- disclosure & presentation ------------------------------- */
    void splitNext() { cui_split_next(ctx_); }

    int toc(const char* scroll_id, const cui_toc_item* items, int count) {
        return cui_toc(ctx_, scroll_id, items, count);
    }
    void tocAnchor(const char* anchor) { cui_toc_anchor(ctx_, anchor); }

    bool confirmPopover(const char* id, const ConfirmPopoverOptions& opts) {
        return cui_confirm_popover_ex(ctx_, id, &opts.native());
    }
    bool expandableText(const char* id, const char* text, const ExpandableTextOptions& opts) {
        return cui_expandable_text_ex(ctx_, id, text, &opts.native());
    }
    void scrollTo(const char* scroll_id, float y) { cui_scroll_to(ctx_, scroll_id, y); }

    /* ---------- app chrome ---------------------------------------------- */
    bool toolbarButton(const char* icon, const ToolOptions& opts) {
        return cui_toolbar_button_ex(ctx_, icon, &opts.native());
    }
    void toolbarSeparator() { cui_toolbar_separator(ctx_); }
    void toolbarSpacer()    { cui_toolbar_spacer(ctx_); }

    void statusBarSpacer() { cui_status_bar_spacer(ctx_); }
    void statusBarText(const char* text, const StatusItemOptions& opts) {
        cui_status_bar_text_ex(ctx_, text, &opts.native());
    }
    bool statusBarItem(const char* label, const StatusItemOptions& opts) {
        return cui_status_bar_item_ex(ctx_, label, &opts.native());
    }
    void statusBarProgress(float value, const StatusProgressOptions& opts) {
        cui_status_bar_progress_ex(ctx_, value, &opts.native());
    }

    DocTabsResult docTabs(const char* id, const cui_doc_tab* tabs, int count,
                          int& selected, const DocTabsOptions& opts) {
        return DocTabsResult::from(cui_doc_tabs_ex(ctx_, id, tabs, count, &selected, &opts.native()));
    }

    std::string dockSave(const char* id, std::size_t cap = 512) {
        std::vector<char> buf(cap ? cap : 1, 0);
        cui_dock_save(ctx_, id, &buf[0], buf.size());
        return std::string(&buf[0]);
    }
    bool dockLoad(const char* id, const char* text) {
        return cui_dock_load(ctx_, id, text);
    }

    int speedDial(const char* id, const cui_speed_action* actions, int count,
                  const SpeedDialOptions& opts) {
        return cui_speed_dial_ex(ctx_, id, actions, count, &opts.native());
    }

    /* Returns true when the mode changed; `mode` is 0 light / 1 dark / 2 system. */
    bool themeSwitcher(int& mode, bool with_system) {
        return cui_theme_switcher(ctx_, &mode, with_system);
    }
    bool themeToggle() { return cui_theme_toggle(ctx_); }

    /* ---------- more inputs --------------------------------------------- */
    int inlineEdit(const char* id, char* buf, std::size_t cap, const InlineEditOptions& opts) {
        return cui_inline_edit_ex(ctx_, id, buf, cap, &opts.native());
    }
    const char* emojiPicker(const char* id, const EmojiPickerOptions& opts) {
        return cui_emoji_picker_ex(ctx_, id, &opts.native());
    }
    /* Emoji helpers. `loadEmojiSystem()` is called by the picker itself
     * when no font is loaded; callers may pre-load a bundled font instead. */
    bool emojiFontLoadFile(const char* path) { return cui_emoji_font_load_file(ctx_, path); }
    bool emojiFontLoadMemory(const void* data, std::size_t size, bool copy) {
        return cui_emoji_font_load_memory(ctx_, data, size, copy);
    }
    bool emojiFontLoadSystem() { return cui_emoji_font_load_system(ctx_); }
    bool emojiSupported(const char* utf8, int len) { return cui_emoji_supported(ctx_, utf8, len); }
    void drawEmoji(const char* utf8, int len, cui_rect r) { cui_draw_emoji(ctx_, utf8, len, r); }
    void emoji(const char* utf8, float size) { cui_emoji(ctx_, utf8, size); }

    bool signaturePad(const char* id, const SignatureOptions& opts) {
        return cui_signature_pad_ex(ctx_, id, &opts.native());
    }
    /* Returns the number of points; `points` and `strokeEnds` are owned by
     * CUI and valid this frame. */
    int signaturePoints(const char* id, const cui_vec2** points, const int** strokeEnds, int* strokeCount) {
        return cui_signature_points(ctx_, id, points, strokeEnds, strokeCount);
    }
    void signatureClear(const char* id) { cui_signature_clear(ctx_, id); }

    int dropzone(const char* id, const DropzoneOptions& opts) {
        return cui_dropzone_ex(ctx_, id, &opts.native());
    }
    bool fileDragActive() { return cui_file_drag_active(ctx_); }
    int droppedFileCount() { return cui_dropped_file_count(ctx_); }
    const char* droppedFile(int index) { return cui_dropped_file(ctx_, index); }
    static bool pathHasExtension(const char* path, const char* accept) {
        return cui_path_has_extension(path, accept);
    }

    bool wheelPicker(const char* id, const char* const* items, int count, int& index,
                     const WheelOptions& opts) {
        return cui_wheel_picker_ex(ctx_, id, items, count, &index, &opts.native());
    }

    bool shortcutRecorder(const char* id, cui_key_combo& combo, const ShortcutRecorderOptions& opts) {
        return cui_shortcut_recorder_ex(ctx_, id, &combo, &opts.native());
    }
    std::string shortcutLabel(cui_key_combo combo) {
        return std::string(cui_shortcut_label(ctx_, combo));
    }
    static std::string keyName(Key key) {
        return std::string(cui_key_name(detail::to_c(key)));
    }

    int reactions(const char* id, cui_reaction* items, int count) {
        return cui_reactions(ctx_, id, items, count);
    }

    KeymapResult keymap(const char* id, const cui_keymap_binding* bindings, int count,
                        const KeymapOptions& opts) {
        return KeymapResult::from(cui_keymap_ex(ctx_, id, bindings, count, &opts.native()));
    }

    /* ---------- node editor --------------------------------------------- */
    /* Pin labels are stored in CUI's per-frame state, so pass a string that
     * outlives the frame (a widget member, not a temporary). */
    bool nodeInput(int pinId, const char* label, const PinOptions& opts) {
        return cui_node_input_ex(ctx_, pinId, label, &opts.native());
    }
    bool nodeOutput(int pinId, const char* label, const PinOptions& opts) {
        return cui_node_output_ex(ctx_, pinId, label, &opts.native());
    }
    /* Draw a wire. Returns true while the wire is selected. */
    bool nodeLink(int linkId, int fromPin, int toPin) {
        return cui_node_link(ctx_, linkId, fromPin, toPin);
    }
    /* Drain the editor's event queues; each returns one event per call.
     * Call these inside the editor scope (or up to the end of the frame). */
    bool nodeLinkCreated(int& fromPin, int& toPin) {
        return cui_node_link_created(ctx_, &fromPin, &toPin);
    }
    bool nodeLinkRemoved(int& linkId) { return cui_node_link_removed(ctx_, &linkId); }
    bool nodeDeleted(int& nodeId)     { return cui_node_deleted(ctx_, &nodeId); }

    /* ---------- motion and text effects -------------------------------- */
    /* All effects respect reduced motion: they jump to their final state. */
    void shimmerText(const char* text, const TextFxOptions& opts) {
        cui_shimmer_text_ex(ctx_, text, &opts.native());
    }
    /* Returns true once the whole text has been typed. When the text grows
     * it continues from where it was; other changes restart it. */
    bool typewriter(const char* id, const char* text, const TextFxOptions& opts) {
        return cui_typewriter_ex(ctx_, id, text, &opts.native());
    }
    void textReveal(const char* id, const char* text, const TextFxOptions& opts) {
        cui_text_reveal_ex(ctx_, id, text, &opts.native());
    }
    /* Words are stored by CUI in deferred paint data - pass a pointer array
     * that outlives the frame (see WordRotate for a safe C++ wrapper). */
    void wordRotate(const char* id, const char* const* words, int count,
                    float interval, const TextFxOptions& opts) {
        cui_word_rotate_ex(ctx_, id, words, count, interval, &opts.native());
    }
    void numberRoll(const char* id, const char* text, const TextFxOptions& opts) {
        cui_number_roll_ex(ctx_, id, text, &opts.native());
    }
    void gradientText(const char* text, const GradientTextOptions& opts) {
        cui_gradient_text_ex(ctx_, text, &opts.native());
    }
    void loader(const LoaderOptions& opts) { cui_loader_ex(ctx_, &opts.native()); }

    /* Animation helpers: values ease toward target and request frames while
     * moving. Use the const char* overload with a stable id string. */
    float animate(cui_id id, float target) { return cui_animate(ctx_, id, target); }
    float animate(const char* id, float target) {
        return cui_animate(ctx_, cui_make_id(ctx_, id), target);
    }
    float animateSpring(cui_id id, float target, float duration, float bounce) {
        return cui_animate_spring(ctx_, id, target, duration, bounce);
    }
    float animateSpring(const char* id, float target, float duration, float bounce) {
        return cui_animate_spring(ctx_, cui_make_id(ctx_, id), target, duration, bounce);
    }
    void setReducedMotion(bool v) { cui_set_reduced_motion(ctx_, v); }

    /* ---------- media / playback --------------------------------------- */
    void meter(const char* label, float used, float total, const char* unit) {
        cui_meter(ctx_, label, used, total, unit);
    }
    /* `peaks` are copied by CUI into the frame's arena, so a temporary array
     * is safe. `progress` is read/written immediately (0..1); returns true on
     * seek. Pass nullptr for progress for a read-only waveform. */
    bool waveform(const char* id, const float* peaks, int count,
                  float& progress, const WaveformOptions& opts) {
        return cui_waveform_ex(ctx_, id, peaks, count, &progress, &opts.native());
    }
    bool waveform(const char* id, const float* peaks, int count,
                  const WaveformOptions& opts) {
        return cui_waveform_ex(ctx_, id, peaks, count, nullptr, &opts.native());
    }
    /* Fills `state` (position / playing are written back) and returns the
     * event bitmask; test with hasPlayerAction(). */
    int nowPlaying(const char* id, NowPlayingState& state, const NowPlayingOptions& opts) {
        return cui_now_playing_ex(ctx_, id, &state.nativeRef(), &opts.native());
    }
    /* Levels are linear sample peaks (1.0 = 0 dBFS), one per channel.
     * Returns true when the clip light was clicked to clear it. */
    bool levelMeter(const char* id, const float* levels, int channels,
                    const LevelMeterOptions& opts) {
        return cui_level_meter_ex(ctx_, id, levels, channels, &opts.native());
    }
    bool scrub(const char* label, float& value, float min, float max,
               const ScrubOptions& opts) {
        return cui_scrub_ex(ctx_, label, &value, min, max, &opts.native());
    }
    void readout(const char* label, const char* value, const ReadoutOptions& opts) {
        cui_readout_ex(ctx_, label, value, &opts.native());
    }
    /* Hover result refers to the service / day under the pointer, or -1. */
    UptimeResult uptime(const char* id, cui_uptime_service* services, int count,
                        const UptimeOptions& opts) {
        return UptimeResult::from(cui_uptime_ex(ctx_, id, services, count, &opts.native()));
    }

    /* ---------- network / API client helpers --------------------------- */
    /* The method / URL buffers are edited in place; keep them alive across
     * frames (RequestBar does). Returns send / cancel / changed flags. */
    RequestResult requestBar(const char* id, int& method, char* url, std::size_t cap,
                             const RequestBarOptions& opts) {
        return RequestResult::from(cui_request_bar_ex(ctx_, id, &method, url, cap, &opts.native()));
    }
    /* Pairs / count are edited in place; the array must have spare capacity
     * for CUI's trailing empty row (KeyValueEditor keeps that). */
    bool keyValueEditor(const char* id, cui_kv_pair* pairs, int* count, int capacity,
                        const KvEditorOptions& opts) {
        return cui_kv_editor_ex(ctx_, id, pairs, count, capacity, &opts.native());
    }
    void responseStatus(int status, double seconds, double bytes) {
        cui_response_status(ctx_, status, seconds, bytes);
    }
    /* Stateless helpers (no frame context needed beyond ctx_). */
    static std::string httpReason(int status) {
        const char* s = cui_http_reason(status);
        return s ? std::string(s) : std::string();
    }
    static std::string httpMethodName(int method) {
        const char* s = cui_http_method_name(method);
        return s ? std::string(s) : std::string();
    }
    /* Decode a URL's query string into enabled pairs; returns count written. */
    static int urlParams(const char* url, cui_kv_pair* pairs, int cap) {
        return cui_url_params(url, pairs, cap);
    }
    /* Encode enabled pairs back into the URL; returns false if it did not fit.
     * The URL is rebuilt through a temporary buffer, so a std::string is safe. */
    static bool urlSetParams(std::string& url, const cui_kv_pair* pairs, int count) {
        std::vector<char> buf(url.size() + 2048 + 1, 0);
        std::memcpy(&buf[0], url.c_str(), url.size() + 1);
        if (!cui_url_set_params(&buf[0], buf.size(), pairs, count)) return false;
        url.assign(&buf[0]);
        return true;
    }

    /* ---------- profiling views ---------------------------------------- */
    /* Spans' names are copied by CUI into deferred paint data, so a stack
     * array is safe; view / selected are edited in place. */
    FlameResult flameGraph(const char* id, cui_flame_span* spans, int count,
                           FlameView& view, int& selected, const FlameOptions& opts) {
        return FlameResult::from(cui_flame_graph_ex(ctx_, id, spans, count,
                                                    &view.nativeRef(), &selected, &opts.native()));
    }
    static void flameSort(cui_flame_span* spans, int count) { cui_flame_sort(spans, count); }
    Rect flameSpanRect(const char* id, const cui_flame_span* span) {
        return Rect::from(cui_flame_span_rect(ctx_, cui_make_id(ctx_, id), span));
    }
    /* Tracks' `collapsed` and view / selected are edited in place. Span names
     * are copied by CUI; markers live in TraceOptions. */
    TraceResult traceView(const char* id, cui_trace_track* tracks, int trackCount,
                          const cui_trace_span* spans, int spanCount,
                          TraceView& view, int& selected, const TraceOptions& opts) {
        return TraceResult::from(cui_trace_view_ex(ctx_, id, tracks, trackCount, spans,
                                                   spanCount, &view.nativeRef(), &selected, &opts.native()));
    }
    static void traceSort(cui_trace_span* spans, int count) { cui_trace_sort(spans, count); }
    StackTraceResult stackTrace(const char* id, const cui_stack_frame* frames, int count,
                                const StackTraceOptions& opts) {
        return StackTraceResult::from(cui_stack_trace_ex(ctx_, id, frames, count, &opts.native()));
    }
    WaterfallResult waterfall(const char* id, const cui_net_request* requests, int count,
                              const WaterfallOptions& opts) {
        return WaterfallResult::from(cui_waterfall_ex(ctx_, id, requests, count, &opts.native()));
    }
    /* Times / count are edited in place; keep them as widget members. */
    EventTrackResult eventTrack(const char* id, double* times, int& count, int capacity,
                                double min, double max, const EventTrackOptions& opts) {
        return EventTrackResult::from(cui_event_track_ex(ctx_, id, times, &count, capacity,
                                                         min, max, &opts.native()));
    }
    TimeHistogramResult timeHistogram(const char* id, double start, double bucketSeconds,
                                      int buckets, cui_histogram_series* series, int seriesCount,
                                      double& selStart, double& selEnd,
                                      const TimeHistogramOptions& opts) {
        return TimeHistogramResult::from(cui_time_histogram_ex(ctx_, id, start, bucketSeconds,
                    buckets, series, seriesCount, &selStart, &selEnd, &opts.native()));
    }

    /* ---------- visual editors ------------------------------------------ */
    CurveEditorResult curveEditor(const char* id, cui_curve_key* keys, int& count,
                                  int capacity, const CurveEditorOptions& opts) {
        return CurveEditorResult::from(cui_curve_editor_ex(ctx_, id, keys, &count,
                                                           capacity, &opts.native()));
    }
    static float curveEval(const cui_curve_key* keys, int count, float x) {
        return cui_curve_eval(keys, count, x);
    }
    GradientEditorResult gradientEditor(const char* id, cui_gradient_stop* stops,
                                        int& count, int capacity,
                                        const GradientEditorOptions& opts) {
        return GradientEditorResult::from(cui_gradient_editor_ex(ctx_, id, stops, &count,
                                                                 capacity, &opts.native()));
    }
    static Color gradientEval(const cui_gradient_stop* stops, int count, float t) {
        return Color::fromNative(cui_gradient_eval(stops, count, t));
    }
    TimelineEditorResult timelineEditor(const char* id, cui_timeline_track* tracks,
                                        int count, float& time,
                                        const TimelineEditorOptions& opts) {
        return TimelineEditorResult::from(cui_timeline_editor_ex(ctx_, id, tracks, count,
                                                                 &time, &opts.native()));
    }

    /* ---------- query builder / regex tester ---------------------------- */
    bool queryBuilder(const char* id, const cui_query_field* fields, int fieldCount,
                      cui_query_node* nodes, int& count, int capacity,
                      const QueryOptions& opts) {
        return cui_query_builder_ex(ctx_, id, fields, fieldCount, nodes, &count,
                                    capacity, &opts.native());
    }
    static std::string queryOpName(QueryType type, int op) {
        const char* s = cui_query_op_name(detail::to_c(type), op);
        return s ? std::string(s) : std::string();
    }
    static std::string queryText(const cui_query_field* fields, int fieldCount,
                                 const cui_query_node* nodes, int count,
                                 std::size_t cap = 512) {
        if (cap == 0) return std::string();
        std::vector<char> buf(cap, '\0');
        std::size_t n = cui_query_text(fields, fieldCount, nodes, count, &buf[0], cap);
        return std::string(&buf[0], n < cap ? n : cap - 1);
    }
    static bool queryMatch(const cui_query_field* fields, int fieldCount,
                           const cui_query_node* nodes, int count,
                           const char* const* values) {
        return cui_query_match(fields, fieldCount, nodes, count, values);
    }
    static RegexSearchResult regexSearch(const char* pattern, int flags,
                                         const char* text, int len, int from) {
        cui_regex_match m;
        const char* err = nullptr;
        int code = cui_regex_search(pattern, flags, text, len, from, &m, &err);
        return RegexSearchResult::from(code, RegexMatch::from(m),
                                       err ? std::string(err) : std::string());
    }
    RegexTesterResult regexTester(const char* id, char* pattern, std::size_t patternCap,
                                  char* text, std::size_t textCap,
                                  const RegexTesterOptions& opts) {
        return RegexTesterResult::from(cui_regex_tester_ex(ctx_, id, pattern, patternCap,
                                                           text, textCap, &opts.native()));
    }

    /* ---------- code review / version control --------------------------- */
    void metric(const char* label, const char* value, const MetricOptions& opts) {
        cui_metric_ex(ctx_, label, value, &opts.native());
    }
    /* Diagnostic and commit arrays are read during the call and copied by
     * CUI; the blame line array is copied too. Keep wrapper vectors alive in
     * the widget so their native pointers stay valid. */
    ProblemsResult problems(const char* id, const cui_diagnostic* diags, int count,
                            const ProblemsOptions& opts) {
        return ProblemsResult::from(cui_problems_ex(ctx_, id, diags, count, &opts.native()));
    }
    CommitGraphResult commitGraph(const char* id, const cui_commit* commits, int count,
                                  const CommitGraphOptions& opts) {
        return CommitGraphResult::from(cui_commit_graph_ex(ctx_, id, commits, count, &opts.native()));
    }
    CoverageResult coverage(const char* id, const cui_coverage_file* files, int count,
                            const CoverageOptions& opts) {
        return CoverageResult::from(cui_coverage_ex(ctx_, id, files, count, &opts.native()));
    }
    BlameResult blame(const char* id, const char* const* lines, const int* lineCommit,
                      int lineCount, const cui_blame_commit* commits, int commitCount,
                      const BlameOptions& opts) {
        return BlameResult::from(cui_blame_ex(ctx_, id, lines, lineCommit, lineCount,
                                              commits, commitCount, &opts.native()));
    }

    /* ---------- developer panels: pipeline / graph / tests / flags / API -- */
    /* Array inputs (jobs, nodes, edges, items, flags, endpoints) must stay
     * alive for the call; the CUI++ widgets own contiguous native arrays.
     * Strings pointed to by these structs are held by the wrapper objects. */
    PipelineResult pipeline(const char* id, const char* const* stages, int stageCount,
                            const cui_pipeline_job* jobs, int jobCount,
                            const PipelineOptions& opts) {
        return PipelineResult::from(cui_pipeline_ex(ctx_, id, stages, stageCount,
                                                    jobs, jobCount, &opts.native()));
    }
    GraphResult graphView(const char* id, const cui_graph_node* nodes, int nodeCount,
                          const cui_graph_edge* edges, int edgeCount,
                          const GraphOptions& opts) {
        return GraphResult::from(cui_graph_view_ex(ctx_, id, nodes, nodeCount,
                                                   edges, edgeCount, &opts.native()));
    }
    TestExplorerResult testExplorer(const char* id, const cui_test_item* items, int count,
                                    const TestExplorerOptions& opts) {
        return TestExplorerResult::from(cui_test_explorer_ex(ctx_, id, items, count,
                                                             &opts.native()));
    }
    /* `flags` is edited in place by CUI; callers must sync changes back. */
    FeatureFlagsResult featureFlags(const char* id, cui_feature_flag* flags, int count,
                                    const char* const* envs, int envCount,
                                    const FeatureFlagsOptions& opts) {
        return FeatureFlagsResult::from(cui_feature_flags_ex(ctx_, id, flags, count,
                                                             envs, envCount, &opts.native()));
    }
    ApiExplorerResult apiExplorer(const char* id, const cui_api_endpoint* endpoints, int count,
                                  const ApiExplorerOptions& opts) {
        return ApiExplorerResult::from(cui_api_explorer_ex(ctx_, id, endpoints, count,
                                                           &opts.native()));
    }

    int passwordStrength(const char* password) { return cui_password_strength(ctx_, password); }
    Color tokenColor(cui_token token) { return Color::fromNative(cui_token_color(ctx_, token)); }

    /* ---------- custom drawing ------------------------------------------ */
    /* Primitive draw calls append to the draw list immediately, so it is safe
     * to pass point arrays built on the stack. Coordinates are in points. */
    void drawRect(const Rect& r, const Corners& radius, Color fill) {
        cui_draw_rect(ctx_, r.native(), radius.native(), fill.native());
    }
    void drawRectBorder(const Rect& r, const Corners& radius, Color fill, Color border, float borderWidth) {
        cui_draw_rect_border(ctx_, r.native(), radius.native(), fill.native(), border.native(), borderWidth);
    }
    void drawRectGradient(const Rect& r, const Corners& radius, Color top, Color bottom) {
        cui_draw_rect_gradient(ctx_, r.native(), radius.native(), top.native(), bottom.native());
    }
    void drawShadow(const Rect& r, const Corners& radius, float blur, float spread,
                    Vec2 offset, Color color) {
        cui_draw_shadow(ctx_, r.native(), radius.native(), blur, spread, offset.native(), color.native());
    }
    void drawLine(Vec2 a, Vec2 b, float thickness, Color color) {
        cui_draw_line(ctx_, a.native(), b.native(), thickness, color.native());
    }
    void drawPolyline(const std::vector<Vec2>& points, float thickness, Color color, bool closed = false) {
        if (points.empty()) return;
        std::vector<cui_vec2> native;
        native.reserve(points.size());
        for (std::size_t i = 0; i < points.size(); ++i) native.push_back(points[i].native());
        cui_draw_polyline(ctx_, &native[0], static_cast<int>(native.size()), thickness, color.native(), closed);
    }
    void drawPolygon(const std::vector<Vec2>& points, Color color) {
        if (points.empty()) return;
        std::vector<cui_vec2> native;
        native.reserve(points.size());
        for (std::size_t i = 0; i < points.size(); ++i) native.push_back(points[i].native());
        cui_draw_polygon(ctx_, &native[0], static_cast<int>(native.size()), color.native());
    }
    void drawCircle(Vec2 center, float radius, Color color) {
        cui_draw_circle(ctx_, center.native(), radius, color.native());
    }
    void drawArc(Vec2 center, float radius, float a0, float a1, float thickness, Color color) {
        cui_draw_arc(ctx_, center.native(), radius, a0, a1, thickness, color.native());
    }
    void drawText(FontRole font, float size, Vec2 pos, Color color, const std::string& text) {
        cui_draw_text(ctx_, detail::to_c(font), size, pos.native(), color.native(), text.c_str(),
                      static_cast<int>(text.size()));
    }
    void drawIcon(const char* icon, const Rect& r, float size, Color color) {
        cui_draw_icon(ctx_, icon, r.native(), size, color.native());
    }
    void drawImage(cui_texture tex, const Rect& r, const Rect& uv, const Corners& radius, Color tint) {
        cui_draw_image(ctx_, tex, r.native(), uv.native(), radius.native(), tint.native());
    }

    void pushClip(const Rect& r) { cui_push_clip(ctx_, r.native()); }
    void popClip() { cui_pop_clip(ctx_); }

    TextMetrics measureText(FontRole font, float size, const std::string& text) {
        return TextMetrics::from(cui_measure_text(ctx_, detail::to_c(font), size,
                                                  text.c_str(), static_cast<int>(text.size())));
    }
    Rect lastRect() const { return Rect::from(cui_last_rect(ctx_)); }
    Rect getRect(cui_id id) const { return Rect::from(cui_get_rect(ctx_, id)); }
    bool lastHovered() const { return cui_last_hovered(ctx_); }

    /* A canvas paints itself after layout. `painter` is called with the final
     * rect; it must outlive the frame - keep it as a widget member. */
    CanvasResult canvas(const char* id, Size w, Size h, CanvasPainter& painter) {
        /* Pass user_size = 0: CUI then stores `user` as-is (its `if (user &&
         * user_size)` copy is skipped), so the thunk receives &painter directly.
         * We must NOT pass sizeof(pointer) - CUI would memcpy that many bytes
         * FROM &painter (i.e. the std::function's first 8 bytes, not the pointer). */
        return CanvasResult::from(cui_canvas(ctx_, id, w.native(), h.native(),
                                             &Frame::canvasThunk, &painter, 0));
    }

    /* ---------- capture / color / clipboard helpers --------------------- */
    void dotDisplay(const char* text, const DotDisplayOptions& opts) {
        cui_dot_display_ex(ctx_, text, &opts.native());
    }
    static Color oklch(float l, float c, float hDegrees, float alpha = 1.0f) {
        return Color::fromNative(cui_oklch(l, c, hDegrees, alpha));
    }
    static Color mix(Color a, Color b, float t) {
        return Color::fromNative(cui_mix(a.native(), b.native(), t));
    }
    static Color alpha(Color c, float multiplier) {
        return Color::fromNative(cui_alpha(c.native(), multiplier));
    }
    Color colorOf(Color c) { return Color::fromNative(cui_color_of(ctx_, c.native())); }
    Cursor cursor() const { return detail::cursor_from(cui_get_cursor(ctx_)); }
    float dpiScale() const { return cui_dpi_scale(ctx_); }
    void setClipboard(const std::string& text) { cui_set_clipboard_text(ctx_, text.c_str()); }
    std::string getClipboard() const {
        const char* s = cui_get_clipboard_text(ctx_);
        return s ? std::string(s) : std::string();
    }
    const cui_draw_data* drawData() const { return cui_get_draw_data(ctx_); }

    /* ---------- theme / fonts / localization --------------------------- */
    void setTheme(Theme t)  { cui_set_theme(ctx_, detail::to_c(t)); }
    void setAccent(Accent a){ cui_set_accent(ctx_, detail::to_c(a)); }
    Theme themeMode() const { return detail::theme_from(cui_get_theme_mode(ctx_)); }
    Accent accent() const   { return detail::accent_from(cui_get_accent(ctx_)); }
    static std::string accentName(Accent a) {
        const char* s = cui_accent_name(detail::to_c(a));
        return s ? std::string(s) : std::string();
    }
    ThemeStyle theme() { return ThemeStyle(cui_theme_get(ctx_)); }

    /* Font loading. The context owns loaded fonts; load each frame only on
     * change (e.g. once at startup), not unconditionally. */
    Font fontLoadMemory(const void* data, std::size_t size, bool copy = true) {
        return Font::fromNative(cui_font_load_memory(ctx_, data, size, copy));
    }
    Font fontLoadFile(const std::string& path) {
        return Font::fromNative(cui_font_load_file(ctx_, path.c_str()));
    }
    void fontSetRole(FontRole role, Font font) {
        cui_font_set_role(ctx_, detail::to_c(role), font.native());
    }
    void fontAddFallback(Font font, Font fallback) {
        cui_font_add_fallback(ctx_, font.native(), fallback.native());
    }
    TextMetrics measureText(Font font, float size, const std::string& text) {
        return TextMetrics::from(cui_measure_text(ctx_, font.native(), size,
                                                  text.c_str(), static_cast<int>(text.size())));
    }

    /* Localization. CUI keeps the table pointer, so the Strings object must
     * outlive its use (App::setStrings keeps a copy for you). */
    void setStrings(const Strings& strings) { cui_set_strings(ctx_, &strings.native()); }
    void clearStrings() { cui_set_strings(ctx_, nullptr); }
    Strings getStrings() const { return Strings::fromNative(cui_get_strings(ctx_)); }

private:
    static void canvasThunk(cui_ctx* ctx, cui_rect rect, void* user) {
        /* Frame::canvas passed &painter with user_size=0, so CUI forwards it
         * unchanged - `user` IS the CanvasPainter*. */
        CanvasPainter* painter = static_cast<CanvasPainter*>(user);
        if (painter && *painter) {
            Frame f(ctx);
            (*painter)(f, Rect::from(rect));
        }
    }
    cui_ctx* ctx_;
};

} // namespace cuiplus

#endif // CUIPLUS_FRAME_HPP
