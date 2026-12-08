#pragma once
#include "../../Enums/RegionId.h"
#include "../../Enums/GroupId.h"

#include <cstdint>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    struct GroupKey {
        enums::GroupId id;
        std::uint64_t occurrence;

        constexpr GroupKey(enums::GroupId groupId, std::uint64_t occurrence = 0)
            : id{ groupId }
            , occurrence{ occurrence } {
        }

        bool operator==(const GroupKey&) const = default;
    };

    struct RegionKey {
        GroupKey group;
        enums::RegionId id;

        bool operator==(const RegionKey&) const = default;
    };
}