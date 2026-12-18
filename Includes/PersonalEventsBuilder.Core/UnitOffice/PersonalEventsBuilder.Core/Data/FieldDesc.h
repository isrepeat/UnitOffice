#pragma once
#include "EntityDesc.h"

namespace unitoffice::personaleventsbuilder::core::data {
    template<class TValue>
    using FieldDesc = EntityDesc<TValue>;
}