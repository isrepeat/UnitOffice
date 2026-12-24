#pragma once
#include "../Enums/GridAlignment.h"
#include "../Enums/GridDirection.h"

#include "GridRegionComposition.h"
#include "GridGroupComposition.h"
#include "GridElement.h"
#include "GridGroup.h"
#include "GridArea.h"

#include <type_traits>
#include <algorithm>
#include <stdexcept>
#include <optional>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <memory>
#include <array>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::framework::grid {
    class GridCompositor {
        using Coordinate_t = std::int64_t;

        template<typename TElement>
        struct GridBinding {
            const TElement* element;
            std::optional<GridRange> range;
        };

        // Временной может быть привязка, но не сама декларация.
        template<typename TElement>
            requires (concepts::IsDerivedFromGridElement<TElement> || std::same_as<std::remove_cv_t<TElement>, GridSize>)
        static constexpr auto st_Bind(TElement& element) {
            return GridBinding<std::remove_cv_t<TElement>>{ std::addressof(element), std::nullopt };
        }

        template<typename TElement>
        static constexpr auto st_Bind(GridBinding<TElement> binding) {
            return binding;
        }

        template<class TElement, std::size_t TSize>
        static constexpr auto st_AsComposition(const GridRegionComposition<TElement, TSize>& gridRegionComposition) {
            return gridRegionComposition;
        }

        template<class TElement>
            requires (concepts::IsDerivedFromGridElement<TElement> || std::same_as<std::remove_cv_t<TElement>, GridSize>)
        static constexpr auto st_AsComposition(TElement& element) {
            if constexpr (concepts::IsDynamicGridElement<TElement>) {
                GridRegionComposition<std::remove_cv_t<TElement>, 1> result{};
                result.regions.front().content = std::addressof(element);
                return result;
            } else {
                return GridCompositor::st_Row(element);
            }
        }

        template<class TKey, class TContent>
        static constexpr auto st_Group(TKey key, TContent&& content, std::optional<enums::GridDirection> direction, std::optional<GridArea> anchor) {
            return GridGroup{
                key,
                GridCompositor::st_AsComposition(std::forward<TContent>(content)),
                direction,
                anchor,
            };
        }

    public:
        GridCompositor() = delete;

        template<class... TGroups>
        static constexpr auto st_Compose(GridArea contentBounds, TGroups... groups) {
            auto result = st_Compose(groups...);
            result.contentBounds = contentBounds;
            return result;
        }

        //
        // Api
        //
        template<concepts::IsDerivedFromGridElement TElement>
        static constexpr auto st_Align(TElement& element, GridRange gridRange) {
            GridCompositor::st_Validate(gridRange);
            return GridBinding<std::remove_cv_t<TElement>>{ std::addressof(element), gridRange };
        }

        template<typename... TElements>
            requires requires(TElements&&... elements) { std::array{ GridCompositor::st_Bind(std::forward<TElements>(elements))... }; }
        static constexpr auto st_Row(TElements&&... elements) {
            return GridCompositor::st_Sequence(true, std::array{ GridCompositor::st_Bind(std::forward<TElements>(elements))... });
        }

        template<typename... TElements>
            requires requires(TElements&&... elements) { std::array{ GridCompositor::st_Bind(std::forward<TElements>(elements))... }; }
        static constexpr auto st_Column(TElements&&... elements) {
            return GridCompositor::st_Sequence(false, std::array{ GridCompositor::st_Bind(std::forward<TElements>(elements))... });
        }

        template<class TKey, class TContent>
            requires requires { GridCompositor::st_AsComposition(std::declval<TContent>()); }
        static constexpr auto st_Primary(TKey key, TContent&& content) {
            return GridCompositor::st_Group(key, std::forward<TContent>(content), {}, {});
        }

        template<class TKey, class TContent>
            requires (!std::same_as<TKey, GridArea> && requires { GridCompositor::st_AsComposition(std::declval<TContent>()); })
        static constexpr auto st_Left(TKey key, TContent&& content, std::optional<GridArea> anchor = {}) {
            return GridCompositor::st_Group(key, std::forward<TContent>(content), enums::GridDirection::Left, anchor);
        }

        template<class TKey, class TContent>
            requires (!std::same_as<TKey, GridArea> && requires { GridCompositor::st_AsComposition(std::declval<TContent>()); })
        static constexpr auto st_Right(TKey key, TContent&& content, std::optional<GridArea> anchor = {}) {
            return GridCompositor::st_Group(key, std::forward<TContent>(content), enums::GridDirection::Right, anchor);
        }

        template<class TKey, class TContent>
            requires (!std::same_as<TKey, GridArea> && requires { GridCompositor::st_AsComposition(std::declval<TContent>()); })
        static constexpr auto st_Above(TKey key, TContent&& content, std::optional<GridArea> anchor = {}) {
            return GridCompositor::st_Group(key, std::forward<TContent>(content), enums::GridDirection::Above, anchor);
        }

        template<class TKey, class TContent>
            requires (!std::same_as<TKey, GridArea> && requires { GridCompositor::st_AsComposition(std::declval<TContent>()); })
        static constexpr auto st_Below(TKey key, TContent&& content, std::optional<GridArea> anchor = {}) {
            return GridCompositor::st_Group(key, std::forward<TContent>(content), enums::GridDirection::Below, anchor);
        }

        template<class TKey, class TPrimary, class... TCompositions>
        static constexpr auto st_Compose(GridGroup<TKey, TPrimary> primary, GridGroup<TKey, TCompositions>... groups) {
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
            return GridGroupComposition<TKey, decltype(primary), decltype(groups)...>{
                { primary, groups... },
            };
        }

        static constexpr GridArea st_FromRanges(GridRange horizontal, GridRange vertical) {
            GridCompositor::st_Validate(horizontal);
            GridCompositor::st_Validate(vertical);
            return { horizontal.offset, vertical.offset, horizontal.size, vertical.size };
        }

        static constexpr GridArea st_At(GridPoint gridPoint, GridSize gridSize) {
            return GridCompositor::st_FromRanges({ gridPoint.x, gridSize.width }, { gridPoint.y, gridSize.height });
        }

        static constexpr GridRange st_Span(GridRange first, GridRange last) {
            GridCompositor::st_Validate(first);
            GridCompositor::st_Validate(last);
            if (last.offset < first.offset || last.End() < first.End()) {
                throw std::invalid_argument("Reversed grid span");
            }
            return { first.offset, GridCompositor::st_Checked(last.End() - first.offset) };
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

        static constexpr GridArea st_Union(GridArea first, GridArea second) {
            // Пустая область служит начальным значением при накоплении границ.
            if (first == GridArea{} && second == GridArea{}) {
                return {};
            }
            if (first == GridArea{}) {
                return GridCompositor::st_At(second.Origin(), second.Size());
            }
            if (second == GridArea{}) {
                return GridCompositor::st_At(first.Origin(), first.Size());
            }
            return GridCompositor::st_FromRanges(
                GridCompositor::st_Envelope(first.Horizontal(), second.Horizontal()),
                GridCompositor::st_Envelope(first.Vertical(), second.Vertical())
            );
        }

        static constexpr bool st_Intersects(GridArea first, GridArea second) {
            if (first == GridArea{} || second == GridArea{}) {
                return false;
            }
            return GridCompositor::st_Overlaps(first.Horizontal(), second.Horizontal())
                && GridCompositor::st_Overlaps(first.Vertical(), second.Vertical());
        }

        static constexpr GridArea st_Rebase(GridArea area, GridPoint from, GridPoint to) {
            return GridCompositor::st_At(
                {
                    GridCompositor::st_Checked(Coordinate_t{ to.x } + area.x - from.x),
                    GridCompositor::st_Checked(Coordinate_t{ to.y } + area.y - from.y),
                },
                area.Size()
            );
        }

        static constexpr GridArea st_Place(
            GridArea anchor,
            GridSize gridSize,
            enums::GridDirection gridDirection,
            enums::GridAlignment gridAlignment = enums::GridAlignment::Start,
            int gap = 0
        ) {
            if (gap < 0 || gridSize.width <= 0 || gridSize.height <= 0) {
                throw std::invalid_argument("Invalid grid placement");
            }
            const auto horizontal = anchor.Horizontal();
            const auto vertical = anchor.Vertical();
            GridCompositor::st_Validate(horizontal);
            GridCompositor::st_Validate(vertical);

            // Вдоль направления задаём отступ, поперёк него выравниваем границы.
            switch (gridDirection) {
                case enums::GridDirection::Left:
                case enums::GridDirection::Right: {
                    const auto x = gridDirection == enums::GridDirection::Left
                        ? Coordinate_t{ anchor.x } - gap - gridSize.width
                        : horizontal.End() + gap;
                    return GridCompositor::st_At({ GridCompositor::st_Checked(x), GridCompositor::st_Align(vertical, gridSize.height, gridAlignment) }, gridSize);
                }
                case enums::GridDirection::Above:
                case enums::GridDirection::Below: {
                    const auto y = gridDirection == enums::GridDirection::Above
                        ? Coordinate_t{ anchor.y } - gap - gridSize.height
                        : vertical.End() + gap;
                    return GridCompositor::st_At({ GridCompositor::st_Align(horizontal, gridSize.width, gridAlignment), GridCompositor::st_Checked(y) }, gridSize);
                }
                default:
                    throw std::invalid_argument("Unknown grid direction");
            }
        }

        static constexpr GridArea st_Left(GridArea anchor, GridSize gridSize, enums::GridAlignment gridAlignment = enums::GridAlignment::Start, int gap = 0) {
            return GridCompositor::st_Place(anchor, gridSize, enums::GridDirection::Left, gridAlignment, gap);
        }

        static constexpr GridArea st_Right(GridArea anchor, GridSize gridSize, enums::GridAlignment gridAlignment = enums::GridAlignment::Start, int gap = 0) {
            return GridCompositor::st_Place(anchor, gridSize, enums::GridDirection::Right, gridAlignment, gap);
        }

        static constexpr GridArea st_Above(GridArea anchor, GridSize gridSize, enums::GridAlignment gridAlignment = enums::GridAlignment::Start, int gap = 0) {
            return GridCompositor::st_Place(anchor, gridSize, enums::GridDirection::Above, gridAlignment, gap);
        }

        static constexpr GridArea st_Below(GridArea anchor, GridSize gridSize, enums::GridAlignment gridAlignment = enums::GridAlignment::Start, int gap = 0) {
            return GridCompositor::st_Place(anchor, gridSize, enums::GridDirection::Below, gridAlignment, gap);
        }

    private:
        template<typename TElement, std::size_t TSize>
        static constexpr auto st_Sequence(bool horizontal, const std::array<GridBinding<TElement>, TSize>& bindings) {
            GridRegionComposition<TElement, TSize> result{};
            int cursor = 0;
            for (std::size_t index = 0; index < TSize; ++index) {
                const auto& [element, range] = bindings[index];
                for (std::size_t previous = 0; previous < index; ++previous) {
                    if (bindings[previous].element == element) {
                        throw std::invalid_argument("Duplicate grid element");
                    }
                }

                // Первая привязка задаёт начало, остальные сохраняют порядок и промежутки.
                const auto size = GridCompositor::st_Size(*element);
                const auto axis = range.value_or(GridRange{ cursor, horizontal ? size.width : size.height });
                if (index && axis.offset < cursor) {
                    throw std::invalid_argument("Overlapping or unordered grid elements");
                }
                result.regions[index] = {
                    .bounds = horizontal
                        ? GridCompositor::st_FromRanges(axis, { 0, size.height })
                        : GridCompositor::st_FromRanges({ 0, size.width }, axis),
                    .content = element,
                };
                cursor = GridCompositor::st_Checked(axis.End());
            }
            return result;
        }

        static constexpr GridSize st_Size(GridSize gridSize) {
            return gridSize;
        }

        template<typename TElement>
        static constexpr GridSize st_Size(const TElement& element) {
            const auto resolved = element.GetStyle();
            if (!resolved.width || !resolved.height) {
                throw std::invalid_argument("Grid element requires both width and height");
            }
            return { *resolved.width, *resolved.height };
        }

        static constexpr int st_Checked(Coordinate_t value) {
            if (!std::in_range<int>(value)) {
                throw std::overflow_error("Grid coordinate overflow");
            }
            return static_cast<int>(value);
        }

        static constexpr void st_Validate(GridRange gridRange) {
            if (gridRange.size <= 0) {
                throw std::invalid_argument("Invalid grid extent");
            }
            GridCompositor::st_Checked(gridRange.End());
        }

        static constexpr GridRange st_Envelope(GridRange first, GridRange second) {
            GridCompositor::st_Validate(first);
            GridCompositor::st_Validate(second);
            const int offset = std::min(first.offset, second.offset);
            return { offset, GridCompositor::st_Checked(std::max(first.End(), second.End()) - offset) };
        }

        static constexpr bool st_Overlaps(GridRange first, GridRange second) {
            GridCompositor::st_Validate(first);
            GridCompositor::st_Validate(second);
            return first.offset < second.End() && second.offset < first.End();
        }

        static constexpr int st_Align(GridRange anchor, int size, enums::GridAlignment gridAlignment) {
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