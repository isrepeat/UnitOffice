#pragma once
#include <UnitOffice/Excel.Core/Export.g.h>

#include "Table.h"

namespace unitoffice::excel::core {
    class Workbook {
    public:
        //
        // Api
        //
        static UNIVERSALDEVKIT_EXCEL_CORE_API Table<std::wstring> st_Query(
            const std::wstring& path,
            const std::wstring& sql,
            std::span<const std::wstring> parameters = {}
        );
    };
}