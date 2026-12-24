#pragma once
#include "../Style/StyleResolver.h"

#include <type_traits>
#include <concepts>

namespace unitoffice::personaleventsbuilder::core::presentation::framework::grid {
    enum class GridSizing {
        Fixed,
        Dynamic
    };

    template<typename TDerived, GridSizing Sizing = GridSizing::Fixed>
    struct GridElement {
        static constexpr GridSizing sizing = Sizing;

        constexpr style::Style GetStyle() const {
            return style::StyleResolver::st_Resolve(static_cast<const TDerived&>(*this));
        }
    };

    namespace concepts {
        template<typename TElement>
        concept IsDerivedFromGridElement = std::derived_from<
            std::remove_cvref_t<TElement>,
            GridElement<std::remove_cvref_t<TElement>, std::remove_cvref_t<TElement>::sizing>
        >;

        template<typename TElement>
        concept IsDynamicGridElement = IsDerivedFromGridElement<TElement> && std::remove_cvref_t<TElement>::sizing == GridSizing::Dynamic;
    }
}