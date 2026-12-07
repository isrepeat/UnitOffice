#pragma once
#include "../../Enums/FormFieldId.h"
#include "../../Enums/FormGroupId.h"
#include "../Grid/GridLayoutData.h"

#include <cstdint>

namespace unitoffice::personaleventsbuilder::core::presentation::forms {
    struct FormGroupKey {
        enums::FormGroupId formGroupId = enums::FormGroupId::Primary;
        std::uint64_t occurrence = 0;

        bool operator==(const FormGroupKey&) const = default;
    };

    struct FormFieldKey {
        FormGroupKey formGroupKey;
        enums::FormFieldId formFieldId;

        bool operator==(const FormFieldKey&) const = default;
    };

    using FormLayout_t = grid::GridLayoutData<enums::FormFieldId, FormFieldKey>;
}