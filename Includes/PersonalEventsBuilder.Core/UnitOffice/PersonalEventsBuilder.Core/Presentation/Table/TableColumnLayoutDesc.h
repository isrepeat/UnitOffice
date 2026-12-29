#pragma once
#include "../../Framework/Grid/Elements/GridElement.h"

#include <string_view>
#include <cstddef>

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    template<typename TValue = std::nullptr_t>
    struct TableColumnLayoutDesc : framework::grid::elements::GridElement<TableColumnLayoutDesc<TValue>> {
        std::wstring_view name{};
        TValue value{};
        const wchar_t* caption{};
    };
}