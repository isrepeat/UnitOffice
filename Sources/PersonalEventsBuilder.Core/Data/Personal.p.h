#pragma once
#include "DeclinableText.p.h"

#include <string>

namespace unitoffice::personaleventsbuilder::core::data {
    struct Personal {
        std::wstring taxId;
        std::wstring positionCode;
        DeclinableText rank;
        DeclinableText fullName;
        DeclinableText positionTitle;
    };
}