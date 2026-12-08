#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../../CandidateRecord.h"

#include "TablePresentation.h"

#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::tables {
    struct CandidateTable : unitoffice::excel::core::Table<std::wstring> {
        CandidateTable(unitoffice::excel::core::Table<std::wstring> table, std::vector<std::vector<CandidateExtension_t>> rowExtensions);

        std::vector<std::vector<CandidateExtension_t>> rowExtensions;
    };

    struct PresentedTable {
        PresentedTable(
            CandidateTable table,
            const TablePresentation& tablePresentation
        );

        CandidateTable table;
        std::vector<int> columnWidths;
        std::vector<int> rowHeights;
        int width = 0;
        int height = 0;
    };
}