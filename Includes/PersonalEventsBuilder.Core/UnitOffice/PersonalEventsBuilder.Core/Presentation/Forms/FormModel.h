#pragma once
#include "../../Enums/Placement.h"
#include "../../Enums/RegionId.h"
#include "../Grid/GridLayoutData.h"
#include "../Grid/RegionKey.h"

#include <variant>
#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::forms {
    struct FormFieldDesc {
        std::wstring caption;
        enums::Placement placement;
        bool isReadOnly{};

        // Копии раскладки в WinRT разделяют текст одного экземпляра поля.
        std::shared_ptr<std::wstring> value = std::make_shared<std::wstring>();
    };

    struct FormButtonData {
        enums::RegionId id;
    };

    using FormRegionData_t = std::variant<FormFieldDesc, FormButtonData>;
    using FormLayout_t = grid::GridLayoutData<FormRegionData_t, grid::RegionKey>;
}