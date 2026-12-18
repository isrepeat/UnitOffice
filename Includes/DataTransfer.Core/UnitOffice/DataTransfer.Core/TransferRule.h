#pragma once
#include "TransferTraits.h"
#include "TransferPath.h"

#include <type_traits>

namespace unitoffice::datatransfer::core {
    template<class TSource, class TOperation, class TTarget>
    struct TransferRule {
        TSource source;
        TOperation operation;
        TTarget target;

        using Source_t = std::remove_cv_t<typename decltype(source.path)::Value_t>;
        using Accessor_t = reflaction::core::Accessor<typename TTarget::Object_t, decltype(target.path)>;
        static_assert(concepts::Executable<Source_t, TOperation, Accessor_t>, "Operation is incompatible with the source or target path");

        void Execute(const typename TSource::Object_t& sourceObject, typename TTarget::Object_t& targetObject) const {
            Accessor_t destination = reflaction::core::Bind(targetObject, this->target.path);
            TransferTraits<Source_t, TOperation, typename Accessor_t::Value_t>::Execute(
                this->source.Read(sourceObject),
                this->operation,
                destination
            );
        }

        template<class TVisitor>
        constexpr void Visit(TVisitor& visitor) const {
            visitor(*this);
        }
    };

    namespace details {
        template<class TSource, class TOperation>
        struct PendingRule {
            TSource source;
            TOperation operation;

            template<class TTo, class TWrite>
            constexpr TransferRule<TSource, TOperation, TransferPath<TTo, TWrite>> operator>>(TransferPath<TTo, TWrite> target) const {
                return { this->source, this->operation, target };
            }
        };
    }

    template<class TFrom, class TRead, class TOperation>
    constexpr details::PendingRule<TransferPath<TFrom, TRead>, TOperation> operator>>(TransferPath<TFrom, TRead> source, TOperation operation) {
        return { source, operation };
    }

    template<class TFrom, class TRead, class TTo, class TWrite>
    constexpr auto operator>>(TransferPath<TFrom, TRead> source, TransferPath<TTo, TWrite> target) {
        return source >> replace >> target;
    }
}