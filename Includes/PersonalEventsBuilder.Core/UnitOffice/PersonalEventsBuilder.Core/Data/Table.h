#pragma once
#include "Entity.h"
#include "TableDesc.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core::data {
    template<class TRecord>
    using Table = Entity<std::vector<TRecord>>;
}