#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"

#include "GridGroupItem.p.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    template<typename TData>
    struct GridGroup {
        using Item = GridGroupItem<TData>;

        enums::GroupId id;
        std::vector<Item> items;
    };
}