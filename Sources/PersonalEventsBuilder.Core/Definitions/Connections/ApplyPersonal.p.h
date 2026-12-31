#pragma once
#include "../Contracts/IPersonal.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions::connections {
    struct ApplyPersonal {
        template<class TSource, class TTarget>
        static constexpr auto Describe(const contracts::IPersonal<TSource>& source, const contracts::IPersonal<TTarget>& target) {
            return datatransfer::core::TransferDesc{
                source.entity >> target.entity,
            };
        }
    };
}