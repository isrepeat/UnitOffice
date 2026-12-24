#pragma once
#include "Style.h"

namespace unitoffice::personaleventsbuilder::core::presentation::framework::style {
    template<class TElement>
    struct StyleRule {
        TElement element;
        Style style;
    };
}