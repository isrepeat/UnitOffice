#pragma once
#include "TransferPath.h"

#include <type_traits>
#include <utility>

namespace unitoffice::datatransfer::core {
    template<class TSource, class TTarget>
    struct TransferRule {
        TSource source;
        TTarget target;

        template<class TVisitor>
        constexpr void Visit(TVisitor& visitor) const {
            visitor(*this);
        }
    };

    template<class TFrom, class TRead, class TTo, class TWrite>
    constexpr auto operator>>(TransferPath<TFrom, TRead> source, TransferPath<TTo, TWrite> target) {
        using Source_t = decltype(source.Read(std::declval<const typename TFrom::Object_t&>()));
        using Target_t = decltype(target.path.Get(std::declval<typename TTo::Object_t&>()));
        using Value_t = std::remove_cvref_t<Source_t>;
        static_assert(std::is_same_v<Target_t, Value_t&>, "Expected a writable reference of the same type");
        static_assert(std::is_copy_constructible_v<Value_t>, "Transfer requires copyable values");
        static_assert(noexcept(std::ranges::swap(std::declval<Value_t&>(), std::declval<Value_t&>())), "Transfer requires noexcept swap");
        return TransferRule<decltype(source), decltype(target)>{ source, target };
    }
}