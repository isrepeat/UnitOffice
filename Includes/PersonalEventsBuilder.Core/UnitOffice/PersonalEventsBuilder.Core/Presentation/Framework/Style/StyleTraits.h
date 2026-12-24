#pragma once
#include "StyleRule.h"

namespace unitoffice::personaleventsbuilder::core::presentation::framework::style {
    // Специализация задаёт defaults и при необходимости пару rules и Key(element).
    template<class TElement>
    struct StyleTraits;
}