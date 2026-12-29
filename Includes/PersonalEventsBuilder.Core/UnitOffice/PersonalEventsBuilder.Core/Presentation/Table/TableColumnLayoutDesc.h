#pragma once
#include <UnitOffice/Excel.Core/Column.h>

#include "../../Framework/Grid/Elements/GridElement.h"

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    struct TableColumnLayoutDesc : framework::grid::elements::GridElement<TableColumnLayoutDesc> {
        const wchar_t* caption{};
        excel::core::Column source;
    };

    // Тип ключа нужен только во время связывания композиции.
    template<typename TKey, auto KeyNameFn>
    struct KeyedColumn : framework::grid::elements::GridElement<KeyedColumn<TKey, KeyNameFn>> {
        TKey key;
        const wchar_t* caption{};

        constexpr operator TableColumnLayoutDesc() const {
            return {
                .caption = this->caption,
                .source = { .name = KeyNameFn(this->key) },
            };
        }
    };
}