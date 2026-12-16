#pragma once
#include "Personnel.p.h"
#include "Hospitals.p.h"

#include <tuple>

namespace unitoffice::personaleventsbuilder::core::definitions {
    inline constexpr auto sources = std::tie(personnel::source, hospitals::source);
}