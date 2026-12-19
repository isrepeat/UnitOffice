#pragma once
#include "PathConcepts.h"
#include "Path.h"

#include <type_traits>
#include <utility>

namespace unitoffice::reflaction::core {
    template<class TObject>
    struct IdentityPath {
        using Root_t = TObject;
        using Value_t = TObject;

        template<class TSegment>
            requires concepts::PathSegment<TObject, TSegment>
        constexpr auto operator/(TSegment segment) const {
            if constexpr (std::is_member_object_pointer_v<TSegment>) {
                return Path{ segment };
            } else {
                return Path<TObject, TSegment>{ segment };
            }
        }

        template<concepts::ReadablePath TPath>
            requires std::same_as<TObject, typename TPath::Root_t>
        constexpr TPath operator/(TPath path) const {
            return path;
        }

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