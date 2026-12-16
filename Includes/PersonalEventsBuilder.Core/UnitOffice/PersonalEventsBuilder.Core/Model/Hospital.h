#pragma once
#include "DeclinableText.h"

#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct Hospital {
        DeclinableText name;
        std::wstring shortName;
    };
}