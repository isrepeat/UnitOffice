#pragma once
#include "Person.h"

#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct Report {
        Person author;
        std::wstring incomingNumber;
        std::wstring incomingDate;
    };
}