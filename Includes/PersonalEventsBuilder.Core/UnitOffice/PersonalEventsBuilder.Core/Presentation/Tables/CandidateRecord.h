#pragma once
#include "../../Enums/FormFieldId.h"
#include "../../Enums/FormGroupId.h"

#include <string>
#include <vector>
#include <map>

namespace unitoffice::personaleventsbuilder::core::presentation::tables {
    using CandidateValues_t = std::map<enums::FormFieldId, std::wstring>;

    struct CandidateExtension {
        enums::FormGroupId group;
        std::size_t occurrence;
        CandidateValues_t values;
    };

    struct CandidateRecord {
        CandidateValues_t values;
        std::vector<CandidateExtension> extensions;
    };
}