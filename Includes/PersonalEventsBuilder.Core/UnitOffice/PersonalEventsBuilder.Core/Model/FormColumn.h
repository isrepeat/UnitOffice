#pragma once
#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct FormColumn {
        std::wstring fieldId;
        std::wstring captionResourceKey;
        int span = 0;
    };
}