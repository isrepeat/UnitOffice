#pragma once
#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct Document {
        std::wstring type;
        std::wstring number;
        std::wstring date;
    };
}