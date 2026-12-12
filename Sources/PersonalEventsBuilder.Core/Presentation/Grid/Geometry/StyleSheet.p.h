#pragma once
#include <optional>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core::presentation::grid::geometry {
    struct Style {
        std::optional<int> width;
        std::optional<int> height;
    };

    template<typename Predicate>
    struct Selector {
        Predicate matches;
    };

    template<typename Left, typename Right>
    consteval auto operator&&(Selector<Left> left, Selector<Right> right) {
        return Selector{ [left, right](const auto& context) {
            return left.matches(context) && right.matches(context);
        } };
    }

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

    template<typename Predicate>
    consteval auto rule(Selector<Predicate> selector, Style style) {
        if (style.width.value_or(1) <= 0 || style.height.value_or(1) <= 0) {
            throw "Grid dimensions must be positive";
        }
        return Rule<Predicate>{ selector, style };
    }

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

    consteval auto stylesheet(auto... rules) {
        return StyleSheet{ std::tuple{ rules... } };
    }
}