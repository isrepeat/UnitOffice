#pragma once
#include "../../Enums/GridDirection.h"

#include "GridArea.h"

#include <stdexcept>
#include <optional>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    template<class TKey, class TComposition>
    struct GridGroup {
        TKey key;
        TComposition gridComposition;
        std::optional<enums::GridDirection> direction;
        std::optional<GridArea> anchor;
    };

    template<class TKey, class... TGroups>
    struct GridGroups {
        // Храним композиции по значению, включая временные строки и колонки.
        std::tuple<TGroups...> groups;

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