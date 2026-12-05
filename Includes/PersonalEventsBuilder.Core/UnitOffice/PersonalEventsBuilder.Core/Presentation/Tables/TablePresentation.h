#pragma once
#include "TrackSizeRule.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::tables {
    struct TablePresentation {
        std::vector<TrackSizeRule> columns;
        std::vector<TrackSizeRule> rows;
    };
}