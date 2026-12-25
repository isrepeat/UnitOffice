#pragma once
#include "../Geometry/GridArea.h"

#include <stdexcept>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core::framework::grid::groups {
    template<class TKey, class... TGroups>
    struct GridGroupComposition {
        // Храним композиции по значению, включая временные строки и колонки.
        std::tuple<TGroups...> groups;
        geometry::GridArea contentBounds{};

        constexpr const auto& Primary() const & {
            return std::get<0>(this->groups);
        }

        template<class TVisitorFn>
        constexpr void Visit(const TKey& key, TVisitorFn&& visitorFn) const {
            const auto visitFn = [&](const auto&... groups) {
                return ((groups.key == key && (visitorFn(groups), true)) || ...);
            };
            if (!std::apply(visitFn, this->groups)) {
                throw std::invalid_argument("Unknown grid group");
            }
        }
    };
}