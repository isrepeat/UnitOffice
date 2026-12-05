#pragma once
#include "TrackSizeRule.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core {
    struct TablePresentation {
        std::vector<TrackSizeRule> columns;
        std::vector<TrackSizeRule> rows;
    };
}