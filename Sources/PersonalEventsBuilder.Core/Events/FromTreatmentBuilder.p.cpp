#include "FromTreatmentBuilder.p.h"

#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../Definitions/Events/FromTreatment.p.h"
#include "../Definitions/Personnel.p.h"
#include "../Data/Declensions.p.h"

namespace unitoffice::personaleventsbuilder::core::events {
    namespace details {
        using Definition_t = definitions::events::FromTreatment;
        using Personnel_t = definitions::Personnel;
        using Event_t = definitions::Event;

        template<typename TDefinition, typename TObject, typename TDesc>
        void ReadGroup(
            const data::Values_t& mapValueIdToValue,
            const TDesc& transferDesc,
            const datatransfer::core::TransferEntityDesc<TObject>& target,
            TObject& object
        ) {
            datatransfer::core::Transfer transfer{ transferDesc };
            transfer.Bind(TDefinition::Entities::values, mapValueIdToValue);
            transfer.Bind(target, object);
            transfer.Execute();
        }
    } // namespace details

    data::events::FromTreatment FromTreatmentBuilder::Read(const data::EventValues& eventValues, const data::Declensions* declensions) {
        data::events::FromTreatment event;

        // Данные обеих ролей читаем из одного снимка основной группы.
        details::ReadGroup<details::Personnel_t>(
            eventValues.mapValueIdToValue,
            details::Personnel_t::Transfers::ReadPerson(),
            details::Personnel_t::Entities::person,
            event.person
        );
        details::ReadGroup<details::Personnel_t>(
            eventValues.mapValueIdToValue,
            details::Personnel_t::Transfers::ReadReport(),
            details::Personnel_t::Entities::report,
            event.report
        );
        details::ReadGroup<details::Event_t>(
            eventValues.mapValueIdToValue,
            details::Event_t::Transfers::readHospital,
            details::Event_t::Entities::hospital,
            event.hospital
        );
        details::ReadGroup<details::Event_t>(
            eventValues.mapValueIdToValue,
            details::Definition_t::Transfers::readArrival,
            details::Definition_t::Entities::arrivalDate,
            event.arrivalDate
        );

        // Дополнительные документы идут в порядке экземпляров группы на форме.
        datatransfer::core::Transfer document{ details::Event_t::Transfers::readDocument };
        document.Bind(details::Event_t::Entities::values, eventValues.mapValueIdToDocumentValue);
        document.Bind(details::Event_t::Entities::document, event.primaryDocument);
        document.Execute();
        event.documents.reserve(eventValues.documents.size());
        for (const auto& mapValueIdToDocumentValue : eventValues.documents) {
            document.Bind(details::Event_t::Entities::values, mapValueIdToDocumentValue);
            document.Bind(details::Event_t::Entities::document, event.documents.emplace_back());
            document.Execute();
        }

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