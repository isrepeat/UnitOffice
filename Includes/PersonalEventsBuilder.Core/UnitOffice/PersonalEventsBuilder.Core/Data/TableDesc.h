#pragma once
#include "EntityDesc.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core::data {
    template<class TRecord>
    using TableDesc = EntityDesc<std::vector<TRecord>>;
}