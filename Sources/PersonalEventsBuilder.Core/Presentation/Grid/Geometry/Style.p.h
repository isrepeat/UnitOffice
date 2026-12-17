#pragma once
#include <optional>

namespace unitoffice::personaleventsbuilder::core::presentation::grid::geometry {
    struct Style {
        std::optional<int> width;
        std::optional<int> height;
    };
}