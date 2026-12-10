#pragma once
#include <vector>
#include <memory>
#include <algorithm>
#include <functional>

namespace FurnitureSalon {

    template <typename T>
    class Repository {
    private:
        std::vector<std::shared_ptr<T>> items;

    public:
        Repository() = default;

        void add(const std::shared_ptr<T>& item) {
            items.push_back(item);
        }

        void add(const T& item) {
            items.push_back(std::make_shared<T>(item));
        }

        bool removeIf(const std::function<bool(const T&)>& pred) {
            auto newEnd = std::remove_if(items.begin(), items.end(),
                [&pred](const std::shared_ptr<T>& p) { return pred(*p); });
            bool removed = (newEnd != items.end());
            items.erase(newEnd, items.end());
            return removed;
        }

        template <typename Predicate>
        std::vector<std::shared_ptr<T>> find(Predicate pred) const {
            std::vector<std::shared_ptr<T>> result;
            for (const auto& item : items) {
                if (pred(*item)) result.push_back(item);
            }
            return result;
        }

        std::shared_ptr<T> findFirst(const std::function<bool(const T&)>& pred) const {
            for (const auto& item : items) {
                if (pred(*item)) return item;
            }
            return nullptr;
        }

        template <typename Comparator>
        void sortBy(Comparator comp) {
            std::sort(items.begin(), items.end(),
                [&comp](const std::shared_ptr<T>& a, const std::shared_ptr<T>& b) {
                    return comp(*a, *b);
                });
        }

        const std::vector<std::shared_ptr<T>>& all() const { return items; }
        std::size_t count() const { return items.size(); }
        void clear() { items.clear(); }
        bool empty() const { return items.empty(); }
    };

} 
