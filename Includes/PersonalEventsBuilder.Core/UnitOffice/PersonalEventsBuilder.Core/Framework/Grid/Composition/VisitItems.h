#pragma once
#include "Items/GridItemsData.h"

#include <tuple>
#include <span>

namespace unitoffice::personaleventsbuilder::core::framework::grid::composition {
    constexpr auto ResolveItem(const auto& item, const auto& findAreaFn) {
        if constexpr (requires { item.Resolve(findAreaFn); }) {
            return item.Resolve(findAreaFn);
        } else {
            return item;
        }
    }

    template<typename... TItems, typename TVisitor>
    constexpr void VisitItems(const std::tuple<TItems...>& elements, std::span<const items::GridItemsData> inputs, TVisitor&& visitor) {
        const auto emit = [&](const auto& item) {
            if constexpr (requires { item.has_value(); }) {
                if (item) {
                    visitor(*item);
                }
            } else {
                visitor(item);
            }
        };
        const auto visit = [&](const auto& item) {
            if constexpr (requires { item.Visit(inputs, emit); }) {
                item.Visit(inputs, emit);
            } else {
                emit(item);
            }
        };

        std::apply([&](const auto&... item) {
            (visit(item), ...);
        }, elements);
    }
}