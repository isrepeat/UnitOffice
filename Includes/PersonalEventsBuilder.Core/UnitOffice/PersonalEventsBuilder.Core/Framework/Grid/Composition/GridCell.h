#pragma once
#include "../Elements/GridPresentationParams.h"

namespace unitoffice::personaleventsbuilder::core::framework::grid::composition {
    template<typename TContent>
    struct GridCell {
        const void* column;
        const void* row;
        TContent content;
        elements::GridPresentationParams presentation{};
    };
}