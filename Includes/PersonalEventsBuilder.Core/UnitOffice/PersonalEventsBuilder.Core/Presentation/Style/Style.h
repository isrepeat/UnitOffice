#pragma once
#include <optional>

namespace unitoffice::personaleventsbuilder::core::presentation::style {
    struct Style {
        std::optional<int> width;
        std::optional<int> height;
    };
}