#pragma once
#include "TransferEntityDescBase.h"
#include "TransferTraits.h"

#include <type_traits>
#include <utility>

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

            template<concepts::TransferOperand TTarget>
            constexpr auto operator>>(TTarget&& target) const {
                auto path = core::AsTransferPath(std::forward<TTarget>(target));
                return TransferRule<TSource, TOperation, decltype(path)>{
                    this->source,
                    this->operation,
                    path
                };
            }
        };
    }

    template<concepts::TransferOperand TSource, class TOperation>
        requires (!concepts::TransferOperand<TOperation&>)
    constexpr auto operator>>(TSource&& source, TOperation operation) {
        auto path = core::AsTransferPath(std::forward<TSource>(source));
        return details::PendingRule<decltype(path), TOperation>{
            path,
            std::move(operation)
        };
    }

    template<concepts::TransferOperand TSource, concepts::TransferOperand TTarget>
    constexpr auto operator>>(TSource&& source, TTarget&& target) {
        return std::forward<TSource>(source) >> replace >> std::forward<TTarget>(target);
    }
}