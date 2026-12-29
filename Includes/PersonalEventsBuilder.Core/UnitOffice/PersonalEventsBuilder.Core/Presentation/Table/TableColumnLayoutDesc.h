#pragma once
#include "../../Framework/Grid/Elements/GridItem.h"

#include <string_view>
#include <cstddef>

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    template<typename TValue = std::nullptr_t>
    struct TableColumnLayoutDesc {
        using GridItemTag_crtp_t = framework::grid::elements::GridItemTag;

        std::wstring_view name{};
        const wchar_t* caption{};
        TValue value{};
    };
}