#pragma once
#include <type_traits>
#include <variant>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    class GridPath {
    public:
        GridPath() = delete;

        // Каждый шаг разрешает ключ только внутри выбранного объекта.
        template<typename TResult, typename TScope, typename TKey, typename... TKeys>
        static const TResult* st_FindPath(const TScope& scope, const TKey& key, const TKeys&... keys) {
            if constexpr (requires { scope.Find(key); }) {
                const auto* child = scope.Find(key);
                if constexpr (sizeof...(keys) > 0) {
                    return child ? GridPath::st_FindPath<TResult>(*child, keys...) : nullptr;
                }
                else if constexpr (std::is_convertible_v<decltype(child), const TResult*>) {
                    return child;
                }
            }
            else if constexpr (requires { typename TScope::GridRegionData_t; }) {
                return GridPath::st_FindPath<TResult>(scope.content, key, keys...);
            }
            else if constexpr (requires { std::variant_size<TScope>::value; }) {
                return std::visit([&](const auto& value) {
                    return GridPath::st_FindPath<TResult>(value, key, keys...);
                }, scope);
            }
            return nullptr;
        }

        template<typename TResult, typename TScope, typename... TKeys>
        static const TResult* st_FindPath(const TScope&&, const TKeys&...) = delete;
    };
}