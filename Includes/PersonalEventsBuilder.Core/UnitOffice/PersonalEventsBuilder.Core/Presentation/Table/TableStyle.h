#pragma once
#include <UnitOffice/Excel.Core/Row.h>

#include "../Framework/Style/Style.h"

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    struct TableColumnLayoutDesc;
    struct TableHeader {};

    struct TableStyle {
        framework::style::Style header;
        framework::style::Style (*row)(const excel::core::Row&);
        framework::style::Style (*column)(const TableColumnLayoutDesc&);
    };
}