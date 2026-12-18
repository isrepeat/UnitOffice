#pragma once
#include "Entity.h"
#include "RecordDesc.h"

namespace unitoffice::personaleventsbuilder::core::data {
    template<class TRecord>
    using Record = Entity<TRecord>;
}