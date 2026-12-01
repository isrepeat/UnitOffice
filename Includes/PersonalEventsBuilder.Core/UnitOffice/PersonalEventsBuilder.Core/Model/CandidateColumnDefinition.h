#pragma once
#include <optional>
#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct CandidateColumnDefinition {
        std::wstring columnId;
        std::optional<std::wstring> formFieldId;
    };
}