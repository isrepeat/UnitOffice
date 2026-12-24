#pragma once
#include "../../Enums/RegionId.h"

#include "GroupKey.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct RegionKey {
        GroupKey groupKey;
        enums::RegionId regionId;

        bool operator==(const RegionKey&) const = default;
    };
}