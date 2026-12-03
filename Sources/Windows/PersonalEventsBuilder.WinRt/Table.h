#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.Model.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Model/EventColumnMetadata.h>
#include <UnitOffice/PersonalEventsBuilder.Core/Model/FormColumn.h>
#include <UnitOffice/Excel.Core/Table.h>

#include <map>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct Table : winrt::implements<Table, WinRt::ITable> {
        Table(
            unitoffice::excel::core::Table<unitoffice::personaleventsbuilder::core::model::EventColumnMetadata> eventTable,
            const std::map<int, unitoffice::personaleventsbuilder::core::model::FormColumn>& formColumns
        )
            : eventTable{ std::move(eventTable) } {
            std::vector<WinRt::Model::TableColumn> items;
            for (const auto& [start, formColumn] : formColumns) {
                const auto& metadata = this->eventTable.ColumnAt(items.size()).Metadata();
                items.push_back({ start, formColumn.span, winrt::hstring{ metadata.captionResourceKey } });
            }
            this->columns = winrt::single_threaded_vector(std::move(items)).GetView();
        }

        auto Columns() const {
            return this->columns;
        }

        int RowCount() const {
            return static_cast<int>(this->eventTable.RowCount());
        }

        winrt::hstring GetText(uint32_t row, uint32_t column) const {
            if (row >= this->eventTable.RowCount() || column >= this->eventTable.ColumnCount()) {
                throw winrt::hresult_out_of_bounds();
            }
            return winrt::hstring{ this->eventTable.RowAt(row)[column] };
        }

    private:
        unitoffice::excel::core::Table<unitoffice::personaleventsbuilder::core::model::EventColumnMetadata> eventTable;
        winrt::Windows::Foundation::Collections::IVectorView<WinRt::Model::TableColumn> columns{nullptr};
    };
}