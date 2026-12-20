#pragma once
#include <UnitOffice/Xml.Core/Schema.h>

#include "Configuration.p.h"

namespace unitoffice::personaleventsbuilder::core::configuration {
    struct ConfigurationSchema {
        static constexpr auto column = reflaction::core::object<ColumnConfig>(
            xml::core::attribute(L"alias", &ColumnConfig::alias),
            xml::core::attribute(L"name", &ColumnConfig::name)
        );

        static constexpr auto sheet = reflaction::core::object<SheetConfig>(
            xml::core::attribute(L"id", &SheetConfig::id),
            xml::core::attribute(L"name", &SheetConfig::name),
            xml::core::collection(L"Column", &SheetConfig::columns, column)
        );

        static constexpr auto workbook = reflaction::core::object<WorkbookConfig>(
            xml::core::attribute(L"id", &WorkbookConfig::id),
            xml::core::attribute(L"path", &WorkbookConfig::path),
            xml::core::collection(L"Sheet", &WorkbookConfig::sheets, sheet)
        );

        static constexpr auto excel = reflaction::core::object<ExcelConfig>(
            xml::core::collection(L"Workbook", &ExcelConfig::workbooks, workbook)
        );

        static constexpr auto root = reflaction::core::object<Configuration>(
            xml::core::element(L"Excel", &Configuration::excel, excel)
        );
    };
}