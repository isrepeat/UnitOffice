#pragma once
#include "Location.h"

#include <string>

namespace unitoffice::templates::core {
    struct Placeholder {
        std::wstring path;
        Location location;
    };
}