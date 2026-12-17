#pragma once

namespace unitoffice::personaleventsbuilder::core::presentation::grid::geometry {
    template<typename Predicate>
    struct Selector {
        Predicate matches;

        template<typename Right>
        consteval auto operator&&(Selector<Right> right) const {
            return grid::geometry::Selector{ [left = *this, right](const auto& context) {
                return left.matches(context) && right.matches(context);
            } };
        }
    };
}