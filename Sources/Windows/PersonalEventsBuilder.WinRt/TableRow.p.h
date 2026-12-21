#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include "NativeTable.p.h"

#include <utility>
#include <memory>
#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct TableRow : winrt::implements<TableRow, WinRt::ITableRow> {
        TableRow(std::shared_ptr<const NativeTable_t> table, std::size_t row)
            : table{ std::move(table) }
            , row{ row } {
        }

        //
        // ITableRow
        //
        auto Values() const {
            const auto rowView = this->table->RowAt(this->row);
            std::vector<winrt::hstring> values(rowView.begin(), rowView.end());
            return winrt::single_threaded_vector(std::move(values)).GetView();
        }

    private:
        std::shared_ptr<const NativeTable_t> table;
        std::size_t row;
    };
}