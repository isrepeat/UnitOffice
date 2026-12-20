#pragma once
#include <string>

namespace unitoffice::personaleventsbuilder::core::data {
    struct Personal {
        std::wstring fullName;
        std::wstring rank;
        std::wstring taxId;
    };
}