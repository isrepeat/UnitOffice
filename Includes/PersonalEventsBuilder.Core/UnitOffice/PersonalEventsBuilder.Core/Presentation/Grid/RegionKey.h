#pragma once
#include "../../Enums/RegionId.h"

#include "GroupKey.h"

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    struct RegionKey {
        GroupKey group;
        enums::RegionId id;

        bool operator==(const RegionKey&) const = default;
    };
}