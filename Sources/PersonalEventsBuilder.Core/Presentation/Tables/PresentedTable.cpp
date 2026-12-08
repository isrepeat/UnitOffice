#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Tables/PresentedTable.h"

#include <stdexcept>
#include <utility>
#include <limits>

namespace unitoffice::personaleventsbuilder::core::presentation::tables {
    static std::vector<int> st_SizeTracks(std::size_t count, const std::vector<TrackSizeRule>& rules, int& total) {
        if (count > std::numeric_limits<int>::max()) {
            throw std::out_of_range("Grid dimension exceeds the supported range");
        }
        std::vector<int> sizes(count, 1);
        for (const auto& rule : rules) {
            if (rule.index < 0 || rule.units < 1) {
                throw std::invalid_argument("Invalid track size rule");
            }
            if (static_cast<std::size_t>(rule.index) < count) {
                sizes[rule.index] = rule.units;
            }
        }
        for (int size : sizes) {
            if (size > std::numeric_limits<int>::max() - total) {
                throw std::out_of_range("Grid dimension exceeds the supported range");
            }
            total += size;
        }
        return sizes;
    }

    CandidateTable::CandidateTable(unitoffice::excel::core::Table<std::wstring> table, std::vector<std::vector<CandidateExtension_t>> rowExtensions)
        : unitoffice::excel::core::Table<std::wstring>{ std::move(table) }
        , rowExtensions{ std::move(rowExtensions) } {
        if (this->rowExtensions.size() != this->RowCount()) {
            throw std::invalid_argument("Each candidate row must have an extension list");
        }
    }

    PresentedTable::PresentedTable(
        CandidateTable table,
        const TablePresentation& tablePresentation
    )
        : table{ std::move(table) } {
        this->columnWidths = st_SizeTracks(this->table.ColumnCount(), tablePresentation.columns, this->width);

        // Нулевая визуальная строка содержит заголовок, за ним идут все строки данных.
        if (this->table.RowCount() >= std::numeric_limits<int>::max()) {
            throw std::out_of_range("No room for the table header");
        }
        this->rowHeights = st_SizeTracks(this->table.RowCount() + 1, tablePresentation.rows, this->height);
    }
}