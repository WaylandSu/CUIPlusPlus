/*
 * CUI++ - observable properties, data binding and form models
 * ------------------------------------------------------------
 * This header is opt-in (it is NOT pulled in by cui++.hpp by default) because
 * it includes widgets.hpp for the built-in widget adapters. Including it has
 * no runtime or binary-size cost beyond what your code actually instantiates.
 *
 *   #include <cui++/binding.hpp>
 *
 *   Property<std::string> name("Ada");
 *   Property<bool>        agreed(false);
 *
 *   BindingGroup bindings;
 *   bindings.bindText(name, input);   // two-way for TextInput and friends
 *   bindings.bindText(title, label);  // one-way for Label / Text / ...
 *   bindings.bindValue(agreed, toggle);
 *
 *   FormModel form;
 *   form.add("name", name, required());
 *   form.add("agreed", agreed);
 *   if (form.submit()) { ... }
 *
 * Design notes
 *   - Pure C++11, header-only, no dependency beyond the standard library.
 *   - Property<T> notifies observers on real changes only (equal values are
 *     ignored). Notifications are reentrancy-safe: a set() from inside an
 *     observer is queued and delivered after the current round.
 *   - Connection is a lightweight handle; disconnecting it or destroying the
 *     Property both stop future notifications safely.
 *   - Binding installs a widget onChange callback that captures a weak state,
 *     so destroying a BindingGroup before its widgets cannot dangle.
 */
#ifndef CUIPLUS_BINDING_HPP
#define CUIPLUS_BINDING_HPP

#include "types.hpp"
#include "widget.hpp"
#include "widgets.hpp"

#include <cctype>
#include <cstddef>
#include <cstdio>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace cuiplus {

namespace detail {
typedef unsigned long ObserverId;

/* Type-erased observer list: lets Connection outlive the Property. */
struct ObserverListBase {
    virtual ~ObserverListBase() {}
    virtual void erase(ObserverId id) = 0;
};

template <class T>
struct ObserverList : ObserverListBase {
    typedef std::function<void(const T&, const T&)> Fn;
    struct Entry {
        ObserverId id;
        Fn fn;
    };

    std::vector<Entry> entries;
    ObserverId next;

    ObserverList() : next(1) {}

    ObserverId add(Fn fn) {
        Entry e;
        e.id = next++;
        e.fn = std::move(fn);
        entries.push_back(std::move(e));
        return e.id;
    }

    void erase(ObserverId id) override {
        for (std::size_t i = 0; i < entries.size(); ++i) {
            if (entries[i].id == id) {
                entries.erase(entries.begin() + static_cast<std::ptrdiff_t>(i));
                return;
            }
        }
    }

    void notify(const T& oldValue, const T& newValue) {
        /* Snapshot: an observer may subscribe/disconnect while we iterate. */
        std::vector<Entry> snapshot = entries;
        for (std::size_t i = 0; i < snapshot.size(); ++i)
            snapshot[i].fn(oldValue, newValue);
    }
};

/* Accept both void(const T& oldValue, const T& newValue) and void(const T&
 * newValue) observer callables. The int/ellipsis overload picks the 2-arg
 * form when available and falls back to the 1-arg form otherwise. */
template <class T, class F>
auto makeObserver(F fn, int) -> decltype(
    fn(std::declval<const T&>(), std::declval<const T&>()),
    std::function<void(const T&, const T&)>()) {
    return std::function<void(const T&, const T&)>(
        [fn](const T& oldValue, const T& newValue) { fn(oldValue, newValue); });
}

template <class T, class F>
std::function<void(const T&, const T&)> makeObserver(F fn, ...) {
    return std::function<void(const T&, const T&)>(
        [fn](const T&, const T& newValue) { fn(newValue); });
}
} // namespace detail

/* --------------------------------------------------------------------- */
/* Connection - a cancellable subscription                                */
/* --------------------------------------------------------------------- */
class Connection {
public:
    Connection() : id_(0) {}
    Connection(const std::weak_ptr<detail::ObserverListBase>& list, detail::ObserverId id)
        : list_(list), id_(id) {}

    void disconnect() {
        std::shared_ptr<detail::ObserverListBase> list = list_.lock();
        if (list) list->erase(id_);
        list_.reset();
        id_ = 0;
    }

    bool connected() const { return id_ != 0 && !list_.expired(); }

private:
    std::weak_ptr<detail::ObserverListBase> list_;
    detail::ObserverId id_;
};

/* --------------------------------------------------------------------- */
/* Property<T> - observable value                                         */
/* --------------------------------------------------------------------- */
template <class T, class Equal = std::equal_to<T> >
class Property {
public:
    typedef T value_type;
    typedef std::function<void(const T&, const T&)> Observer;

    Property() : value_(), observers_(new detail::ObserverList<T>()), notifying_(false) {}
    explicit Property(const T& value)
        : value_(value), observers_(new detail::ObserverList<T>()), notifying_(false) {}

    /* Copying a property copies its value; subscriptions are NOT copied. */
    Property(const Property& other)
        : value_(other.value_), observers_(new detail::ObserverList<T>()), notifying_(false) {}
    Property& operator=(const Property& other) {
        set(other.value_);
        return *this;
    }
    Property& operator=(const T& value) {
        set(value);
        return *this;
    }

    const T& get() const    { return value_; }
    const T& value() const  { return value_; }
    operator const T&() const { return value_; }

    void set(const T& value) {
        if (equal_(value_, value)) return;
        T oldValue = value_;
        value_ = value;
        queue_.push_back(std::make_pair(oldValue, value));
        if (notifying_) return; /* deliver later, from the outer set() */

        struct Guard {
            bool& flag;
            explicit Guard(bool& f) : flag(f) {}
            ~Guard() { flag = false; }
        } guard(notifying_);
        notifying_ = true;
        while (!queue_.empty()) {
            std::pair<T, T> change = queue_.front();
            queue_.pop_front();
            observers_->notify(change.first, change.second);
        }
    }

    template <class F>
    Connection onChange(F fn) {
        detail::ObserverId id = observers_->add(detail::makeObserver<T>(fn, 0));
        return Connection(observers_, id);
    }

    /* Weak reference to the observer list: expires when this Property dies,
     * which lets bindings and fields detect a dead model without dangling. */
    std::weak_ptr<detail::ObserverListBase> weakObservers() const { return observers_; }

private:
    T value_;
    Equal equal_;
    std::shared_ptr<detail::ObserverList<T> > observers_;
    std::deque<std::pair<T, T> > queue_;
    bool notifying_;
};

/* --------------------------------------------------------------------- */
/* ObservableVector<T> - observable collection for list-style widgets      */
/* --------------------------------------------------------------------- */
template <class T>
class ObservableVector {
public:
    typedef std::vector<T> value_type;

    ObservableVector() : property_() {}
    explicit ObservableVector(value_type v) : property_(std::move(v)) {}

    const value_type& get() const   { return property_.get(); }
    const value_type& value() const { return property_.value(); }
    std::size_t size() const        { return property_.get().size(); }
    bool empty() const              { return property_.get().empty(); }
    const T& operator[](std::size_t i) const { return property_.get()[i]; }

    void assign(value_type v) { property_.set(std::move(v)); }
    void push_back(const T& v) {
        value_type next = property_.get();
        next.push_back(v);
        property_.set(next);
    }
    bool erase(std::size_t i) {
        value_type next = property_.get();
        if (i >= next.size()) return false;
        next.erase(next.begin() + static_cast<std::ptrdiff_t>(i));
        property_.set(next);
        return true;
    }
    void clear() {
        if (!property_.get().empty()) {
            value_type empty;
            property_.set(empty);
        }
    }

    template <class F>
    Connection onChange(F fn) { return property_.onChange(std::move(fn)); }

    Property<value_type>& property() { return property_; }
    const Property<value_type>& property() const { return property_; }

private:
    Property<value_type> property_;
};

/* --------------------------------------------------------------------- */
/* Binding<T> - keeps a model property and a widget value in sync          */
/* --------------------------------------------------------------------- */
namespace detail {
template <class T>
struct BindingState {
    typedef std::function<T()> Getter;
    typedef std::function<void(const T&)> Setter;

    Property<T>* model;
    std::weak_ptr<detail::ObserverListBase> propertyAlive;
    Getter get;
    Setter set;
    bool alive;
    bool syncing;

    BindingState(Property<T>* m, Getter g, Setter s)
        : model(m), propertyAlive(m->weakObservers()), get(std::move(g)), set(std::move(s)),
          alive(true), syncing(false) {}

    bool modelAlive() const { return !propertyAlive.expired(); }

    void toTarget(const T& value) {
        if (syncing || !set) return;
        syncing = true;
        set(value);
        syncing = false;
    }

    void toSource() {
        if (!alive || !modelAlive() || syncing || !get) return;
        syncing = true;
        model->set(get());
        syncing = false;
    }
};
} // namespace detail

class BindingBase {
public:
    virtual ~BindingBase() {}
    virtual void sync() = 0;
};

template <class T>
class Binding : public BindingBase {
public:
    typedef T value_type;
    typedef typename detail::BindingState<T>::Getter Getter;
    typedef typename detail::BindingState<T>::Setter Setter;
    typedef std::function<void()> SourceCallback;

    Binding(Property<T>& model, Getter get, Setter set)
        : state_(new detail::BindingState<T>(&model, std::move(get), std::move(set))) {
        std::weak_ptr<detail::BindingState<T> > weak = state_;
        connection_ = model.onChange([weak](const T&, const T& next) {
            std::shared_ptr<detail::BindingState<T> > s = weak.lock();
            if (s && s->alive) s->toTarget(next);
        });
        sync();
    }

    ~Binding() {
        if (state_) state_->alive = false;
        connection_.disconnect();
    }

    Binding(const Binding&) = delete;
    Binding& operator=(const Binding&) = delete;

    void sync() override {
        if (state_ && state_->modelAlive()) state_->toTarget(state_->model->get());
    }
    void updateTarget() { sync(); }
    void updateSource() { if (state_) state_->toSource(); }

    /* `install` receives a zero-arg callback that pushes widget -> model. */
    template <class F>
    Binding& watch(F install) {
        std::weak_ptr<detail::BindingState<T> > weak = state_;
        install(SourceCallback([weak]() {
            std::shared_ptr<detail::BindingState<T> > s = weak.lock();
            if (s && s->alive) s->toSource();
        }));
        return *this;
    }

    Property<T>& model() const { return *state_->model; }

    std::weak_ptr<detail::BindingState<T> > weakState() const { return state_; }

private:
    std::shared_ptr<detail::BindingState<T> > state_;
    Connection connection_;
};

/* --------------------------------------------------------------------- */
/* Built-in widget adapters                                               */
/* --------------------------------------------------------------------- */
namespace detail {

template <class W>
struct ReadonlyTextAdapter {
    typedef std::string value_type;
    static std::string get(const W& w) { return w.text(); }
    static void set(W& w, const std::string& v) { w.setText(v); }
    template <class F> static void watch(W&, F) {}
};

template <class W>
struct EditTextAdapter {
    typedef std::string value_type;
    static std::string get(const W& w) { return w.text(); }
    static void set(W& w, const std::string& v) { w.setText(v); }
    template <class F> static void watch(W& w, F f) {
        w.onChange([f](W&, const std::string&) { f(); });
    }
};

template <class W>
struct BoolAdapter {
    typedef bool value_type;
    static bool get(const W& w) { return w.value(); }
    static void set(W& w, bool v) { w.setValue(v); }
    template <class F> static void watch(W& w, F f) {
        w.onChange([f](W&, bool) { f(); });
    }
};

template <class W>
struct FloatAdapter {
    typedef float value_type;
    static float get(const W& w) { return w.value(); }
    static void set(W& w, float v) { w.setValue(v); }
    template <class F> static void watch(W& w, F f) {
        w.onChange([f](W&, float) { f(); });
    }
};

template <class W>
struct DoubleAdapter {
    typedef double value_type;
    static double get(const W& w) { return w.value(); }
    static void set(W& w, double v) { w.setValue(v); }
    template <class F> static void watch(W& w, F f) {
        w.onChange([f](W&, double) { f(); });
    }
};

template <class W>
struct IndexAdapter {
    typedef int value_type;
    static int get(const W& w) { return w.index(); }
    static void set(W& w, int v) { w.setIndex(v); }
    template <class F> static void watch(W& w, F f) {
        w.onChange([f](W&, int) { f(); });
    }
};

} // namespace detail

/* --------------------------------------------------------------------- */
/* BindingGroup - owns bindings and offers typed convenience overloads     */
/* --------------------------------------------------------------------- */
class BindingGroup {
public:
    BindingGroup() {}
    ~BindingGroup() { clear(); }

    BindingGroup(const BindingGroup&) = delete;
    BindingGroup& operator=(const BindingGroup&) = delete;

    /* Manual binding for custom widgets. */
    template <class T>
    Binding<T>& add(Property<T>& model,
                    typename Binding<T>::Getter get,
                    typename Binding<T>::Setter set) {
        std::unique_ptr<Binding<T> > binding(new Binding<T>(model, std::move(get), std::move(set)));
        Binding<T>& ref = *binding;
        bindings_.push_back(std::move(binding));
        return ref;
    }

    void syncAll() {
        for (std::size_t i = 0; i < bindings_.size(); ++i) bindings_[i]->sync();
    }
    void clear() { bindings_.clear(); }
    std::size_t size() const { return bindings_.size(); }
    bool empty() const { return bindings_.empty(); }

    /* Text: display-only widgets are one-way, input widgets are two-way. */
    Binding<std::string>& bindText(Property<std::string>& model, TextWidgetBase& widget) {
        return adopt<detail::ReadonlyTextAdapter<TextWidgetBase>, TextWidgetBase>(model, widget);
    }
    Binding<std::string>& bindText(Property<std::string>& model, TextInput& widget) {
        return adopt<detail::EditTextAdapter<TextInput>, TextInput>(model, widget);
    }
    Binding<std::string>& bindText(Property<std::string>& model, TextArea& widget) {
        return adopt<detail::EditTextAdapter<TextArea>, TextArea>(model, widget);
    }
    Binding<std::string>& bindText(Property<std::string>& model, SearchInput& widget) {
        return adopt<detail::EditTextAdapter<SearchInput>, SearchInput>(model, widget);
    }
    Binding<std::string>& bindText(Property<std::string>& model, TagInput& widget) {
        return adopt<detail::EditTextAdapter<TagInput>, TagInput>(model, widget);
    }
    Binding<std::string>& bindText(Property<std::string>& model, InlineEdit& widget) {
        return adopt<detail::EditTextAdapter<InlineEdit>, InlineEdit>(model, widget);
    }

    Binding<bool>& bindValue(Property<bool>& model, Toggle& widget) {
        return adopt<detail::BoolAdapter<Toggle>, Toggle>(model, widget);
    }
    Binding<bool>& bindValue(Property<bool>& model, CheckBox& widget) {
        return adopt<detail::BoolAdapter<CheckBox>, CheckBox>(model, widget);
    }

    Binding<float>& bindValue(Property<float>& model, Slider& widget) {
        return adopt<detail::FloatAdapter<Slider>, Slider>(model, widget);
    }
    Binding<double>& bindValue(Property<double>& model, NumberInput& widget) {
        return adopt<detail::DoubleAdapter<NumberInput>, NumberInput>(model, widget);
    }

    Binding<int>& bindIndex(Property<int>& model, Select& widget) {
        return adopt<detail::IndexAdapter<Select>, Select>(model, widget);
    }
    Binding<int>& bindIndex(Property<int>& model, Segmented& widget) {
        return adopt<detail::IndexAdapter<Segmented>, Segmented>(model, widget);
    }
    Binding<int>& bindIndex(Property<int>& model, RadioGroup& widget) {
        return adopt<detail::IndexAdapter<RadioGroup>, RadioGroup>(model, widget);
    }

    /* Collections: one-way item synchronization to list-style widgets.
     * Selection stays a separate Property<int>, bound with bindIndex(). */
    Connection bindItems(ObservableVector<std::string>& model, Select& widget) {
        return adoptItems(model.property(), widget);
    }
    Connection bindItems(ObservableVector<std::string>& model, Segmented& widget) {
        return adoptItems(model.property(), widget);
    }
    Connection bindItems(ObservableVector<std::string>& model, RadioGroup& widget) {
        return adoptItems(model.property(), widget);
    }
    Connection bindItems(Property<std::vector<std::string> >& model, Select& widget) {
        return adoptItems(model, widget);
    }
    Connection bindItems(Property<std::vector<std::string> >& model, Segmented& widget) {
        return adoptItems(model, widget);
    }
    Connection bindItems(Property<std::vector<std::string> >& model, RadioGroup& widget) {
        return adoptItems(model, widget);
    }
    Connection bindItems(ObservableVector<std::string>& model, ToggleGroup& widget) {
        widget.setLabels(model.get());
        return model.onChange([&widget](const std::vector<std::string>&,
                                        const std::vector<std::string>& v) {
            widget.setLabels(v);
        });
    }

private:
    template <class W>
    Connection adoptItems(Property<std::vector<std::string> >& model, W& widget) {
        widget.setItems(model.get());
        return model.onChange([&widget](const std::vector<std::string>&,
                                        const std::vector<std::string>& v) {
            widget.setItems(v);
        });
    }
    template <class Adapter, class W, class T>
    Binding<T>& adopt(Property<T>& model, W& widget) {
        Binding<T>& binding = add(model,
                                  typename Binding<T>::Getter([&widget]() { return Adapter::get(widget); }),
                                  typename Binding<T>::Setter(
                                      [&widget](const T& v) { Adapter::set(widget, v); }));
        std::weak_ptr<detail::BindingState<T> > weak = binding.weakState();
        Adapter::watch(widget, [weak]() {
            std::shared_ptr<detail::BindingState<T> > s = weak.lock();
            if (s && s->alive) s->toSource();
        });
        return binding;
    }

    std::vector<std::unique_ptr<BindingBase> > bindings_;
};

/* --------------------------------------------------------------------- */
/* Validators                                                             */
/* --------------------------------------------------------------------- */
template <class T>
struct Validator {
    typedef std::function<std::string(const T&)> Type;
};

namespace detail {
inline std::string trimCopy(const std::string& text) {
    std::size_t begin = 0, end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return text.substr(begin, end - begin);
}

/* Small number formatter for default validator messages. Avoids <sstream>
 * and the locale machinery it drags into small GUI binaries. */
template <class T>
typename std::enable_if<std::is_integral<T>::value, std::string>::type
numberText(const T& value) {
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%lld", static_cast<long long>(value));
    return std::string(buffer);
}

template <class T>
typename std::enable_if<std::is_floating_point<T>::value, std::string>::type
numberText(const T& value) {
    char buffer[64];
    std::snprintf(buffer, sizeof buffer, "%g", static_cast<double>(value));
    return std::string(buffer);
}
} // namespace detail

inline Validator<std::string>::Type required(std::string message = "This field is required") {
    return Validator<std::string>::Type(
        [message](const std::string& v) { return detail::trimCopy(v).empty() ? message : std::string(); });
}

inline Validator<std::string>::Type minLength(std::size_t min,
                                              std::string message = std::string()) {
    if (message.empty())
        message = "Must be at least " + detail::numberText(min) + " characters";
    return Validator<std::string>::Type(
        [min, message](const std::string& v) { return v.size() < min ? message : std::string(); });
}

inline Validator<std::string>::Type maxLength(std::size_t max,
                                              std::string message = std::string()) {
    if (message.empty())
        message = "Must be at most " + detail::numberText(max) + " characters";
    return Validator<std::string>::Type(
        [max, message](const std::string& v) { return v.size() > max ? message : std::string(); });
}

inline Validator<std::string>::Type email(std::string message = "Enter a valid email address") {
    return Validator<std::string>::Type([message](const std::string& v) {
        std::string s = detail::trimCopy(v);
        std::size_t at = s.find('@');
        bool ok = at != std::string::npos && at > 0 && at + 1 < s.size() &&
                  s.find(' ', 0) == std::string::npos &&
                  s.find('.', at + 1) != std::string::npos &&
                  s.find('.', at + 1) + 1 < s.size();
        return ok ? std::string() : message;
    });
}

template <class T>
typename Validator<T>::Type inRange(T lo, T hi, std::string message = std::string()) {
    if (message.empty())
        message = "Must be between " + detail::numberText(lo) + " and " + detail::numberText(hi);
    return typename Validator<T>::Type([lo, hi, message](const T& v) {
        return (v < lo || v > hi) ? message : std::string();
    });
}

/* --------------------------------------------------------------------- */
/* FormModel - named fields, validation, dirty tracking, submit           */
/* --------------------------------------------------------------------- */
class FormModel;

namespace detail {
template <class V>
void appendValidators(V&) {}

template <class V, class F, class... Rest>
void appendValidators(V& validators, F fn, Rest... rest) {
    validators.push_back(typename V::value_type(fn));
    appendValidators(validators, rest...);
}

struct FieldBase {
    virtual ~FieldBase() {}
    virtual const std::string& name() const = 0;
    virtual std::string validate() const = 0;
    virtual void reset() = 0;
    virtual bool isDirty() const = 0;
};

template <class T>
struct Field : FieldBase {
    typedef typename Validator<T>::Type ValidatorFn;
    typedef std::vector<ValidatorFn> Validators;
    typedef std::function<void(const std::string&, const std::string&)> ErrorCallback;

    std::string name_;
    Property<T>* property_;
    std::weak_ptr<ObserverListBase> propertyAlive;
    T initial_;
    Validators validators_;
    ErrorCallback onError_;
    Connection connection_;

    Field(const std::string& name, Property<T>& property, const Validators& validators,
          const ErrorCallback& onError)
        : name_(name), property_(&property), propertyAlive(property.weakObservers()),
          initial_(property.get()), validators_(validators), onError_(onError) {
        connection_ = property.onChange([this](const T&, const T&) { report(); });
    }

    const std::string& name() const override { return name_; }

    bool alive() const { return !propertyAlive.expired(); }

    std::string validate() const override {
        if (!alive()) return std::string();
        std::string result;
        for (std::size_t i = 0; i < validators_.size(); ++i) {
            std::string err = validators_[i](property_->get());
            if (err.empty()) continue;
            if (!result.empty()) result += "; ";
            result += err;
        }
        return result;
    }

    void reset() override { if (alive()) property_->set(initial_); }

    bool isDirty() const override {
        return alive() && !(initial_ == property_->get());
    }

    void report() {
        if (onError_) onError_(name_, validate());
    }
};
} // namespace detail

class FormModel {
public:
    typedef std::function<void(FormModel&, const std::string&, const std::string&)> ValidationCallback;
    typedef std::function<void(FormModel&)> SubmitCallback;

    FormModel() : autoValidate_(true) {}
    ~FormModel() { clear(); }

    FormModel(const FormModel&) = delete;
    FormModel& operator=(const FormModel&) = delete;

    /* Register a field with zero or more validators. The property must
     * outlive this form model. */
    template <class T, class... Vs>
    void add(const std::string& name, Property<T>& property, Vs... validators) {
        typename detail::Field<T>::Validators list;
        detail::appendValidators(list, validators...);
        detail::Field<T>* field = new detail::Field<T>(
            name, property, list,
            [this](const std::string& fieldName, const std::string& error) {
                onFieldChanged(fieldName, error);
            });
        fields_.push_back(std::unique_ptr<detail::FieldBase>(field));
        index_[name] = field;
        if (autoValidate_) setError(name, field->validate());
    }

    bool has(const std::string& name) const { return index_.find(name) != index_.end(); }
    std::size_t fieldCount() const { return fields_.size(); }

    /* Typed access to a field's underlying property. Returns null when the
     * name is unknown or the field holds a different type. */
    template <class T>
    Property<T>* field(const std::string& name) {
        detail::FieldBase* base = find(name);
        if (!base) return nullptr;
        detail::Field<T>* typed = dynamic_cast<detail::Field<T>*>(base);
        return (typed && typed->alive()) ? typed->property_ : nullptr;
    }

    template <class T>
    T value(const std::string& name, const T& fallback = T()) const {
        const detail::FieldBase* base = const_cast<FormModel*>(this)->find(name);
        if (!base) return fallback;
        const detail::Field<T>* typed = dynamic_cast<const detail::Field<T>*>(base);
        return (typed && typed->alive()) ? typed->property_->get() : fallback;
    }

    std::string validateField(const std::string& name) {
        detail::FieldBase* base = find(name);
        if (!base) return std::string();
        std::string error = base->validate();
        setError(name, error);
        return error;
    }

    bool validate() {
        for (std::size_t i = 0; i < fields_.size(); ++i)
            setError(fields_[i]->name(), fields_[i]->validate());
        return errors_.empty();
    }

    bool isValid() const { return errors_.empty(); }
    bool isDirty() const {
        for (std::size_t i = 0; i < fields_.size(); ++i)
            if (fields_[i]->isDirty()) return true;
        return false;
    }

    bool isDirty(const std::string& name) const {
        detail::FieldBase* base = const_cast<FormModel*>(this)->find(name);
        return base ? base->isDirty() : false;
    }

    std::string error(const std::string& name) const {
        std::map<std::string, std::string>::const_iterator it = errors_.find(name);
        return it == errors_.end() ? std::string() : it->second;
    }

    const std::map<std::string, std::string>& errors() const { return errors_; }

    void clearErrors() {
        errors_.clear();
        if (validationCallback_) validationCallback_(*this, std::string(), std::string());
    }

    void reset() {
        for (std::size_t i = 0; i < fields_.size(); ++i) fields_[i]->reset();
        validate();   // rebuild errors from the restored values
    }

    void clear() {
        fields_.clear();
        index_.clear();
        errors_.clear();
    }

    bool submit() {
        if (!validate()) return false;
        if (submitCallback_) submitCallback_(*this);
        return true;
    }

    FormModel& onSubmit(SubmitCallback cb) { submitCallback_ = std::move(cb); return *this; }
    FormModel& onValidationChanged(ValidationCallback cb) {
        validationCallback_ = std::move(cb);
        return *this;
    }

    FormModel& autoValidate(bool enabled) {
        autoValidate_ = enabled;
        if (enabled) validate();
        return *this;
    }
    bool autoValidate() const { return autoValidate_; }

private:
    detail::FieldBase* find(const std::string& name) const {
        std::map<std::string, detail::FieldBase*>::const_iterator it = index_.find(name);
        return it == index_.end() ? nullptr : it->second;
    }

    void setError(const std::string& name, const std::string& error) {
        std::map<std::string, std::string>::iterator it = errors_.find(name);
        if (error.empty()) {
            if (it == errors_.end()) return;
            errors_.erase(it);
        } else {
            if (it != errors_.end() && it->second == error) return;
            errors_[name] = error;
        }
        if (validationCallback_) validationCallback_(*this, name, error);
    }

    /* Automatic revalidation of a field after its property changes. */
    void onFieldChanged(const std::string& name, const std::string& error) {
        if (autoValidate_) setError(name, error);
    }

    std::vector<std::unique_ptr<detail::FieldBase> > fields_;
    std::map<std::string, detail::FieldBase*> index_;
    std::map<std::string, std::string> errors_;
    ValidationCallback validationCallback_;
    SubmitCallback submitCallback_;
    bool autoValidate_;
};

} // namespace cuiplus

#endif // CUIPLUS_BINDING_HPP
