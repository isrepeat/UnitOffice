#pragma once
#include <string>

namespace unitoffice::personaleventsbuilder::core::data {
    struct Document {
        std::wstring date;
        std::wstring type;
        std::wstring number;

        bool operator==(const Document&) const = default;
    };
}