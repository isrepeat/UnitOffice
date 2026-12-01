#pragma once
#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct FormFieldTemplate {
        std::wstring id;
        std::wstring field;
        int width;
        int height;
    };
}