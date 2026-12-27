#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../../Preview/RenderContext.p.h"
#include "../../Data/Events/FromTreatment.p.h"
#include "../Event.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions::events {
    struct FromTreatment {
        using Event_t = data::events::FromTreatment;
        using RenderContext_t = preview::RenderContext;

        struct Entities {
            static constexpr dt::TransferEntityDesc<Event_t> event{};
            static constexpr dt::TransferEntityDesc<std::wstring> arrivalDate{};
            static constexpr dt::TransferEntityDesc<RenderContext_t> context{};
        };

        struct Transfers {
            static constexpr auto readArrival = dt::TransferDesc{
                Event::Entities::formValues / Event::Fields::arrivalDate.regionId >> Entities::arrivalDate,
            };

            static constexpr auto createRenderContext = dt::TransferDesc{
                Entities::event / &Event_t::person >> Entities::context / &RenderContext_t::person,
                Entities::event / &Event_t::report >> Entities::context / &RenderContext_t::report,
                Entities::event / &Event_t::hospital >> Entities::context / &RenderContext_t::hospital,
                Entities::event / &Event_t::arrivalDate >> Entities::context / &RenderContext_t::eventDate,
                Entities::event / &Event_t::primaryDocument >> Entities::context / &RenderContext_t::primaryDocument,
                Entities::event / &Event_t::documents >> Entities::context / &RenderContext_t::documents,
            };
        };
    };
}