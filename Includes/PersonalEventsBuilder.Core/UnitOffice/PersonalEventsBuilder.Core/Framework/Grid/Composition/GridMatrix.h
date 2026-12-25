#pragma once
#include "GridComposition.h"
#include "GridAxis.h"
#include "GridCell.h"

#include <stdexcept>
#include <optional>
#include <cstddef>
#include <utility>
#include <array>
#include <tuple>
#include <span>

namespace unitoffice::personaleventsbuilder::core::framework::grid::composition {
    template<typename TColumns, typename TRows, typename... TCells>
    struct GridMatrix {
        TColumns columns;
        TRows rows;
        std::tuple<TCells...> cells;

        constexpr auto Resolve(const auto& findAreaFn) const {
            auto resolvedColumns = this->columns.Resolve(findAreaFn);
            auto resolvedRows = this->rows.Resolve(findAreaFn);
            return GridMatrix<decltype(resolvedColumns), decltype(resolvedRows), TCells...>{
                std::move(resolvedColumns), std::move(resolvedRows), this->cells
            };
        }

        constexpr void VisitElements(auto&& visitor) const {
            this->VisitPlacements([&](const auto& element, const auto&) {
                visitor(element);
            });
        }

        constexpr void VisitPlacements(auto&& visitor) const {
            const auto visit = [&](const auto& cell) {
                if constexpr (concepts::IsGridComposition<decltype(cell.content)>) {
                    cell.content.VisitPlacements(visitor);
                } else {
                    visitor(*cell.content, cell.presentation);
                }
            };
            std::apply([&](const auto&... cell) {
                (visit(cell), ...);
            }, this->cells);
        }

        constexpr geometry::GridRange GetHorizontalRange(const auto& column) const {
            return this->columns.GetRange(column);
        }

        constexpr geometry::GridRange GetVerticalRange(const auto& row) const {
            return this->rows.GetRange(row);
        }

        constexpr geometry::GridArea GetArea(const auto& column, const auto& row) const {
            const auto x = this->GetHorizontalRange(column);
            const auto y = this->GetVerticalRange(row);
            return { x.offset, y.offset, x.size, y.size };
        }

        constexpr geometry::GridGeometry Create(const auto&... inputs) const {
            return this->Arrange(std::array<items::GridItemsData, sizeof...(inputs)>{ inputs... });
        }

        constexpr geometry::GridGeometry Arrange(std::span<const items::GridItemsData> inputs) const {
            return this->Arrange(inputs, geometry::GridGeometry::MissingMeasurement);
        }

        constexpr geometry::GridGeometry Arrange(std::span<const items::GridItemsData> inputs, const auto& measure) const {
            return this->ArrangeTracks(inputs, measure, [](const auto&) {});
        }

        constexpr geometry::GridGeometry ArrangeColumns(std::span<const items::GridItemsData> inputs, auto&& onColumn) const {
            return this->ArrangeTracks(inputs, geometry::GridGeometry::MissingMeasurement, onColumn);
        }

    private:
        constexpr geometry::GridGeometry ArrangeTracks(std::span<const items::GridItemsData> inputs, const auto& measure, auto&& onColumn) const {
            // Оси разворачиваются независимо, без перебора всех пересечений.
            geometry::GridGeometry result;
            this->columns.VisitTracks(inputs, [&](const auto& column, geometry::GridRange range) {
                onColumn(column);
                result.columns.push_back(range);
            });
            this->rows.VisitTracks(inputs, [&](const auto&, geometry::GridRange range) {
                result.rows.push_back(range);
            });
            result.Bounds();

            // Для явно заданных ячеек размещаем содержимое в пределах пересечения.
            std::apply([&](const auto&... cell) {
                (this->Place(result, cell, inputs, measure), ...);
            }, this->cells);
            return result;
        }

        static constexpr std::size_t Index(const auto& axis, const void* element, std::span<const items::GridItemsData> inputs) {
            std::optional<std::size_t> index;
            std::size_t current = 0;
            axis.VisitTracks(inputs, [&](const auto& track, geometry::GridRange) {
                if (&track == element) {
                    if (index) {
                        throw std::invalid_argument("Ambiguous cell coordinate");
                    }
                    index = current;
                }
                ++current;
            });
            if (!index) {
                throw std::invalid_argument("Unknown cell coordinate");
            }
            return *index;
        }

        constexpr void Place(geometry::GridGeometry& gridGeometry, const auto& cell, std::span<const items::GridItemsData> inputs, const auto& measure) const {
            const auto area = gridGeometry.GetArea(
                GridMatrix::Index(this->columns, cell.column, inputs),
                GridMatrix::Index(this->rows, cell.row, inputs)
            );
            for (const auto& child : gridGeometry.children) {
                if (child.Bounds().x == area.x && child.Bounds().y == area.y) {
                    throw std::invalid_argument("Duplicate grid cell");
                }
            }
            if constexpr (concepts::IsGridComposition<decltype(cell.content)>) {
                auto nested = cell.content.Arrange(inputs, measure);
                const auto bounds = nested.Bounds();
                if (bounds.width > area.width || bounds.height > area.height) {
                    throw std::invalid_argument("Cell content exceeds grid area");
                }
                nested.MoveTo(area.x, area.y);
                gridGeometry.children.push_back(std::move(nested));
            } else {
                gridGeometry.children.push_back(geometry::GridGeometry{ .element = cell.content, .area = area });
            }
        }
    };
}