#pragma once
#include "Personal.p.h"

#include <string>

namespace unitoffice::personaleventsbuilder::core::data {
    struct Report {
        Personal author;
        std::wstring incomingDate;
        std::wstring incomingNumber;
    };
}