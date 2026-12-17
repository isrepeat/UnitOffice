#pragma once
#include "Selector.p.h"
#include "Style.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::grid::geometry {
    template<typename Predicate>
    struct Rule {
        Selector<Predicate> selector;
        Style style;

        constexpr void Apply(const auto& context, Style& result) const {
            if (this->selector.matches(context)) {
                if (this->style.width) {
                    result.width = this->style.width;
                }
                if (this->style.height) {
                    result.height = this->style.height;
                }
            }
        }
    };
}