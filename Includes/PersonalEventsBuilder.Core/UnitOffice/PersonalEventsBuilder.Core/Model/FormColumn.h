#pragma once
#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct FormColumn {
        std::wstring fieldId;
        int span = 0;
    };
}