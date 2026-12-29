#pragma once
#include "Composition/Items/GridItems.h"
#include "Composition/GridMatrix.h"
#include "Composition/GridStack.h"
#include "Elements/GridElement.h"
#include "Elements/GridItem.h"
#include "Geometry/GridArea.h"
#include "Groups/GridGroupComposition.h"
#include "Groups/GridGroup.h"
#include "Enums/GridAlignment.h"
#include "Enums/GridDirection.h"

#include <type_traits>
#include <algorithm>
#include <stdexcept>
#include <concepts>
#include <optional>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <array>
#include <span>

namespace unitoffice::personaleventsbuilder::core::framework::grid {
    class GridCompositor {
        using Coordinate_t = std::int64_t;

        template<composition::concepts::IsGridComposition TLayout>
        static constexpr auto st_AsComposition(const TLayout& layout) {
            return layout;
        }

        template<typename TItem>
        static constexpr auto st_StackPart(const TItem& item) {
            if constexpr (elements::concepts::IsDynamicGridElement<TItem>) {
                return item.Bind();
            } else {
                return item;
            }
        }

        template<elements::concepts::IsDynamicGridElement TElement>
        static constexpr auto st_AsComposition(TElement& element) {
            return GridCompositor::st_HorizontalStack(element);
        }

        template<typename TElement>
        static constexpr auto st_AsComposition(elements::GridBinding<TElement> binding) {
            return GridCompositor::st_HorizontalStack(binding);
        }

        template<class TKey, class TContent>
        static constexpr auto st_Group(TKey key, TContent&& content, std::optional<enums::GridDirection> direction, std::optional<geometry::GridArea> anchor) {
            return groups::GridGroup{
                key,
                GridCompositor::st_AsComposition(std::forward<TContent>(content)),
                direction,
                anchor,
            };
        }

    public:
        template<typename TDesc>
        using Item_t = elements::GridItem<TDesc>;

        GridCompositor() = delete;

        template<class... TGroups>
        static constexpr auto st_Compose(geometry::GridArea contentBounds, TGroups... groups) {
            auto result = GridCompositor::st_Compose(groups...);
            result.contentBounds = contentBounds;
            return result;
        }

        //
        // Api
        //
        template<typename... TItems>
            requires (sizeof...(TItems) > 0 && (composition::concepts::IsStackItem<TItems> && ...))
        static constexpr auto st_HorizontalStack(TItems&&... items) {
            return composition::GridStack<true, decltype(GridCompositor::st_StackPart(items))...>{
                { GridCompositor::st_StackPart(items)... },
            };
        }

        template<typename... TItems>
            requires (sizeof...(TItems) > 0 && (composition::concepts::IsStackItem<TItems> && ...))
        static constexpr auto st_VerticalStack(TItems&&... items) {
            return composition::GridStack<false, decltype(GridCompositor::st_StackPart(items))...>{
                { GridCompositor::st_StackPart(items)... },
            };
        }

        template<typename TItem>
        static constexpr auto st_Items(std::size_t itemCount, TItem itemTemplate) {
            return composition::items::GridItems<TItem>{ {}, itemCount, itemTemplate };
        }

        template<typename TItem>
        static constexpr auto st_Items(composition::items::GridItemsSource gridItemsSource, TItem itemTemplate) {
            return composition::items::GridItems<TItem>{ gridItemsSource, 0, itemTemplate };
        }

        template<typename... TItems>
        static constexpr auto st_Columns(TItems... items) {
            return composition::GridAxis<true, TItems...>{ { items... } };
        }

        template<typename... TItems>
        static constexpr auto st_Rows(TItems... items) {
            return composition::GridAxis<false, TItems...>{ { items... } };
        }

        template<typename TColumns, typename TRows, typename... TCells>
            requires (TColumns::horizontal && !TRows::horizontal)
        static constexpr auto st_Grid(TColumns columns, TRows rows, TCells... cells) {
            return composition::GridMatrix<TColumns, TRows, TCells...>{ columns, rows, { cells... } };
        }

        template<typename TElement>
        static constexpr auto st_Cell(auto& column, auto& row, elements::GridBinding<TElement> binding) {
            if (binding.width || binding.height || binding.horizontal || binding.vertical) {
                throw std::invalid_argument("Grid cell size is defined by its tracks");
            }
            return composition::GridCell<const TElement*>{ &column, &row, binding.element, binding.presentation };
        }

        static constexpr auto st_Cell(auto& column, auto& row, auto&& content) {
            if constexpr (composition::concepts::IsGridComposition<decltype(content)>) {
                return composition::GridCell<std::remove_cvref_t<decltype(content)>>{ &column, &row, content };
            } else {
                static_assert(std::is_lvalue_reference_v<decltype(content)>);
                if constexpr (elements::concepts::IsDerivedFromGridElement<decltype(content)>) {
                    return composition::GridCell<decltype(&content)>{ &column, &row, &content, content.GetPresentation() };
                } else {
                    return composition::GridCell<decltype(&content)>{ &column, &row, &content };
                }
            }
        }

        template<class TKey, class TContent>
            requires requires { GridCompositor::st_AsComposition(std::declval<TContent>()); }
        static constexpr auto st_Primary(TKey key, TContent&& content) {
            return GridCompositor::st_Group(key, std::forward<TContent>(content), {}, {});
        }

        template<class TKey, class TContent>
            requires (!std::same_as<TKey, geometry::GridArea> && requires { GridCompositor::st_AsComposition(std::declval<TContent>()); })
        static constexpr auto st_Left(TKey key, TContent&& content, std::optional<geometry::GridArea> anchor = {}) {
            return GridCompositor::st_Group(key, std::forward<TContent>(content), enums::GridDirection::Left, anchor);
        }

        template<class TKey, class TContent>
            requires (!std::same_as<TKey, geometry::GridArea> && requires { GridCompositor::st_AsComposition(std::declval<TContent>()); })
        static constexpr auto st_Right(TKey key, TContent&& content, std::optional<geometry::GridArea> anchor = {}) {
            return GridCompositor::st_Group(key, std::forward<TContent>(content), enums::GridDirection::Right, anchor);
        }

        template<class TKey, class TContent>
            requires (!std::same_as<TKey, geometry::GridArea> && requires { GridCompositor::st_AsComposition(std::declval<TContent>()); })
        static constexpr auto st_Above(TKey key, TContent&& content, std::optional<geometry::GridArea> anchor = {}) {
            return GridCompositor::st_Group(key, std::forward<TContent>(content), enums::GridDirection::Above, anchor);
        }

        template<class TKey, class TContent>
            requires (!std::same_as<TKey, geometry::GridArea> && requires { GridCompositor::st_AsComposition(std::declval<TContent>()); })
        static constexpr auto st_Below(TKey key, TContent&& content, std::optional<geometry::GridArea> anchor = {}) {
            return GridCompositor::st_Group(key, std::forward<TContent>(content), enums::GridDirection::Below, anchor);
        }

        template<class TKey, class TPrimary, class... TCompositions>
        static constexpr auto st_Compose(groups::GridGroup<TKey, TPrimary> primary, groups::GridGroup<TKey, TCompositions>... groups) {
            // У основной группы нет направления, остальные размещаются относительно якоря.
            if (primary.direction || (!groups.direction || ...)) {
                throw std::invalid_argument("Expected a single leading primary group");
            }

            // Ключ однозначно определяет группу даже при разных типах содержимого.
            const std::array keys{
                primary.key,
                groups.key...,
            };
            for (std::size_t i = 0; i < keys.size(); ++i) {
                for (std::size_t j = 0; j < i; ++j) {
                    if (keys[i] == keys[j]) {
                        throw std::invalid_argument("Duplicate grid group");
                    }
                }
            }
            return groups::GridGroupComposition<TKey, decltype(primary), decltype(groups)...>{
                { primary, groups... },
            };
        }

        static constexpr geometry::GridArea st_FromRanges(geometry::GridRange horizontal, geometry::GridRange vertical) {
            horizontal.Validate();
            vertical.Validate();
            return { horizontal.offset, vertical.offset, horizontal.size, vertical.size };
        }

        static constexpr geometry::GridArea st_At(geometry::GridPoint gridPoint, geometry::GridSize gridSize) {
            return GridCompositor::st_FromRanges({ gridPoint.x, gridSize.width }, { gridPoint.y, gridSize.height });
        }

        static constexpr geometry::GridRange st_Span(geometry::GridRange first, geometry::GridRange last) {
            return first.SpanTo(last);
        }

        static constexpr int st_TotalSize(std::span<const int> sizes, int initial = 0) {
            if (initial < 0) {
                throw std::invalid_argument("Negative initial extent");
            }
            for (int size : sizes) {
                if (size <= 0) {
                    throw std::invalid_argument("Invalid grid extent");
                }
                initial = GridCompositor::st_Checked(Coordinate_t{ initial } + size);
            }
            return initial;
        }

        static constexpr geometry::GridArea st_Union(geometry::GridArea first, geometry::GridArea second) {
            // Пустая область служит начальным значением при накоплении границ.
            if (first == geometry::GridArea{} && second == geometry::GridArea{}) {
                return {};
            }
            if (first == geometry::GridArea{}) {
                return GridCompositor::st_At(second.Origin(), second.Size());
            }
            if (second == geometry::GridArea{}) {
                return GridCompositor::st_At(first.Origin(), first.Size());
            }
            return GridCompositor::st_FromRanges(
                GridCompositor::st_Envelope(first.HorizontalRange(), second.HorizontalRange()),
                GridCompositor::st_Envelope(first.VerticalRange(), second.VerticalRange())
            );
        }

        static constexpr bool st_Intersects(geometry::GridArea first, geometry::GridArea second) {
            if (first == geometry::GridArea{} || second == geometry::GridArea{}) {
                return false;
            }
            return GridCompositor::st_Overlaps(first.HorizontalRange(), second.HorizontalRange())
                && GridCompositor::st_Overlaps(first.VerticalRange(), second.VerticalRange());
        }

        static constexpr geometry::GridArea st_Rebase(geometry::GridArea area, geometry::GridPoint from, geometry::GridPoint to) {
            return GridCompositor::st_At(
                {
                    GridCompositor::st_Checked(Coordinate_t{ to.x } + area.x - from.x),
                    GridCompositor::st_Checked(Coordinate_t{ to.y } + area.y - from.y),
                },
                area.Size()
            );
        }

        static constexpr geometry::GridArea st_Place(
            geometry::GridArea anchor,
            geometry::GridSize gridSize,
            enums::GridDirection gridDirection,
            enums::GridAlignment gridAlignment = enums::GridAlignment::Start,
            int gap = 0
        ) {
            if (gap < 0 || gridSize.width <= 0 || gridSize.height <= 0) {
                throw std::invalid_argument("Invalid grid placement");
            }
            const auto horizontal = anchor.HorizontalRange();
            const auto vertical = anchor.VerticalRange();
            horizontal.Validate();
            vertical.Validate();

            // Вдоль направления задаём отступ, поперёк него выравниваем границы.
            switch (gridDirection) {
                case enums::GridDirection::Left:
                case enums::GridDirection::Right: {
                    const auto x = gridDirection == enums::GridDirection::Left
                        ? Coordinate_t{ anchor.x } - gap - gridSize.width
                        : horizontal.End() + gap;
                    return GridCompositor::st_At(
                        { GridCompositor::st_Checked(x), GridCompositor::st_Align(vertical, gridSize.height, gridAlignment) },
                        gridSize
                    );
                }
                case enums::GridDirection::Above:
                case enums::GridDirection::Below: {
                    const auto y = gridDirection == enums::GridDirection::Above
                        ? Coordinate_t{ anchor.y } - gap - gridSize.height
                        : vertical.End() + gap;
                    return GridCompositor::st_At(
                        { GridCompositor::st_Align(horizontal, gridSize.width, gridAlignment), GridCompositor::st_Checked(y) },
                        gridSize
                    );
                }
                default:
                    throw std::invalid_argument("Unknown grid direction");
            }
        }

        static constexpr geometry::GridArea st_Left(
            geometry::GridArea anchor,
            geometry::GridSize gridSize,
            enums::GridAlignment gridAlignment = enums::GridAlignment::Start,
            int gap = 0
        ) {
            return GridCompositor::st_Place(anchor, gridSize, enums::GridDirection::Left, gridAlignment, gap);
        }

        static constexpr geometry::GridArea st_Right(
            geometry::GridArea anchor,
            geometry::GridSize gridSize,
            enums::GridAlignment gridAlignment = enums::GridAlignment::Start,
            int gap = 0
        ) {
            return GridCompositor::st_Place(anchor, gridSize, enums::GridDirection::Right, gridAlignment, gap);
        }

        static constexpr geometry::GridArea st_Above(
            geometry::GridArea anchor,
            geometry::GridSize gridSize,
            enums::GridAlignment gridAlignment = enums::GridAlignment::Start,
            int gap = 0
        ) {
            return GridCompositor::st_Place(anchor, gridSize, enums::GridDirection::Above, gridAlignment, gap);
        }

        static constexpr geometry::GridArea st_Below(
            geometry::GridArea anchor,
            geometry::GridSize gridSize,
            enums::GridAlignment gridAlignment = enums::GridAlignment::Start,
            int gap = 0
        ) {
            return GridCompositor::st_Place(anchor, gridSize, enums::GridDirection::Below, gridAlignment, gap);
        }

    private:
        static constexpr int st_Checked(Coordinate_t value) {
            if (!std::in_range<int>(value)) {
                throw std::overflow_error("Grid coordinate overflow");
            }
            return static_cast<int>(value);
        }

        static constexpr geometry::GridRange st_Envelope(geometry::GridRange first, geometry::GridRange second) {
            first.Validate();
            second.Validate();
            const int offset = std::min(first.offset, second.offset);
            return { offset, GridCompositor::st_Checked(std::max(first.End(), second.End()) - offset) };
        }

        static constexpr bool st_Overlaps(geometry::GridRange first, geometry::GridRange second) {
            first.Validate();
            second.Validate();
            return first.offset < second.End() && second.offset < first.End();
        }

        static constexpr int st_Align(geometry::GridRange anchor, int size, enums::GridAlignment gridAlignment) {
            const int difference = anchor.size - size;
            switch (gridAlignment) {
                case enums::GridAlignment::Start: return anchor.offset;
                case enums::GridAlignment::Center: return GridCompositor::st_Checked(Coordinate_t{ anchor.offset } + difference / 2);
                case enums::GridAlignment::End: return GridCompositor::st_Checked(anchor.End() - size);
                default: throw std::invalid_argument("Unknown grid alignment");
            }
        }
    };
}