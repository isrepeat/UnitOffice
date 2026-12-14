#pragma once
#include <Windows.h>

namespace unitoffice::excel::core::oledb {
    struct Parameter {
        BSTR value{};

        Parameter() = default;
        Parameter(const Parameter&) = delete;
        Parameter& operator=(const Parameter&) = delete;

        ~Parameter() {
            ::SysFreeString(this->value);
        }
    };
}