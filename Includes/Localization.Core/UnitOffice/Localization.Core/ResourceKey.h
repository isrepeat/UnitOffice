#pragma once
#include <string_view>
#include <array>

namespace unitoffice::localization::core {
    template<std::size_t TSize>
    struct ResourceKey {
        std::array<wchar_t, TSize> value{};

        consteval ResourceKey(const wchar_t (&name)[TSize]) {
            for (std::size_t index = 0; index < TSize; ++index) {
                this->value[index] = name[index];
            }
        }

        constexpr operator std::wstring_view() const {
            return { this->value.data(), TSize - 1 };
        }

        template<std::size_t TOtherSize>
        consteval auto operator/(const ResourceKey<TOtherSize>& variant) const {
            wchar_t name[TSize + TOtherSize]{};
            for (std::size_t index = 0; index < TSize - 1; ++index) {
                name[index] = this->value[index];
            }
            name[TSize - 1] = L'_';
            for (std::size_t index = 0; index < TOtherSize; ++index) {
                name[TSize + index] = variant.value[index];
            }
            return ResourceKey<TSize + TOtherSize>{ name };
        }
    };
}