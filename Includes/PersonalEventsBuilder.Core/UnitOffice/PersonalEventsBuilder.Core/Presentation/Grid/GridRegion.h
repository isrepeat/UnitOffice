#pragma once
#include "GridPresentationParams.h"
#include "GridArea.h"

#include <optional>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    template<typename TData, typename TKey>
    struct GridRegion {
        GridArea bounds{};
        TData data{};
        GridPresentationParams presentation{};
        std::optional<TKey> key;
    };
}