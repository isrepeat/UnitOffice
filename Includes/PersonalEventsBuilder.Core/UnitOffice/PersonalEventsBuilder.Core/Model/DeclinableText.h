#pragma once
#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct DeclinableText {
        std::wstring dative;
        std::wstring genitive;
        std::wstring locative;
        std::wstring vocative;
        std::wstring accusative;
        std::wstring nominative;
        std::wstring instrumental;

        bool operator==(const DeclinableText&) const = default;
    };
}