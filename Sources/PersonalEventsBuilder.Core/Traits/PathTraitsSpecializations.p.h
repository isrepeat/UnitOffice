#pragma once
#include <UnitOffice/Reflaction.Core/PathTraits.h>
#include <UnitOffice/Excel.Core/Table.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"

#include <unordered_map>
#include <string>

namespace unitoffice::reflaction::core {
    using ExcelTable_t = excel::core::Table<std::wstring>;

    template<>
    struct PathTraits<std::unordered_map<personaleventsbuilder::core::enums::RegionId, std::wstring>, personaleventsbuilder::core::enums::RegionId> {
        using RegionId_t = personaleventsbuilder::core::enums::RegionId;
        using Value_t = std::wstring;

        static const Value_t& Get(const std::unordered_map<RegionId_t, Value_t>& mapRegionIdToValue, RegionId_t regionId) {
            return mapRegionIdToValue.at(regionId);
        }

        static void Set(std::unordered_map<RegionId_t, Value_t>& mapRegionIdToValue, RegionId_t regionId, const Value_t& value) {
            mapRegionIdToValue[regionId] = value;
        }
    };

    template<>
    struct PathTraits<ExcelTable_t, excel::core::Row> {
        using Value_t = ExcelTable_t::RowView_t;
        static constexpr bool isBorrowedView = true;

        static Value_t Get(const ExcelTable_t& table, excel::core::Row row) {
            return table[row];
        }
    };

    template<>
    struct PathTraits<ExcelTable_t, excel::core::Column> {
        using Value_t = ExcelTable_t::ColumnView_t;
        static constexpr bool isBorrowedView = true;

        static Value_t Get(const ExcelTable_t& table, excel::core::Column column) {
            return table[column];
        }
    };

    template<>
    struct PathTraits<ExcelTable_t::RowView_t, excel::core::Column> {
        using Value_t = std::wstring;
        static constexpr bool referencesElement = true;

        static const Value_t& Get(ExcelTable_t::RowView_t row, excel::core::Column column) {
            return row[column];
        }
    };

    template<>
    struct PathTraits<ExcelTable_t::ColumnView_t, excel::core::Row> {
        using Value_t = std::wstring;
        static constexpr bool referencesElement = true;

        static const Value_t& Get(ExcelTable_t::ColumnView_t column, excel::core::Row row) {
            return column[row];
        }
    };
}