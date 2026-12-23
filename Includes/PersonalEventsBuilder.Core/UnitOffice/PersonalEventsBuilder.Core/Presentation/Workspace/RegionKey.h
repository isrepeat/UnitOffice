#pragma once
#include "../../Enums/RegionId.h"
#include "../../Enums/GroupId.h"

#include <cstdint>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct RegionKey {
        enums::GroupId groupId;
        enums::RegionId id;
        std::uint64_t occurrence{};

        bool operator==(const RegionKey&) const = default;
    };
}