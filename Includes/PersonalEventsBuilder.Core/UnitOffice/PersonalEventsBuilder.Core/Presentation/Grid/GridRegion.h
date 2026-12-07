#pragma once
#include "GridPresentationParams.h"
#include "GridArea.h"

#include <optional>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    template<typename TContent, typename TKey>
    struct GridRegion {
        GridArea bounds{};
        TContent content{};
        GridPresentationParams presentation{};
        std::optional<TKey> key;
    };
}