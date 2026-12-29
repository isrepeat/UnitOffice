#include "FromTreatmentBuilder.p.h"

#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../Definitions/Events/FromTreatment.p.h"
#include "../Data/Declensions.p.h"

namespace unitoffice::personaleventsbuilder::core::events {
    namespace details {
        using Definition_t = definitions::events::FromTreatment;
    } // namespace details

    data::events::FromTreatment FromTreatmentBuilder::Read(const data::EventData& eventData, const data::Declensions* declensions) {
        data::events::FromTreatment event;
        datatransfer::core::Transfer transfer{ details::Definition_t::Transfers::readEvent };
        transfer.Bind(details::Definition_t::Entities::draft, eventData);
        transfer.Bind(details::Definition_t::Entities::event, event);
        transfer.Execute();

        // Справочники дополняют только совпавшие значения.
        if (declensions) {
            declensions->Apply(event.person);
            declensions->Apply(event.report.author);
            declensions->Apply(event.hospital);
        }
        return event;
    }

    preview::RenderContext FromTreatmentBuilder::CreateRenderContext(const data::events::FromTreatment& fromTreatment) {
        preview::RenderContext context;
        datatransfer::core::Transfer transfer{ details::Definition_t::Transfers::createRenderContext };
        transfer.Bind(details::Definition_t::Entities::event, fromTreatment);
        transfer.Bind(details::Definition_t::Entities::context, context);
        transfer.Execute();
        return context;
    }
}