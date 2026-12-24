#pragma once
#include "../../Enums/RegionId.h"

#include "GroupKey.h"

namespace unitoffice::personaleventsbuilder::core::presentation::layout {
    struct RegionKey {
        GroupKey groupKey;
        enums::RegionId regionId;

        bool operator==(const RegionKey&) const = default;
    };
}