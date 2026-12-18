#pragma once
#include "TransferRule.h"

#include <tuple>

namespace unitoffice::datatransfer::core {
    template<class... TSteps>
    struct TransferDesc {
        static_assert(sizeof...(TSteps) > 0, "Empty transfer");
        std::tuple<TSteps...> steps;

        constexpr explicit TransferDesc(TSteps... steps)
            : steps{ steps... } {
        }

        template<class TVisitor>
        constexpr void Visit(TVisitor& visitor) const {
            std::apply([&visitor](const auto&... step) {
                (step.Visit(visitor), ...);
            }, this->steps);
        }
    };

    template<class... TLeft, class... TRight>
    constexpr auto operator>>(const TransferDesc<TLeft...>& left, const TransferDesc<TRight...>& right) {
        return TransferDesc{ left, right };
    }
}