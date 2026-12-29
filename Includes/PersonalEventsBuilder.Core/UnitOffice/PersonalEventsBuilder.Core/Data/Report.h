#pragma once
#include "Personal.h"

#include <string>

namespace unitoffice::personaleventsbuilder::core::data {
    struct Report {
        Personal author;
        std::wstring incomingDate;
        std::wstring incomingNumber;

        bool operator==(const Report&) const = default;
    };
}