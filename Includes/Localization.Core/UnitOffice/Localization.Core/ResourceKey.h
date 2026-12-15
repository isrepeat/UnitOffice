#pragma once
#include <string_view>
#include <array>

namespace unitoffice::localization::core {
    template<std::size_t Size>
    struct ResourceKey {
        std::array<wchar_t, Size> value{};

        consteval ResourceKey(const wchar_t (&name)[Size]) {
            for (std::size_t index = 0; index < Size; ++index) {
                this->value[index] = name[index];
            }
        }

        constexpr operator std::wstring_view() const {
            return { this->value.data(), Size - 1 };
        }

        template<std::size_t Other>
        consteval auto operator/(const ResourceKey<Other>& variant) const {
            wchar_t name[Size + Other]{};
            for (std::size_t index = 0; index < Size - 1; ++index) {
                name[index] = this->value[index];
            }
            name[Size - 1] = L'_';
            for (std::size_t index = 0; index < Other; ++index) {
                name[Size + index] = variant.value[index];
            }
            return ResourceKey<Size + Other>{ name };
        }
    };
}