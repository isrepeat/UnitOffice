#pragma once

namespace unitoffice::personaleventsbuilder::core::framework::grid::composition {
    template<typename TContent>
    struct GridCell {
        const void* column;
        const void* row;
        TContent content;
    };
}