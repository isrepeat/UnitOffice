#pragma once
#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct EventColumnMetadata {
        std::wstring fieldId;
        std::wstring captionResourceKey;
    };
}