#pragma once
#include "DeclinableText.h"

#include <string>

namespace unitoffice::personaleventsbuilder::core::data {
    struct Personal {
        std::wstring taxId;
        std::wstring positionCode;
        DeclinableText rank;
        DeclinableText fullName;
        DeclinableText positionTitle;

        bool operator==(const Personal&) const = default;
    };
}