#pragma once
#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct CandidateColumn {
        int start;
        int span;
        std::wstring headerResourceKey;
    };
}