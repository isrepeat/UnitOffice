#pragma once
#include "DeclinableText.p.h"

#include <string>

namespace unitoffice::personaleventsbuilder::core::data {
    struct Hospital {
        std::wstring shortName;
        DeclinableText name;
    };
}