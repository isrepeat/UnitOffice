#pragma once
#include "GridArea.h"

#include <stdexcept>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>
#include <span>

namespace unitoffice::personaleventsbuilder::core::framework::grid::geometry {
    struct GridGeometry {
        // Оси матрицы общие для всех ячеек. Дочерние области хранятся только для явного содержимого.
        std::vector<GridRange> columns;
        std::vector<GridRange> rows;
        std::vector<GridGeometry> children;
        const void* element{};
        GridArea area{};

        constexpr GridArea Bounds() const {
            if (this->columns.empty() && this->rows.empty()) {
                return this->area;
            }
            const auto x = GridGeometry::Extent(this->columns);
            const auto y = GridGeometry::Extent(this->rows);
            return { x.offset, y.offset, x.size, y.size };
        }

        constexpr GridArea GetArea(const auto& item) const {
            const GridArea* found = nullptr;
            this->Find(&item, found);
            if (!found) {
                throw std::invalid_argument("Unknown grid element");
            }
            return *found;
        }

        constexpr void Append(GridGeometry child) {
            const auto bounds = child.Bounds();
            if (bounds.width == 0 || bounds.height == 0) {
                return;
            }
            if (this->children.empty()) {
                this->area = bounds;
            } else {
                const auto x = GridGeometry::Envelope(this->area.HorizontalRange(), bounds.HorizontalRange());
                const auto y = GridGeometry::Envelope(this->area.VerticalRange(), bounds.VerticalRange());
                this->area = { x.offset, y.offset, x.size, y.size };
            }
            this->children.push_back(std::move(child));
        }

        constexpr GridArea GetArea(std::size_t column, std::size_t row) const {
            const auto& x = this->columns.at(column);
            const auto& y = this->rows.at(row);
            return { x.offset, y.offset, x.size, y.size };
        }

        constexpr void MoveTo(int x, int y) {
            const auto bounds = this->Bounds();
            this->Translate(std::int64_t{ x } - bounds.x, std::int64_t{ y } - bounds.y);
        }

        static constexpr auto MissingMeasurement = [](const auto&) -> GridArea {
            throw std::invalid_argument("Dynamic grid content requires measurement");
        };

    private:
        static constexpr int Checked(std::int64_t value) {
            if (!std::in_range<int>(value)) {
                throw std::overflow_error("Grid coordinate overflow");
            }
            return static_cast<int>(value);
        }

        constexpr void Find(const void* target, const GridArea*& found) const {
            if (this->element == target) {
                if (found) {
                    throw std::invalid_argument("Ambiguous grid element");
                }
                found = &this->area;
            }
            for (const auto& child : this->children) {
                child.Find(target, found);
            }
        }

        static constexpr GridRange Envelope(GridRange a, GridRange b) {
            const auto start = a.offset < b.offset ? a.offset : b.offset;
            const auto end = a.End() > b.End() ? a.End() : b.End();
            return { start, GridGeometry::Checked(end - start) };
        }

        constexpr void Translate(std::int64_t dx, std::int64_t dy) {
            if (this->area != GridArea{}) {
                this->area.x = GridGeometry::Checked(this->area.x + dx);
                this->area.y = GridGeometry::Checked(this->area.y + dy);
                this->area.HorizontalRange().Validate();
                this->area.VerticalRange().Validate();
            }
            for (auto& range : this->columns) {
                range.offset = GridGeometry::Checked(range.offset + dx);
                range.Validate();
            }
            for (auto& range : this->rows) {
                range.offset = GridGeometry::Checked(range.offset + dy);
                range.Validate();
            }
            for (auto& child : this->children) {
                child.Translate(dx, dy);
            }
        }

        static constexpr GridRange Extent(std::span<const GridRange> ranges) {
            if (ranges.empty()) {
                return {};
            }
            auto end = std::int64_t{ ranges.front().offset };
            for (const auto& range : ranges) {
                range.Validate();
                if (range.offset < end) {
                    throw std::invalid_argument("Overlapping grid ranges");
                }
                end = range.End();
            }
            return ranges.front().SpanTo(ranges.back());
        }
    };
}