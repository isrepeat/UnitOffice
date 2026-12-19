#pragma once
#include <UnitOffice/Reflaction.Core/PathTraits.h>
#include <UnitOffice/Excel.Core/Table.h>

#include "Paths.p.h"

#include <string>

namespace unitoffice::reflaction::core {
    using ExcelRow_t = excel::core::Table<std::wstring>::RowView_t;

    template<>
    struct PathTraits<excel::core::Table<std::wstring>, personaleventsbuilder::core::definitions::Row> {
        using Value_t = ExcelRow_t;
        static constexpr bool isBorrowedView = true;

        static Value_t Get(const excel::core::Table<std::wstring>& table, personaleventsbuilder::core::definitions::Row row) {
            return table.RowAt(row.index);
        }
    };

    template<>
    struct PathTraits<ExcelRow_t, personaleventsbuilder::core::definitions::Column> {
        using Value_t = std::wstring;
        static constexpr bool referencesElement = true;

        static const Value_t& Get(ExcelRow_t row, personaleventsbuilder::core::definitions::Column column) {
            return row[column.index];
        }
    };

    template<>
    struct PathTraits<ExcelRow_t, excel::core::Column> {
        using Value_t = std::wstring;
        static constexpr bool referencesElement = true;

        static const Value_t& Get(ExcelRow_t row, excel::core::Column column) {
            return row[column];
        }
    };

    template<>
    struct PathTraits<excel::core::Table<std::wstring>, personaleventsbuilder::core::definitions::Cell> {
        using Value_t = std::wstring;

        static const Value_t& Get(const excel::core::Table<std::wstring>& table, personaleventsbuilder::core::definitions::Cell cell) {
            return PathTraits<ExcelRow_t, personaleventsbuilder::core::definitions::Column>::Get(
                table.RowAt(cell.row),
                { cell.column }
            );
        }
    };
}