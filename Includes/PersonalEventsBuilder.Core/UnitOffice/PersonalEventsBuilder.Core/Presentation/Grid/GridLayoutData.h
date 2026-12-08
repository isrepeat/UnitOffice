#pragma once
#include "GridRegion.h"

#include <type_traits>
#include <optional>
#include <variant>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    // Каждый шаг разрешает ключ только внутри выбранного объекта.
    template<typename TResult, typename TScope, typename TKey, typename... TKeys>
    const TResult* FindPath(const TScope& scope, const TKey& key, const TKeys&... keys) {
        if constexpr (requires { scope.Find(key); }) {
            const auto* child = scope.Find(key);
            if constexpr (sizeof...(keys) > 0) {
                return child ? FindPath<TResult>(*child, keys...) : nullptr;
            }
            else if constexpr (std::is_convertible_v<decltype(child), const TResult*>) {
                return child;
            }
        }
        else if constexpr (requires { typename TScope::GridRegionData_t; }) {
            return FindPath<TResult>(scope.data, key, keys...);
        }
        else if constexpr (requires { std::variant_size<TScope>::value; }) {
            return std::visit([&](const auto& value) {
                return FindPath<TResult>(value, key, keys...);
            }, scope);
        }
        return nullptr;
    }

    template<typename TResult, typename TScope, typename... TKeys>
    const TResult* FindPath(const TScope&&, const TKeys&...) = delete;

    template<typename TData, typename TKey>
    struct GridLayoutData {
        GridArea gridBounds{};
        GridArea contentBounds{};
        using Region_t = GridRegion<TData>;
        struct Entry {
            Region_t region;
            std::optional<TKey> key;
        };
        std::vector<Entry> entries;

        const Region_t* Find(const TKey& key) const & {
            for (const auto& entry : this->entries) {
                if (entry.key == key) {
                    return &entry.region;
                }
            }
            return nullptr;
        }

        const Region_t* Find(const TKey& key) const && = delete;

        const Region_t* FindRegion(const TKey& key) const & {
            return this->Find(key);
        }

        const Region_t* FindRegion(const TKey& key) const && = delete;
    };
}