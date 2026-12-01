#pragma once
#include <optional>
#include <cstddef>
#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct CandidateColumn {
        int start;
        int span;
        std::wstring fieldId;
        std::optional<std::size_t> sourceIndex;
    };
}