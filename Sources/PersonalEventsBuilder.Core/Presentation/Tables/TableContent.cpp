#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Tables/TableContent.h"

#include <stdexcept>
#include <limits>

namespace unitoffice::personaleventsbuilder::core::presentation::tables {
    namespace details {
        int TotalSize(const std::vector<int>& sizes, int total) {
            for (const int size : sizes) {
                if (size <= 0 || size > (std::numeric_limits<int>::max)() - total) {
                    throw std::invalid_argument("Invalid table extent");
                }
                total += size;
            }
            return total;
        }
    } // namespace details

    grid::GridArea TableContent::Bounds() const {
        if (!this->data || this->geometry.headerHeight <= 0 ||
            this->geometry.columnWidths.size() != this->data->ColumnCount() ||
            this->geometry.rowHeights.size() != this->data->RowCount()) {
            throw std::invalid_argument("Invalid table geometry");
        }
        return {
            .width = details::TotalSize(this->geometry.columnWidths, 0),
            .height = details::TotalSize(this->geometry.rowHeights, this->geometry.headerHeight),
        };
    }
}