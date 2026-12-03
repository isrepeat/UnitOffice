#pragma once
#include <winrt/Windows.Foundation.Collections.h>

#include <UnitOffice/Excel.Core/Table.h>

#include <memory>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    using NativeTable = unitoffice::excel::core::Table<std::wstring>;

    struct TableRow : winrt::implements<TableRow, WinRt::ITableRow> {
        TableRow(std::shared_ptr<const NativeTable> table, std::size_t row)
            : table{ std::move(table) }
            , row{ row } {
        }

        auto Values() const {
            const auto rowView = this->table->RowAt(this->row);
            std::vector<winrt::hstring> values(rowView.begin(), rowView.end());
            return winrt::single_threaded_vector(std::move(values)).GetView();
        }

    private:
        std::shared_ptr<const NativeTable> table;
        std::size_t row;
    };

    struct TableColumn : winrt::implements<TableColumn, WinRt::ITableColumn> {
        TableColumn(std::shared_ptr<const NativeTable> table, std::size_t column)
            : table{ std::move(table) }
            , column{ column } {
        }

        winrt::hstring Title() const {
            return winrt::hstring{this->table->ColumnAt(this->column).Metadata()};
        }

        auto Values() const {
            const auto columnView = this->table->ColumnAt(this->column);
            std::vector<winrt::hstring> values(columnView.begin(), columnView.end());
            return winrt::single_threaded_vector(std::move(values)).GetView();
        }

    private:
        std::shared_ptr<const NativeTable> table;
        std::size_t column;
    };

    struct Table : winrt::implements<Table, WinRt::ITable> {
        explicit Table(NativeTable nativeTable)
            : table{ std::make_shared<const NativeTable>(std::move(nativeTable)) } {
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
            return winrt::make<TableColumn>(this->table, column);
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
                const auto rowView = this->table->RowAt(index).subspan(column, columnCount);
                for (const auto& value : rowView) {
                    *output++ = winrt::hstring{value};
                }
            }
            return values;
        }

    private:
        std::shared_ptr<const NativeTable> table;
    };
}