#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Framework/Style/StyleResolver.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableStyle.h"

#include "../../../Traits/StyleTraitsSpecializations.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::composition {
    struct Composition {
        static constexpr table::TableStyle tableStyle{
            .header = framework::style::StyleResolver::st_Resolve(table::TableHeader{}),
            .row = framework::style::StyleResolver::st_Resolve<excel::core::Row>,
            .column = framework::style::StyleResolver::st_Resolve<table::TableColumnLayoutDesc>,
        };
    };
}