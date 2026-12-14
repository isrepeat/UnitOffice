#pragma once
#include <string>

namespace unitoffice::excel::core {
    struct TableSource {
        std::wstring id;
        std::wstring path;
        std::wstring sql;
    };
}