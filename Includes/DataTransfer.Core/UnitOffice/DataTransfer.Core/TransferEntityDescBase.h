#pragma once
#include "TransferPath.h"

#include <memory>

namespace unitoffice::datatransfer::core {
    template<class TDesc, class TObject>
    struct TransferEntityDescBase {
        using Object_t = TObject;

        template<class T>
        constexpr auto operator/(T property) const & {
            auto path = reflaction::core::AsPath(property);
            return TransferPath<TDesc, decltype(path)>{ std::addressof(static_cast<const TDesc&>(*this)), path };
        }

        template<class T>
        auto operator/(T) const && = delete;
    };
}