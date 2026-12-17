#pragma once
#include "../../Enums/Placement.h"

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
}