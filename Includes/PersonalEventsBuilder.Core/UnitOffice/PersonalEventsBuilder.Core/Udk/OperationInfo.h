#pragma once
#include <cstdint>
#include <string>

namespace unitoffice::personaleventsbuilder::core::udk {
    struct OperationInfo {
        std::uint64_t id{};
        std::int32_t operationTypeId{};
        std::wstring detail;
        bool cancellable{};
        bool cancellationRequested{};
        double progress = -1;
    };
}