#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.Model.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/CandidateTable.h>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct Table : winrt::implements<Table, WinRt::ITable> {
        explicit Table(unitoffice::personaleventsbuilder::core::CandidateTable candidateTable)
            : candidateTable{ std::move(candidateTable) } {
            std::vector<WinRt::Model::TableColumn> items;
            for (const auto& column : this->candidateTable.Columns()) {
                items.push_back({column.start, column.span, winrt::hstring{column.headerResourceKey}});
            }
            this->columns = winrt::single_threaded_vector(std::move(items)).GetView();
        }

        auto Columns() const {
            return this->columns;
        }

        int RowCount() const {
            return static_cast<int>(this->candidateTable.Rows().size());
        }

        winrt::hstring GetText(uint32_t row, uint32_t column) const {
            const auto rows = this->candidateTable.Rows();
            if (row >= rows.size() || column >= rows[row].cells.size()) {
                throw winrt::hresult_out_of_bounds();
            }
            return winrt::hstring{rows[row].cells[column]};
        }

    private:
        unitoffice::personaleventsbuilder::core::CandidateTable candidateTable;
        winrt::Windows::Foundation::Collections::IVectorView<WinRt::Model::TableColumn> columns{nullptr};
    };
}