#pragma once
#include "../../Enums/GridAlignment.h"
#include "../../Enums/GridDirection.h"

#include "GridComposition.h"
#include "GridElement.h"
#include "GridArea.h"

#include <type_traits>
#include <algorithm>
#include <stdexcept>
#include <optional>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <array>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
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

    public:
        GridCompositor() = delete;

        template<concepts::IsDerivedFromGridElement TElement>
        static constexpr auto st_Align(TElement& element, GridRange gridRange) {
            st_Validate(gridRange);
            return GridBinding<std::remove_cv_t<TElement>>{ std::addressof(element), gridRange };
        }

        template<typename... TElements>
            requires requires(TElements&&... elements) { std::array{ st_Bind(std::forward<TElements>(elements))... }; }
        static constexpr auto st_Row(TElements&&... elements) {
            return st_Sequence(true, std::array{ st_Bind(std::forward<TElements>(elements))... });
        }

        template<typename... TElements>
            requires requires(TElements&&... elements) { std::array{ st_Bind(std::forward<TElements>(elements))... }; }
        static constexpr auto st_Column(TElements&&... elements) {
            return st_Sequence(false, std::array{ st_Bind(std::forward<TElements>(elements))... });
        }

        static constexpr GridArea st_FromRanges(GridRange horizontal, GridRange vertical) {
            st_Validate(horizontal);
            st_Validate(vertical);
            return { horizontal.offset, vertical.offset, horizontal.size, vertical.size };
        }

        static constexpr GridArea st_At(GridPoint gridPoint, GridSize gridSize) {
            return st_FromRanges({ gridPoint.x, gridSize.width }, { gridPoint.y, gridSize.height });
        }

        static constexpr GridRange st_Span(GridRange first, GridRange last) {
            st_Validate(first);
            st_Validate(last);
            if (last.offset < first.offset || last.End() < first.End()) {
                throw std::invalid_argument("Reversed grid span");
            }
            return { first.offset, st_Checked(last.End() - first.offset) };
        }

        static constexpr int st_TotalSize(std::span<const int> sizes, int initial = 0) {
            if (initial < 0) {
                throw std::invalid_argument("Negative initial extent");
            }
            for (int size : sizes) {
                if (size <= 0) {
                    throw std::invalid_argument("Invalid grid extent");
                }
                initial = st_Checked(Coordinate_t{ initial } + size);
            }
            return initial;
        }

        static constexpr GridArea st_Union(GridArea first, GridArea second) {
            // Пустая область служит начальным значением при накоплении границ.
            if (first == GridArea{} && second == GridArea{}) {
                return {};
            }
            if (first == GridArea{}) {
                return st_At(second.Origin(), second.Size());
            }
            if (second == GridArea{}) {
                return st_At(first.Origin(), first.Size());
            }
            return st_FromRanges(
                st_Envelope(first.Horizontal(), second.Horizontal()),
                st_Envelope(first.Vertical(), second.Vertical())
            );
        }

        static constexpr bool st_Intersects(GridArea first, GridArea second) {
            if (first == GridArea{} || second == GridArea{}) {
                return false;
            }
            return st_Overlaps(first.Horizontal(), second.Horizontal())
                && st_Overlaps(first.Vertical(), second.Vertical());
        }

        static constexpr GridArea st_Rebase(GridArea area, GridPoint from, GridPoint to) {
            return st_At(
                {
                    st_Checked(Coordinate_t{ to.x } + area.x - from.x),
                    st_Checked(Coordinate_t{ to.y } + area.y - from.y),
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
            st_Validate(horizontal);
            st_Validate(vertical);

            // Вдоль направления задаём отступ, поперёк него выравниваем границы.
            switch (gridDirection) {
                case enums::GridDirection::Left:
                case enums::GridDirection::Right: {
                    const auto x = gridDirection == enums::GridDirection::Left
                        ? Coordinate_t{ anchor.x } - gap - gridSize.width
                        : horizontal.End() + gap;
                    return st_At({ st_Checked(x), st_Align(vertical, gridSize.height, gridAlignment) }, gridSize);
                }
                case enums::GridDirection::Above:
                case enums::GridDirection::Below: {
                    const auto y = gridDirection == enums::GridDirection::Above
                        ? Coordinate_t{ anchor.y } - gap - gridSize.height
                        : vertical.End() + gap;
                    return st_At({ st_Align(horizontal, gridSize.width, gridAlignment), st_Checked(y) }, gridSize);
                }
                default:
                    throw std::invalid_argument("Unknown grid direction");
            }
        }

        static constexpr GridArea st_Left(GridArea anchor, GridSize gridSize, enums::GridAlignment gridAlignment = enums::GridAlignment::Start, int gap = 0) {
            return st_Place(anchor, gridSize, enums::GridDirection::Left, gridAlignment, gap);
        }

        static constexpr GridArea st_Right(GridArea anchor, GridSize gridSize, enums::GridAlignment gridAlignment = enums::GridAlignment::Start, int gap = 0) {
            return st_Place(anchor, gridSize, enums::GridDirection::Right, gridAlignment, gap);
        }

        static constexpr GridArea st_Above(GridArea anchor, GridSize gridSize, enums::GridAlignment gridAlignment = enums::GridAlignment::Start, int gap = 0) {
            return st_Place(anchor, gridSize, enums::GridDirection::Above, gridAlignment, gap);
        }

        static constexpr GridArea st_Below(GridArea anchor, GridSize gridSize, enums::GridAlignment gridAlignment = enums::GridAlignment::Start, int gap = 0) {
            return st_Place(anchor, gridSize, enums::GridDirection::Below, gridAlignment, gap);
        }

    private:
        template<typename TElement, std::size_t TSize>
        static constexpr auto st_Sequence(bool horizontal, const std::array<GridBinding<TElement>, TSize>& bindings) {
            GridComposition<TElement, TSize> result{};
            int cursor = 0;
            for (std::size_t index = 0; index < TSize; ++index) {
                const auto& [element, range] = bindings[index];
                for (std::size_t previous = 0; previous < index; ++previous) {
                    if (bindings[previous].element == element) {
                        throw std::invalid_argument("Duplicate grid element");
                    }
                }

                // Первая привязка задаёт начало, остальные сохраняют порядок и промежутки.
                const auto size = st_Size(*element);
                const auto axis = range.value_or(GridRange{ cursor, horizontal ? size.width : size.height });
                if (index && axis.offset < cursor) {
                    throw std::invalid_argument("Overlapping or unordered grid elements");
                }
                result.regions[index] = {
                    .bounds = horizontal
                        ? st_FromRanges(axis, { 0, size.height })
                        : st_FromRanges({ 0, size.width }, axis),
                    .content = element,
                };
                cursor = st_Checked(axis.End());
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
            st_Checked(gridRange.End());
        }

        static constexpr GridRange st_Envelope(GridRange first, GridRange second) {
            st_Validate(first);
            st_Validate(second);
            const int offset = std::min(first.offset, second.offset);
            return { offset, st_Checked(std::max(first.End(), second.End()) - offset) };
        }

        static constexpr bool st_Overlaps(GridRange first, GridRange second) {
            st_Validate(first);
            st_Validate(second);
            return first.offset < second.End() && second.offset < first.End();
        }

        static constexpr int st_Align(GridRange anchor, int size, enums::GridAlignment gridAlignment) {
            const int difference = anchor.size - size;
            switch (gridAlignment) {
                case enums::GridAlignment::Start: return anchor.offset;
                case enums::GridAlignment::Center: return st_Checked(Coordinate_t{ anchor.offset } + difference / 2);
                case enums::GridAlignment::End: return st_Checked(anchor.End() - size);
                default: throw std::invalid_argument("Unknown grid alignment");
            }
        }
    };
}