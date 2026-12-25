#pragma once
#include "GridPresentationParams.h"
#include "GridBinding.h"

#include <type_traits>
#include <concepts>

namespace unitoffice::personaleventsbuilder::core::framework::grid::elements {
    namespace concepts {
        template<typename T>
        concept HasDefaultPresentation = requires(const T& element) {
            { element.crtp_DefaultPresentation() } -> std::same_as<GridPresentationParams>;
        };
    } // namespace concepts

    enum class GridSizing {
        Fixed,
        Dynamic
    };

    template<typename TDerived, GridSizing Sizing = GridSizing::Fixed>
    struct GridElement {
        static constexpr GridSizing sizing = Sizing;

        constexpr GridPresentationParams GetPresentation() const {
            if constexpr (concepts::HasDefaultPresentation<TDerived>) {
                return static_cast<const TDerived*>(this)->crtp_DefaultPresentation();
            }
            return {};
        }

        constexpr GridBinding<TDerived> Presentation(GridPresentationParams gridPresentationParams) const & {
            return {
                .element = static_cast<const TDerived*>(this),
                .presentation = gridPresentationParams,
            };
        }

        GridBinding<TDerived> Presentation(GridPresentationParams) const && = delete;

        constexpr GridBinding<TDerived> Size(int width, int height) const & {
            return GridBinding<TDerived>{ static_cast<const TDerived*>(this) }.Width(width).Height(height);
        }

        GridBinding<TDerived> Size(int width, int height) const && = delete;

        constexpr GridBinding<TDerived> Width(int value) const & {
            return GridBinding<TDerived>{ static_cast<const TDerived*>(this) }.Width(value);
        }

        GridBinding<TDerived> Width(int value) const && = delete;

        constexpr GridBinding<TDerived> Height(int value) const & {
            return GridBinding<TDerived>{ static_cast<const TDerived*>(this) }.Height(value);
        }

        GridBinding<TDerived> Height(int value) const && = delete;

        template<typename TKey, typename TSource>
        constexpr auto AlignHorizontallyTo(GridRangeReference<true, TKey, TSource> reference) const & {
            return GridBinding<TDerived>{ static_cast<const TDerived*>(this) }.AlignHorizontallyTo(reference);
        }

        template<typename TKey, typename TSource>
        auto AlignHorizontallyTo(GridRangeReference<true, TKey, TSource>) const && = delete;

        template<std::same_as<geometry::GridArea> TArea>
        constexpr GridBinding<TDerived> AlignHorizontallyTo(TArea area) const & {
            return this->AlignHorizontallyTo(area.HorizontalRange());
        }

        template<std::same_as<geometry::GridArea> TArea>
        GridBinding<TDerived> AlignHorizontallyTo(TArea area) const && = delete;

        constexpr GridBinding<TDerived> AlignHorizontallyTo(geometry::GridRange gridRange) const & {
            return GridBinding<TDerived>{ static_cast<const TDerived*>(this) }.AlignHorizontallyTo(gridRange);
        }

        GridBinding<TDerived> AlignHorizontallyTo(geometry::GridRange gridRange) const && = delete;

        template<typename TKey, typename TSource>
        constexpr auto AlignVerticallyTo(GridRangeReference<false, TKey, TSource> reference) const & {
            return GridBinding<TDerived>{ static_cast<const TDerived*>(this) }.AlignVerticallyTo(reference);
        }

        template<typename TKey, typename TSource>
        auto AlignVerticallyTo(GridRangeReference<false, TKey, TSource>) const && = delete;

        template<std::same_as<geometry::GridArea> TArea>
        constexpr GridBinding<TDerived> AlignVerticallyTo(TArea area) const & {
            return this->AlignVerticallyTo(area.VerticalRange());
        }

        template<std::same_as<geometry::GridArea> TArea>
        GridBinding<TDerived> AlignVerticallyTo(TArea area) const && = delete;

        constexpr GridBinding<TDerived> AlignVerticallyTo(geometry::GridRange gridRange) const & {
            return GridBinding<TDerived>{ static_cast<const TDerived*>(this) }.AlignVerticallyTo(gridRange);
        }

        GridBinding<TDerived> AlignVerticallyTo(geometry::GridRange gridRange) const && = delete;
    };

    namespace concepts {
        template<typename TElement>
        concept IsDerivedFromGridElement = std::derived_from<
            std::remove_cvref_t<TElement>,
            GridElement<std::remove_cvref_t<TElement>, std::remove_cvref_t<TElement>::sizing>
        >;

        template<typename TElement>
        concept IsDynamicGridElement = IsDerivedFromGridElement<TElement> && std::remove_cvref_t<TElement>::sizing == GridSizing::Dynamic;
    } // namespace concepts
}