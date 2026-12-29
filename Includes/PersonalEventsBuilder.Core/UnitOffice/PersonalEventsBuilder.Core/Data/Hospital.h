#pragma once
#include "DeclinableText.h"

#include <string>

namespace unitoffice::personaleventsbuilder::core::data {
    struct Hospital {
        std::wstring shortName;
        DeclinableText name;

        bool operator==(const Hospital&) const = default;
    };
}