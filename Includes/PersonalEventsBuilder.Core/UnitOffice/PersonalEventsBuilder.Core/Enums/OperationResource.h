#pragma once
#include "OperationResourceMembers.h"

namespace unitoffice::personaleventsbuilder::core::enums {
    enum class OperationResource {
        UNITOFFICE_OPERATION_RESOURCE_MEMBERS
    };

    constexpr OperationResource operator|(OperationResource left, OperationResource right) noexcept {
        return static_cast<OperationResource>(static_cast<int>(left) | static_cast<int>(right));
    }
}