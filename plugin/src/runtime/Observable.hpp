#pragma once
#include <functional>
#include <vector>
#include <string>
#include <cstdint>
#include <algorithm>

namespace NightUI {

using SubscriptionId = uint32_t;

template<typename T>
class Observable {
public:
    explicit Observable(T value = T{}) : value_(std::move(value)) {}

    const T& Get() const { return value_; }

    void Set(T value) {
        if (value_ == value) return;
        value_ = std::move(value);
        for (auto& [id, fn] : subscribers_) {
            fn(value_);
        }
    }

    SubscriptionId Subscribe(std::function<void(const T&)> fn) {
        auto id = nextId_++;
        subscribers_.push_back({id, std::move(fn)});
        return id;
    }

    void Unsubscribe(SubscriptionId id) {
        subscribers_.erase(
            std::remove_if(subscribers_.begin(), subscribers_.end(),
                [id](const auto& pair) { return pair.first == id; }),
            subscribers_.end()
        );
    }

    void ClearSubscribers() { subscribers_.clear(); }

private:
    T value_;
    std::vector<std::pair<SubscriptionId, std::function<void(const T&)>>> subscribers_;
    SubscriptionId nextId_ = 1;
};

enum class ListAction { Add = 0, Remove = 1, Clear = 2 };

template<typename T>
struct ListChangeEvent {
    ListAction action;
    int index = -1;
    const T* item = nullptr; // valid for Add/Remove
};

template<typename T>
class ObservableList {
public:
    int Size() const { return static_cast<int>(items_.size()); }

    const T& Get(int index) const { return items_[index]; }

    void Add(T item) {
        items_.push_back(std::move(item));
        int idx = Size() - 1;
        ListChangeEvent<T> evt{ListAction::Add, idx, &items_[idx]};
        Notify(evt);
    }

    void Remove(int index) {
        if (index < 0 || index >= Size()) return;
        ListChangeEvent<T> evt{ListAction::Remove, index, &items_[index]};
        Notify(evt);
        items_.erase(items_.begin() + index);
    }

    void Clear() {
        items_.clear();
        ListChangeEvent<T> evt{ListAction::Clear, -1, nullptr};
        Notify(evt);
    }

    SubscriptionId Subscribe(std::function<void(ListChangeEvent<T>)> fn) {
        auto id = nextId_++;
        subscribers_.push_back({id, std::move(fn)});
        return id;
    }

    void Unsubscribe(SubscriptionId id) {
        subscribers_.erase(
            std::remove_if(subscribers_.begin(), subscribers_.end(),
                [id](const auto& pair) { return pair.first == id; }),
            subscribers_.end()
        );
    }

private:
    void Notify(const ListChangeEvent<T>& evt) {
        for (auto& [id, fn] : subscribers_) {
            fn(evt);
        }
    }

    std::vector<T> items_;
    std::vector<std::pair<SubscriptionId, std::function<void(ListChangeEvent<T>)>>> subscribers_;
    SubscriptionId nextId_ = 1;
};

} // namespace NightUI
