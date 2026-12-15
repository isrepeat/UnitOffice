#pragma once
#include <UnitOffice/Localization.Core/Localization.h>

namespace tests {
    inline std::optional<std::wstring> LookupResource(std::wstring_view culture, std::wstring_view key) {
        using StringsDict_t = unitoffice::localization::core::Localization::StringsDict_t;
        static const StringsDict_t ukrainian{
            { L"Tr_Self", L"сам" },
            { L"Tr_TestTitle", L"Назва" },
            { L"Tr_TestBook_Genitive", L"книги" },
            { L"Tr_TestBook_Genitive_Plural", L"книг" },
            { L"Tr_Date_Official", L"dd MMMM yyyy 'року'" }
        };
        static const StringsDict_t russian{
            { L"Tr_TestTitle", L"Название" },
            { L"Tr_TestBook_Genitive_Plural", L"книг" },
            { L"Tr_Date_Official", L"dd MMMM yyyy 'года'" }
        };
        if (culture != L"uk-UA" && culture != L"ru-RU") {
            return std::nullopt;
        }
        const auto& strings = culture == L"uk-UA" ? ukrainian : russian;
        const auto found = strings.find(key);
        return found == strings.end() ? std::nullopt : std::optional{ found->second };
    }
}