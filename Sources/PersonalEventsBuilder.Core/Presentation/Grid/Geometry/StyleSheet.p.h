#pragma once
#include "Rule.p.h"

#include <tuple>

namespace unitoffice::personaleventsbuilder::core::presentation::grid::geometry {
    template<typename... Rules>
    struct StyleSheet {
        std::tuple<Rules...> rules;

        consteval Style Resolve(const auto& context) const {
            Style result{};
            // Поздние правила заменяют только явно заданные размеры.
            std::apply([&](const auto&... rules) {
                (rules.Apply(context, result), ...);
            }, this->rules);
            return result;
        }
    };
}