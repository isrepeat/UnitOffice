#include "UnitOffice/Localization.Core/Localization.h"

#include <Windows.h>

#include <stdexcept>
#include <utility>
#include <memory>

namespace unitoffice::localization::core {
    Localization::Localization(std::wstring culture, StringsDict_t strings)
        : Localization{ std::move(culture), [strings = std::make_shared<const StringsDict_t>(std::move(strings))](
            std::wstring_view, std::wstring_view key
        ) -> std::optional<std::wstring> {
            const auto found = strings->find(key);
            return found == strings->end() ? std::nullopt : std::optional{ found->second };
        } } {
    }

    Localization::Localization(std::wstring culture, ProviderFn_t provider)
        : culture{ std::move(culture) }, provider{ std::move(provider) } {
        if (!this->provider) {
            throw std::invalid_argument("Missing resource provider");
        }
        if (this->culture.empty() || !::IsValidLocaleName(this->culture.c_str())) {
            throw std::invalid_argument("Invalid culture");
        }
    }

    const std::wstring& Localization::Culture() const {
        return this->culture;
    }

    bool Localization::st_IsValidKey(std::wstring_view key) {
        while (!key.empty()) {
            const auto separator = key.find(L':');
            if (separator == key.npos) {
                return true;
            }
            if (!separator || !key.substr(separator).starts_with(L"::")) {
                return false;
            }
            key.remove_prefix(separator + 2);
        }
        return false;
    }

    std::optional<std::wstring> Localization::Find(std::wstring_view key) const {
        if (!Localization::st_IsValidKey(key)) {
            return std::nullopt;
        }
        if (key.find(L':') == key.npos) {
            return this->provider(this->culture, key);
        }

        // Каждый непустой сегмент после :: добавляет один суффикс ключа PRI.
        std::wstring name{ key };
        for (auto pos = name.find(L"::"); pos != name.npos; pos = name.find(L"::", pos + 1)) {
            name.replace(pos, 2, L"_");
        }
        return this->provider(this->culture, name);
    }

    std::optional<std::wstring> Localization::Find(std::wstring_view key, std::wstring_view variant) const {
        return this->Find(std::wstring{ key }.append(L"_").append(variant));
    }

    std::wstring Localization::Get(std::wstring_view key) const {
        const auto value = this->Find(key);
        if (!value) {
            throw std::out_of_range("Unknown resource key");
        }
        return *value;
    }

    bool Localization::IsEqualIgnoreCase(std::wstring_view left, std::wstring_view right) const {
        if (left.empty() || right.empty()) {
            return left.empty() && right.empty();
        }
        const auto result = ::CompareStringEx(
            this->culture.c_str(),
            NORM_IGNORECASE,
            left.data(),
            static_cast<int>(left.size()),
            right.data(),
            static_cast<int>(right.size()),
            nullptr,
            nullptr,
            0
        );
        if (!result) {
            throw std::runtime_error("Cannot compare localized text");
        }
        return result == CSTR_EQUAL;
    }

    std::wstring Localization::LowerFirstLetter(std::wstring_view value) const {
        if (value.empty()) {
            return {};
        }
        const int length = value.size() > 1 && IS_SURROGATE_PAIR(value[0], value[1]) ? 2 : 1;
        const auto mapFn = [&](wchar_t* buffer, int size) {
            return ::LCMapStringEx(
                this->culture.c_str(),
                LCMAP_LOWERCASE | LCMAP_LINGUISTIC_CASING,
                value.data(),
                length,
                buffer,
                size,
                nullptr,
                nullptr,
                0
            );
        };
        const int size = mapFn(nullptr, 0);
        std::wstring result(size, L'\0');
        if (!size || !mapFn(result.data(), size)) {
            throw std::runtime_error("Cannot change localized text case");
        }
        result.append(value.substr(length));
        return result;
    }

    std::wstring Localization::FormatDate(std::wstring_view key, std::chrono::year_month_day date) const {
        if (!date.ok() || static_cast<int>(date.year()) < 1601 || static_cast<int>(date.year()) > 9999) {
            throw std::invalid_argument("Invalid calendar date");
        }
        SYSTEMTIME time{};
        time.wYear = static_cast<WORD>(static_cast<int>(date.year()));
        time.wMonth = static_cast<WORD>(static_cast<unsigned>(date.month()));
        time.wDay = static_cast<WORD>(static_cast<unsigned>(date.day()));
        const auto& pattern = this->Get(key);
        const auto formatFn = [&](wchar_t* buffer, int size) {
            return ::GetDateFormatEx(this->culture.c_str(), 0, &time, pattern.c_str(), buffer, size, nullptr);
        };
        const int size = formatFn(nullptr, 0);
        std::wstring result(size, L'\0');
        if (!size || !formatFn(result.data(), size)) {
            throw std::runtime_error("Cannot format localized date");
        }
        result.pop_back();
        return result;
    }
}