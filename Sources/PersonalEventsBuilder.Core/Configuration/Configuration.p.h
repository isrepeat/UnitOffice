#pragma once
#include <UnitOffice/Excel.Core/TableSource.h>
#include <UnitOffice/Excel.Core/Query.h>

#include <string_view>
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::configuration {
    struct ColumnConfig {
        std::wstring alias;
        std::wstring name;
    };

    struct SheetConfig {
        std::wstring id;
        std::wstring name;
        std::vector<ColumnConfig> columns;
    };

    struct WorkbookConfig {
        std::wstring id;
        std::wstring path;
        std::vector<SheetConfig> sheets;

        const SheetConfig& GetSheet(std::wstring_view id) const &;
        const SheetConfig& GetSheet(std::wstring_view id) const && = delete;

        template<class... TArguments>
        excel::core::TableSource MakeSource(std::wstring_view sheetId, const excel::core::Query<TArguments...>& query) const {
            const auto& sheetConfig = this->GetSheet(sheetId);
            excel::core::ColumnNames_t names;
            for (const auto& columnConfig : sheetConfig.columns) {
                names.emplace(columnConfig.alias, columnConfig.name);
            }
            return {
                sheetConfig.id,
                this->path,
                query.BuildSql(names, excel::core::Sheet{ sheetConfig.name }),
            };
        }
    };

    struct ExcelConfig {
        std::vector<WorkbookConfig> workbooks;
    };

    struct Configuration {
        ExcelConfig excel;

        static Configuration Parse(std::string_view xml);
        static Configuration LoadDefault();

        const WorkbookConfig& GetWorkbook(std::wstring_view id) const &;
        const WorkbookConfig& GetWorkbook(std::wstring_view id) const && = delete;
    };
}