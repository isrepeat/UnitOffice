#pragma once
#include "../../Framework/Grid/Geometry/GridArea.h"
#include "../../Enums/Placement.h"

#include "RegionKey.h"

#include <optional>
#include <cstddef>
#include <utility>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::layout {
    struct RegionCreationContext {
        GroupKey groupKey;
        enums::Placement placement;
        std::span<const std::pair<RegionKey, framework::grid::geometry::GridArea>> areas;

        std::optional<framework::grid::geometry::GridArea> operator()(enums::GroupId groupId, const auto& element, std::size_t occurrence) const {
            const RegionKey key{ { groupId, occurrence }, element.regionId };
            for (const auto& [candidate, area] : this->areas) {
                if (candidate == key) {
                    return area;
                }
            }
            return std::nullopt;
        }
    };
}