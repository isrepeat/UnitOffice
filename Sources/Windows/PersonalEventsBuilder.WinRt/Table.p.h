#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include "TableColumn.p.h"
#include "NativeTable.p.h"
#include "TableRow.p.h"

#include <utility>
#include <memory>
#include <vector>
#include <span>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct Table : winrt::implements<Table, WinRt::ITable> {
        Table(std::shared_ptr<const NativeTable_t> table, std::vector<std::wstring> captions)
            : table{ std::move(table) }
            , captions{ std::move(captions) } {
        }

        int32_t RowCount() const {
            return static_cast<int32_t>(this->table->RowCount());
        }

        int32_t ColumnCount() const {
            return static_cast<int32_t>(this->table->ColumnCount());
        }

        WinRt::ITableRow GetRow(int32_t row) const {
            if (row < 0 || row >= this->RowCount()) {
                throw winrt::hresult_out_of_bounds();
            }
            return winrt::make<TableRow>(this->table, row);
        }

        WinRt::ITableColumn GetColumn(int32_t column) const {
            if (column < 0 || column >= this->ColumnCount()) {
                throw winrt::hresult_out_of_bounds();
            }
            return winrt::make<TableColumn>(this->table, column, this->captions.at(column));
        }

        winrt::com_array<winrt::hstring> ReadRange(int32_t row, int32_t column, int32_t rowCount, int32_t columnCount) const {
            if (row < 0 || column < 0 || rowCount < 0 || columnCount < 0 ||
                row > this->RowCount() || column > this->ColumnCount() ||
                rowCount > this->RowCount() - row || columnCount > this->ColumnCount() - column) {
                throw winrt::hresult_out_of_bounds();
            }
            if (rowCount == 0 || columnCount == 0) {
                return {};
            }
            if (static_cast<uint64_t>(rowCount) * columnCount > UINT32_MAX) {
                throw winrt::hresult_invalid_argument();
            }
            winrt::com_array<winrt::hstring> values(static_cast<uint32_t>(rowCount) * columnCount);
            auto output = values.begin();
            for (int32_t index = row; index < row + rowCount; ++index) {
                const std::span<const std::wstring> rowValues = this->table->RowAt(index);
                const auto rowView = rowValues.subspan(column, columnCount);
                for (const auto& value : rowView) {
                    *output++ = winrt::hstring{value};
                }
            }
            return values;
        }

    private:
        std::shared_ptr<const NativeTable_t> table;
        std::vector<std::wstring> captions;
    };
}