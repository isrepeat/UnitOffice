#pragma once
#include "../Style/StyleResolver.h"

#include <type_traits>
#include <concepts>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    template<typename TDerived>
    struct GridElement {
        constexpr style::Style GetStyle() const {
            return style::StyleResolver::st_Resolve(static_cast<const TDerived&>(*this));
        }
    };

    namespace concepts {
        template<typename TElement>
        concept IsDerivedFromGridElement = std::derived_from<
            std::remove_cvref_t<TElement>,
            GridElement<std::remove_cvref_t<TElement>>
        >;
    }
}