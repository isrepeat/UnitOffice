#pragma once
#include "Entity.h"
#include "FieldDesc.h"

namespace unitoffice::personaleventsbuilder::core::data {
    template<class TValue>
    using Field = Entity<TValue>;
}