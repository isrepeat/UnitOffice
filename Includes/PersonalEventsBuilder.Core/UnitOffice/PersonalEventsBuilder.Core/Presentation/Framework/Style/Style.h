#pragma once
#include <optional>

namespace unitoffice::personaleventsbuilder::core::presentation::framework::style {
    struct Style {
        std::optional<int> width;
        std::optional<int> height;
    };
}