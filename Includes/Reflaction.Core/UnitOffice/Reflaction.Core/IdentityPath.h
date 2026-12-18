#pragma once
#include <type_traits>
#include <utility>

namespace unitoffice::reflaction::core {
    template<class TObject>
    struct IdentityPath {
        using Root_t = TObject;
        using Value_t = TObject;

        constexpr const TObject& Get(const TObject& object) const noexcept {
            return object;
        }

        const TObject& Get(const TObject&&) const = delete;

        constexpr TObject& Ref(TObject& object) const noexcept {
            return object;
        }

        template<class TValue>
            requires std::is_assignable_v<TObject&, TValue&&>
        constexpr void Set(TObject& object, TValue&& value) const noexcept(std::is_nothrow_assignable_v<TObject&, TValue&&>) {
            object = std::forward<TValue>(value);
        }
    };
}