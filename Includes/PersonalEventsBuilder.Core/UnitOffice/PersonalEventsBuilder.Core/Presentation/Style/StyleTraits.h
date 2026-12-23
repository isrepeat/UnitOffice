#pragma once
#include "StyleRule.h"

namespace unitoffice::personaleventsbuilder::core::presentation::style {
    // Специализация задаёт defaults и при необходимости пару rules и Key(element).
    template<class TElement>
    struct StyleTraits;
}