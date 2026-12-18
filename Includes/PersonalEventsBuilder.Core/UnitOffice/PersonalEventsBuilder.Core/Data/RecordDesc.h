#pragma once
#include "EntityDesc.h"

namespace unitoffice::personaleventsbuilder::core::data {
    template<class TRecord>
    using RecordDesc = EntityDesc<TRecord>;
}