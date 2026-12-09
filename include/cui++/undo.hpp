/*
 * CUI++ - undo / redo command stack with property tracking
 * ---------------------------------------------------------
 * Opt-in header, pure C++11. The stack owns executed commands; Property<T>
 * changes can be recorded automatically (typing in a field merges into one
 * step), and FormModel fields can be attached with FormUndo.
 *
 *   #include <cui++/undo.hpp>
 *   Property<std::string> title("Hello");
 *   UndoStack history;
 *   Connection c = history.track(title, "title");
 *   title.set("World");        // recorded as one undo step
 *   history.undo();            // back to "Hello"
 *
 *   history.execute(new PropertyCommand<int>(count, 5, "count"));
 *   history.beginTransaction("Bulk edit");
 *   ...                        // changes merge into one composite step
 *   history.endTransaction();
 */
#ifndef CUIPLUS_UNDO_HPP
#define CUIPLUS_UNDO_HPP

#include "binding.hpp"

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace cuiplus {

/* ---------- command interface ---------- */
class UndoCommand {
public:
    virtual ~UndoCommand() {}
    virtual void execute() = 0;
    virtual void undo() = 0;
    virtual std::string label() const { return std::string(); }
    /* Non-empty key lets consecutive equivalent commands collapse. */
    virtual std::string mergeKey() const { return std::string(); }
    virtual bool mergeWith(const UndoCommand&) { return false; }
};

/* A command that moves a Property<T> between two values. */
template <class T>
class ValueCommand : public UndoCommand {
public:
    ValueCommand(Property<T>& property, const T& oldValue, const T& newValue,
                 const std::string& mergeKey = std::string())
        : property_(&property), old_(oldValue), new_(newValue), key_(mergeKey) {}

    void execute() override { if (property_) property_->set(new_); }
    void undo() override    { if (property_) property_->set(old_); }
    std::string label() const override { return key_; }
    std::string mergeKey() const override { return key_; }

    bool mergeWith(const UndoCommand& other) override {
        const ValueCommand<T>* o = dynamic_cast<const ValueCommand<T>*>(&other);
        if (!o || o->property_ != property_ || o->key_ != key_) return false;
        new_ = o->new_;   /* keep the earliest old_ so undo returns to start */
        return true;
    }

    Property<T>* property() const { return property_; }
    const T& oldValue() const { return old_; }
    const T& newValue() const { return new_; }

private:
    Property<T>* property_;
    T old_, new_;
    std::string key_;
};

/* Captures the property's current value at construction; execute() applies
 * the requested value. */
template <class T>
class PropertyCommand : public ValueCommand<T> {
public:
    PropertyCommand(Property<T>& property, const T& target,
                    const std::string& mergeKey = std::string())
        : ValueCommand<T>(property, property.get(), target, mergeKey) {}
};

/* Generic command from two callables. */
class LambdaCommand : public UndoCommand {
public:
    typedef std::function<void()> Fn;
    LambdaCommand(Fn doFn, Fn undoFn, const std::string& label = std::string(),
                  const std::string& mergeKey = std::string())
        : do_(std::move(doFn)), undo_(std::move(undoFn)),
          label_(label), key_(mergeKey) {}
    void execute() override { if (do_) do_(); }
    void undo() override    { if (undo_) undo_(); }
    std::string label() const override { return label_; }
    std::string mergeKey() const override { return key_; }
private:
    Fn do_, undo_;
    std::string label_, key_;
};

namespace detail {
class CompositeCommand : public UndoCommand {
public:
    explicit CompositeCommand(const std::string& label = std::string()) : label_(label) {}
    ~CompositeCommand() override {}

    void add(std::unique_ptr<UndoCommand> c) { if (c) children_.push_back(std::move(c)); }
    void execute() override {
        for (std::size_t i = 0; i < children_.size(); ++i) children_[i]->execute();
    }
    void undo() override {
        for (std::size_t i = children_.size(); i > 0; --i) children_[i - 1]->undo();
    }
    std::string label() const override { return label_; }
    bool empty() const { return children_.empty(); }
private:
    std::vector<std::unique_ptr<UndoCommand> > children_;
    std::string label_;
};
} // namespace detail

/* ---------- undo stack ---------- */
class UndoStack {
public:
    typedef std::function<void(UndoStack&)> ChangeCallback;

    UndoStack() : state_(new State()) { state_->owner = this; }
    ~UndoStack() { delete state_->transaction; }

    UndoStack(const UndoStack&) = delete;
    UndoStack& operator=(const UndoStack&) = delete;

    UndoStack& setLimit(std::size_t n) {
        state_->limit = n;
        trim(state_);
        return *this;
    }
    std::size_t limit() const { return state_->limit; }

    /* Execute a command and record it (or merge it into the top entry). */
    void execute(UndoCommand* c) {
        if (!c) return;
        c->execute();
        std::unique_ptr<UndoCommand> owned(c);
        if (!mergeIntoTop(*state_, owned.get())) add(state_, std::move(owned));
    }

    /* Record a change that has already been applied (used by track()). */
    void pushApplied(UndoCommand* c) {
        if (!c) return;
        std::unique_ptr<UndoCommand> owned(c);
        if (!mergeIntoTop(*state_, owned.get())) add(state_, std::move(owned));
    }

    bool undo() {
        State& s = *state_;
        if (s.applying || s.undo.empty()) return false;
        if (s.transaction) endTransaction();
        s.applying = true;
        std::unique_ptr<UndoCommand> c = std::move(s.undo.back());
        s.undo.pop_back();
        c->undo();
        s.redo.push_back(std::move(c));
        s.applying = false;
        notify();
        return true;
    }
    bool redo() {
        State& s = *state_;
        if (s.applying || s.redo.empty()) return false;
        if (s.transaction) endTransaction();
        s.applying = true;
        std::unique_ptr<UndoCommand> c = std::move(s.redo.back());
        s.redo.pop_back();
        c->execute();
        s.undo.push_back(std::move(c));
        s.applying = false;
        notify();
        return true;
    }

    bool canUndo() const { return !state_->undo.empty(); }
    bool canRedo() const { return !state_->redo.empty(); }
    std::size_t undoCount() const { return state_->undo.size(); }
    std::size_t redoCount() const { return state_->redo.size(); }
    std::string undoLabel() const {
        return state_->undo.empty() ? std::string() : state_->undo.back()->label();
    }
    std::string redoLabel() const {
        return state_->redo.empty() ? std::string() : state_->redo.back()->label();
    }

    void clear() {
        State& s = *state_;
        s.undo.clear();
        s.redo.clear();
        if (s.transaction) { delete s.transaction; s.transaction = nullptr; }
        s.depth = 0;
        notify();
    }

    UndoStack& onChanged(ChangeCallback cb) { state_->onChange = std::move(cb); return *this; }

    /* Group all changes until endTransaction() into a single step. Nesting is
     * counted; only the outermost call commits the composite. */
    void beginTransaction(const std::string& label = std::string()) {
        if (!state_->transaction) state_->transaction = new detail::CompositeCommand(label);
        ++state_->depth;
    }
    void endTransaction() {
        State& s = *state_;
        if (s.depth == 0) return;
        if (--s.depth == 0 && s.transaction) {
            detail::CompositeCommand* composite = s.transaction;
            s.transaction = nullptr;
            std::unique_ptr<UndoCommand> c(composite);
            if (!composite->empty()) add(state_, std::move(c));
        }
    }
    void cancelTransaction() {
        delete state_->transaction;
        state_->transaction = nullptr;
        state_->depth = 0;
    }
    bool inTransaction() const { return state_->transaction != nullptr; }

    /* Automatically record changes to an observable property. The returned
     * connection can be disconnected to stop tracking. */
    template <class T>
    Connection track(Property<T>& property, const std::string& mergeKey = std::string()) {
        std::weak_ptr<State> weak = state_;
        return property.onChange([weak, &property, mergeKey](const T& oldValue, const T& newValue) {
            std::shared_ptr<State> s = weak.lock();
            if (!s || s->applying) return;
            pushApplied(s, new ValueCommand<T>(property, oldValue, newValue, mergeKey));
        });
    }

private:
    struct State {
        std::vector<std::unique_ptr<UndoCommand> > undo, redo;
        std::size_t limit;
        bool applying;
        detail::CompositeCommand* transaction;
        int depth;
        ChangeCallback onChange;
        UndoStack* owner;
        State() : limit(100), applying(false), transaction(nullptr), depth(0), owner(nullptr) {}
    };

    static bool mergeIntoTop(State& s, UndoCommand* incoming) {
        if (!incoming || incoming->mergeKey().empty()) return false;
        if (s.transaction || s.undo.empty()) return false;
        UndoCommand* top = s.undo.back().get();
        if (top->mergeKey() != incoming->mergeKey()) return false;
        if (!top->mergeWith(*incoming)) return false;
        s.redo.clear();
        return true;
    }
    static void add(std::shared_ptr<State>& state, std::unique_ptr<UndoCommand> c) {
        State& s = *state;
        if (s.transaction) { s.transaction->add(std::move(c)); return; }
        s.undo.push_back(std::move(c));
        s.redo.clear();
        trim(state);
        notify(state);
    }
    static void pushApplied(std::shared_ptr<State>& state, UndoCommand* c) {
        if (!c) return;
        std::unique_ptr<UndoCommand> owned(c);
        if (!mergeIntoTop(*state, owned.get())) add(state, std::move(owned));
    }
    static void trim(std::shared_ptr<State>& state) {
        State& s = *state;
        while (s.undo.size() > s.limit) s.undo.erase(s.undo.begin());
        while (s.redo.size() > s.limit) s.redo.erase(s.redo.begin());
    }
    void notify() { notify(state_); }
    static void notify(std::shared_ptr<State>& state) {
        if (state->onChange && state->owner) state->onChange(*state->owner);
    }

    std::shared_ptr<State> state_;
};

/* Attach the fields of a FormModel to an UndoStack. Each tracked field uses
 * its field name as the merge key, so consecutive edits collapse into one
 * undo step. Keep the FormUndo object alive for as long as tracking is wanted;
 * its destructor disconnects all subscriptions. */
class FormUndo {
public:
    explicit FormUndo(UndoStack& stack) : stack_(&stack) {}
    ~FormUndo() { clear(); }

    FormUndo(const FormUndo&) = delete;
    FormUndo& operator=(const FormUndo&) = delete;

    template <class T>
    FormUndo& field(FormModel& form, const std::string& name) {
        Property<T>* property = form.field<T>(name);
        if (property)
            connections_.push_back(stack_->track(*property, "form." + name));
        return *this;
    }
    template <class T>
    FormUndo& property(Property<T>& property, const std::string& mergeKey) {
        connections_.push_back(stack_->track(property, mergeKey));
        return *this;
    }
    void clear() {
        for (std::size_t i = 0; i < connections_.size(); ++i)
            connections_[i].disconnect();
        connections_.clear();
    }
    std::size_t trackedCount() const { return connections_.size(); }

private:
    UndoStack* stack_;
    std::vector<Connection> connections_;
};

} // namespace cuiplus

#endif // CUIPLUS_UNDO_HPP
