#pragma once
#include <UnitOffice/Reflaction.Core/PathTraits.h>
#include <UnitOffice/Excel.Core/Table.h>

#include "Paths.p.h"

#include <stdexcept>
#include <string>
#include <span>

namespace unitoffice::reflaction::core {
    template<>
    struct PathTraits<excel::core::Table<std::wstring>, personaleventsbuilder::core::definitions::Row> {
        using Value_t = std::span<const std::wstring>;
        static constexpr bool isBorrowedView = true;

        static Value_t Get(const excel::core::Table<std::wstring>& table, personaleventsbuilder::core::definitions::Row row) {
            return table.RowAt(row.index);
        }
    };

    template<>
    struct PathTraits<std::span<const std::wstring>, personaleventsbuilder::core::definitions::Column> {
        using Value_t = std::wstring;
        static constexpr bool referencesElement = true;

        static const Value_t& Get(std::span<const std::wstring> row, personaleventsbuilder::core::definitions::Column column) {
            if (column.index >= row.size()) {
                throw std::out_of_range("Table column index is out of range");
            }
            return row[column.index];
        }
    };

    template<>
    struct PathTraits<excel::core::Table<std::wstring>, personaleventsbuilder::core::definitions::Cell> {
        using Value_t = std::wstring;

        static const Value_t& Get(const excel::core::Table<std::wstring>& table, personaleventsbuilder::core::definitions::Cell cell) {
            return PathTraits<std::span<const std::wstring>, personaleventsbuilder::core::definitions::Column>::Get(
                table.RowAt(cell.row),
                { cell.column }
            );
        }
    };
}