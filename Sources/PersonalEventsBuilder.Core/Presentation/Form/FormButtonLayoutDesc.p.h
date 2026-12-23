#pragma once
#include "../Grid/GridPlacement.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    struct FormButtonLayoutDesc {
        enums::GroupId groupId;
        enums::RegionId regionId;
        grid::GridPlacement gridPlacement;
    };
}