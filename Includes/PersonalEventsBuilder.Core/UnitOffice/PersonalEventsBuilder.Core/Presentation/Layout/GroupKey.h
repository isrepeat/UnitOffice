#pragma once
#include "../../Enums/GroupId.h"

#include <cstdint>

namespace unitoffice::personaleventsbuilder::core::presentation::layout {
    struct GroupKey {
        enums::GroupId groupId;
        std::uint64_t occurrence{};

        bool operator==(const GroupKey&) const = default;
    };
}