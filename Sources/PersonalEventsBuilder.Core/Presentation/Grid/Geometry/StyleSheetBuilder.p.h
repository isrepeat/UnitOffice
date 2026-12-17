#pragma once
#include "StyleSheet.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::grid::geometry {
    class StyleSheetBuilder {
    public:
        StyleSheetBuilder() = delete;

        template<typename Predicate>
        static consteval auto st_Rule(Selector<Predicate> selector, Style style) {
            if (style.width.value_or(1) <= 0 || style.height.value_or(1) <= 0) {
                throw "Grid dimensions must be positive";
            }
            return Rule<Predicate>{ selector, style };
        }

        static consteval auto st_Create(auto... rules) {
            return StyleSheet{ std::tuple{ rules... } };
        }
    };
}