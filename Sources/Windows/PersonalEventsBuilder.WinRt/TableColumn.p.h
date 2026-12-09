#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include "NativeTable.p.h"

#include <utility>
#include <memory>
#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct TableColumn : winrt::implements<TableColumn, WinRt::ITableColumn> {
        TableColumn(std::shared_ptr<const NativeTable_t> table, std::size_t column)
            : table{ std::move(table) }
            , column{ column } {
        }

        winrt::hstring TitleResourceKey() const {
            return winrt::hstring{this->table->ColumnAt(this->column).Metadata()};
        }

        auto Values() const {
            const auto columnView = this->table->ColumnAt(this->column);
            std::vector<winrt::hstring> values(columnView.begin(), columnView.end());
            return winrt::single_threaded_vector(std::move(values)).GetView();
        }

    private:
        std::shared_ptr<const NativeTable_t> table;
        std::size_t column;
    };
}