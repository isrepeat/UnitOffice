#pragma once
#include "TransferTraits.h"
#include "TransferPath.h"

#include <type_traits>
#include <utility>

namespace unitoffice::datatransfer::core {
    template<class TSource, class TTarget>
    struct TransferRule {
        TSource source;
        TTarget target;

        auto Prepare(const typename TSource::Object_t& sourceObject, typename TTarget::Object_t& targetObject) const {
            const auto& value = this->source.Read(sourceObject);
            if constexpr (requires { this->target.path.Get(targetObject); }) {
                auto& destination = this->target.path.Get(targetObject);
                using Source_t = std::remove_cvref_t<decltype(value)>;
                using Target_t = std::remove_reference_t<decltype(destination)>;
                static_assert(concepts::Transferable<Source_t, Target_t>, "No compatible TransferTraits specialization");
                return TransferTraits<Source_t, Target_t>::Prepare(value, destination);
            } else {
                return this->target.path.Prepare(value, targetObject);
            }
        }

        template<class TVisitor>
        constexpr void Visit(TVisitor& visitor) const {
            visitor(*this);
        }
    };

    template<class TFrom, class TRead, class TTo, class TWrite>
    constexpr auto operator>>(TransferPath<TFrom, TRead> source, TransferPath<TTo, TWrite> target) {
        using Rule_t = TransferRule<decltype(source), decltype(target)>;
        using Operation_t = decltype(std::declval<const Rule_t&>().Prepare(
            std::declval<const typename TFrom::Object_t&>(),
            std::declval<typename TTo::Object_t&>()
        ));
        static_assert(concepts::TransferOperation<Operation_t>);
        return Rule_t{ source, target };
    }
}