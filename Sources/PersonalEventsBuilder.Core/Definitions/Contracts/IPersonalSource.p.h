#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include <string>

namespace unitoffice::personaleventsbuilder::core::definitions::contracts {
    struct IPersonalSource {
        using Table_t = excel::core::Table<std::wstring>;
        using Value_t = Table_t::RowView_t;
    };
}