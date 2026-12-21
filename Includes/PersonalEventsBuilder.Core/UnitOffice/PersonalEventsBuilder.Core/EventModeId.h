#pragma once
#include <string>

namespace unitoffice::personaleventsbuilder::core {
    struct EventModeId {
        std::wstring value;

        bool operator==(const EventModeId&) const = default;

        bool operator<(const EventModeId& eventModeId) const noexcept {
            return this->value < eventModeId.value;
        }
    };
}