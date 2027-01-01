#pragma once
#include "IPersonalSource.p.h"
#include "IPersonal.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"

#include <memory>
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::definitions::contracts {
    struct ISearchRequest {
        struct Value_t {
            enums::RegionId field;
            std::wstring text;
        };
    };

    struct IPersonnelTable {
        using Value_t = std::shared_ptr<const IPersonalSource::Table_t>;
    };

    struct ICandidates {
        using Value_t = std::vector<IPersonal::Value_t>;
    };
}