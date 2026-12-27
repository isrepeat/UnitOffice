#include "FromTreatmentBuilder.p.h"

#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../Definitions/Events/FromTreatment.p.h"
#include "../Definitions/Personnel.p.h"
#include "../Data/Declensions.p.h"

namespace unitoffice::personaleventsbuilder::core::events {
    namespace {
        using Definition_t = definitions::events::FromTreatment;
        using Personnel_t = definitions::Personnel;
        using Event_t = definitions::Event;
        using FormValues_t = presentation::workspace::FormValues;

        template<typename TDefinition, typename TObject, typename TDesc>
        void ReadGroup(
            const FormValues_t::Values_t& mapRegionIdToValue,
            const TDesc& transferDesc,
            const datatransfer::core::TransferEntityDesc<TObject>& target,
            TObject& object
        ) {
            datatransfer::core::Transfer transfer{ transferDesc };
            transfer.Bind(TDefinition::Entities::formValues, mapRegionIdToValue);
            transfer.Bind(target, object);
            transfer.Execute();
        }
    } // namespace

    data::events::FromTreatment FromTreatmentBuilder::Read(const FormValues_t& formValues, const data::Declensions* declensions) {
        using GroupId_t = enums::GroupId;
        data::events::FromTreatment event;

        // Данные обеих ролей читаем из одного снимка основной группы.
        const auto& main = formValues.GetGroup({ GroupId_t::Form });
        ReadGroup<Personnel_t>(main, Personnel_t::Transfers::ReadPerson(), Personnel_t::Entities::person, event.person);
        ReadGroup<Personnel_t>(main, Personnel_t::Transfers::ReadReport(), Personnel_t::Entities::report, event.report);
        ReadGroup<Event_t>(
            formValues.GetGroup({ GroupId_t::FormHospital }),
            Event_t::Transfers::readHospital,
            Event_t::Entities::hospital,
            event.hospital
        );
        ReadGroup<Event_t>(
            formValues.GetGroup({ GroupId_t::FormArrivalDate }),
            Definition_t::Transfers::readArrival,
            Definition_t::Entities::arrivalDate,
            event.arrivalDate
        );

        // Дополнительные документы идут в порядке экземпляров группы на форме.
        datatransfer::core::Transfer document{ Event_t::Transfers::readDocument };
        document.Bind(Event_t::Entities::formValues, main);
        document.Bind(Event_t::Entities::document, event.primaryDocument);
        document.Execute();
        const auto groups = formValues.GetGroups(GroupId_t::FormExDocument);
        event.documents.reserve(groups.size());
        for (const auto& group : groups) {
            document.Bind(Event_t::Entities::formValues, group.mapRegionIdToValue);
            document.Bind(Event_t::Entities::document, event.documents.emplace_back());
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
        datatransfer::core::Transfer transfer{ Definition_t::Transfers::createRenderContext };
        transfer.Bind(Definition_t::Entities::event, fromTreatment);
        transfer.Bind(Definition_t::Entities::context, context);
        transfer.Execute();
        return context;
    }
}