#pragma once
#include "DeclinableText.h"

#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct Person {
        DeclinableText rank;
        DeclinableText fullName;
        std::wstring taxId;
        std::wstring positionCode;
        DeclinableText positionTitle;
    };
}