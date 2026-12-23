#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/TableContent.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridCompositor.h"

#include <stdexcept>
#include <utility>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        int Extent(std::span<const grid::GridRange> ranges, int origin) {
            auto end = std::int64_t{ origin };
            for (const auto& range : ranges) {
                if (range.size <= 0 || range.offset < end || !std::in_range<int>(range.End())) {
                    throw std::invalid_argument("Invalid or overlapping table ranges");
                }
                end = range.End();
            }
            if (!std::in_range<int>(end - origin)) {
                throw std::overflow_error("Table extent overflow");
            }
            return static_cast<int>(end - origin);
        }
    } // namespace details

    grid::GridArea TableContent::Bounds() const {
        const auto& geometry = this->geometry;
        if (!this->data || geometry.headerHeight <= 0 || geometry.columns.empty() ||
            geometry.columns.size() != this->data->ColumnCount() ||
            geometry.rows.size() != this->data->RowCount()) {
            throw std::invalid_argument("Invalid table geometry");
        }
        const int x = geometry.columns.front().offset;
        const int width = details::Extent(geometry.columns, x);
        const int body = details::Extent(geometry.rows, geometry.headerHeight);
        const int height = body ? static_cast<int>(geometry.rows.back().End()) : geometry.headerHeight;
        return grid::GridCompositor::st_At({ x, 0 }, { width, height });
    }
}