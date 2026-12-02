#pragma once
#include "FormArea.h"

#include <cstddef>
#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct PlacedField {
        std::size_t groupIndex;
        std::size_t fieldIndex;
        FormArea area;
        std::shared_ptr<std::wstring> value;
        int removableDocumentId = 0;
    };
}