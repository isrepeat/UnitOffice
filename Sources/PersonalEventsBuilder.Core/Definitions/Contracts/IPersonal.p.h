#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Data/EventData.h"

#include <concepts>

namespace unitoffice::personaleventsbuilder::core::definitions::contracts {
    namespace dt = datatransfer::core;

    namespace concepts {
        template<class TEntity>
        concept PersonalEntity = requires(const TEntity& entity) {
            requires std::same_as<typename decltype(dt::AsTransferPath(entity).path)::Value_t, data::Personal>;
        };
    } // namespace concepts

    template<concepts::PersonalEntity TEntity>
    struct IPersonal {
        const TEntity& entity;

        constexpr const auto& Root() const {
            return *dt::AsTransferPath(this->entity).desc;
        }
    };
}