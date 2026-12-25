#pragma once
#include "GridItemsData.h"

namespace unitoffice::personaleventsbuilder::core::framework::grid::composition::items {
    struct GridItemsSource {
        std::size_t id;

        constexpr GridItemsData Count(std::size_t count) const {
            return { this->id, count };
        }

        constexpr GridItemsData Keys(std::span<const std::wstring_view> keys) const {
            return { this->id, keys.size(), keys };
        }
    };
}