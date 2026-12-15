#pragma once
#include "ResourceKey.h"

#include <functional>
#include <optional>
#include <chrono>
#include <string>
#include <map>

namespace unitoffice::localization::core {
    class Localization {
    public:
        using StringsDict_t = std::map<std::wstring, std::wstring, std::less<>>;

        using ProviderFn_t = std::function<std::optional<std::wstring>(std::wstring_view, std::wstring_view)>;

        Localization(std::wstring culture, ProviderFn_t provider);
        Localization(std::wstring culture, StringsDict_t strings);

        static bool st_IsValidKey(std::wstring_view key);
        const std::wstring& Culture() const;
        std::optional<std::wstring> Find(std::wstring_view key) const;
        std::optional<std::wstring> Find(std::wstring_view key, std::wstring_view variant) const;
        std::wstring Get(std::wstring_view key) const;
        bool IsEqualIgnoreCase(std::wstring_view left, std::wstring_view right) const;
        std::wstring LowerFirstLetter(std::wstring_view value) const;
        std::wstring FormatDate(std::wstring_view key, std::chrono::year_month_day date) const;

    private:
        std::wstring culture;
        ProviderFn_t provider;
    };
}