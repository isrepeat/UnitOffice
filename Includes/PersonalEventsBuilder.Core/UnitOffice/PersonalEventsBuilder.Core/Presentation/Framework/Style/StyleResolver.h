#pragma once
#include "StyleTraits.h"

namespace unitoffice::personaleventsbuilder::core::presentation::framework::style {
    class StyleResolver {
    public:
        StyleResolver() = delete;

        template<class TElement>
        static constexpr Style st_Resolve(const TElement& element) {
            using Traits_t = StyleTraits<TElement>;
            static_assert(StyleResolver::st_Valid(Traits_t::defaults), "Style dimensions must be positive");
            Style result = Traits_t::defaults;
            if constexpr (requires { Traits_t::rules; }) {
                static_assert(StyleResolver::st_ValidRules<TElement>(), "Rule dimensions must be positive");
                const auto key = Traits_t::Key(element);
                for (const auto& rule : Traits_t::rules) {
                    if (Traits_t::Key(rule.element) == key) {
                        if (rule.style.width) {
                            result.width = rule.style.width;
                        }
                        if (rule.style.height) {
                            result.height = rule.style.height;
                        }
                    }
                }
            }
            return result;
        }

    private:
        static consteval bool st_Valid(Style style) {
            return style.width.value_or(1) > 0 && style.height.value_or(1) > 0;
        }

        template<class TElement>
        static consteval bool st_ValidRules() {
            for (const auto& rule : StyleTraits<TElement>::rules) {
                if (!StyleResolver::st_Valid(rule.style)) {
                    return false;
                }
            }
            return true;
        }
    };
}