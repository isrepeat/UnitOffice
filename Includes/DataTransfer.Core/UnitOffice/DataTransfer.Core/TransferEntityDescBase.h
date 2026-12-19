#pragma once
#include "TransferPath.h"

#include <utility>
#include <memory>

namespace unitoffice::datatransfer::core {
    template<class TDesc, class TObject>
    struct TransferEntityDescBase {
        using Object_t = TObject;

        template<class T>
            requires requires(T property) { reflaction::core::IdentityPath<TObject>{} / reflaction::core::AsPath(property); }
        constexpr auto operator/(T property) const & {
            auto path = reflaction::core::IdentityPath<TObject>{} / reflaction::core::AsPath(property);
            return TransferPath<TDesc, decltype(path)>{ std::addressof(static_cast<const TDesc&>(*this)), path };
        }

        template<class T>
        auto operator/(T) const && = delete;
    };

    template<class TDesc, class TObject>
    constexpr auto AsTransferPath(const TransferEntityDescBase<TDesc, TObject>& entity) {
        return entity / reflaction::core::IdentityPath<TObject>{};
    }

    template<class TDesc, class TObject>
    auto AsTransferPath(const TransferEntityDescBase<TDesc, TObject>&&) = delete;

    template<class TDesc, class TPath>
    constexpr auto AsTransferPath(TransferPath<TDesc, TPath> path) {
        return path;
    }

    namespace concepts {
        template<class T>
        concept TransferOperand = requires(T&& operand) {
            core::AsTransferPath(std::forward<T>(operand));
        };
    }
}