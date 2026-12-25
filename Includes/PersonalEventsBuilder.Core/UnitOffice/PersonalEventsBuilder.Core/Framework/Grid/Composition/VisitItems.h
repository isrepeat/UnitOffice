#pragma once
#include "Items/GridItemsData.h"

#include <tuple>
#include <span>

namespace unitoffice::personaleventsbuilder::core::framework::grid::composition {
    template<typename... TItems, typename TVisitor>
    constexpr void VisitItems(const std::tuple<TItems...>& elements, std::span<const items::GridItemsData> inputs, TVisitor&& visitor) {
        const auto visit = [&](const auto& item) {
            if constexpr (requires { item.Visit(inputs, visitor); }) {
                item.Visit(inputs, visitor);
            } else {
                visitor(item);
            }
        };

        std::apply([&](const auto&... item) {
            (visit(item), ...);
        }, elements);
    }
}