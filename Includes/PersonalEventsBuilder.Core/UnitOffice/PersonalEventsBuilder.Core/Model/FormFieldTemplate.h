#pragma once
#include <algorithm>
#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct FormFieldTemplate {
        std::wstring id;
        std::wstring field;
        int width;
        int height;

        std::wstring CaptionResourceKey() const {
            std::wstring key = L"Tr_Field_" + this->field;
            std::ranges::replace(key, L'.', L'_');
            return key;
        }
    };
}