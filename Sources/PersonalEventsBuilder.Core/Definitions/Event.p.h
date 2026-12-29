#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../Traits/PathTraitsSpecializations.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/EventData.h"

namespace unitoffice::personaleventsbuilder::core::definitions {
    namespace dt = datatransfer::core;
    namespace form = presentation::form;

    struct Event {
        struct Entities {
            static constexpr dt::TransferEntityDesc<data::Document> document{};
            static constexpr dt::TransferEntityDesc<data::EventData> draft{};
            static constexpr auto hospital = draft / &data::EventData::hospital;
        };

        struct Fields {
            static constexpr form::FormFieldLayoutDesc documentType{
                .caption = L"Tr_Field_document_type",
                .value = Entities::document / &data::Document::type,
                .regionId = enums::RegionId::FieldDocumentType,
            };
            static constexpr form::FormFieldLayoutDesc documentNumber{
                .caption = L"Tr_Field_number",
                .value = Entities::document / &data::Document::number,
                .regionId = enums::RegionId::FieldDocumentNumber,
            };
            static constexpr form::FormFieldLayoutDesc documentDate{
                .caption = L"Tr_Field_date",
                .value = Entities::document / &data::Document::date,
                .regionId = enums::RegionId::FieldDocumentDate,
            };
            static constexpr form::FormFieldLayoutDesc hospital{
                .caption = L"Tr_Field_hospital",
                .value = Entities::hospital / &data::Hospital::name / &data::DeclinableText::nominative,
                .regionId = enums::RegionId::FieldHospital,
            };
            static constexpr form::FormFieldLayoutDesc hospitalShortName{
                .caption = L"Tr_Field_hospital_shortName",
                .value = Entities::hospital / &data::Hospital::shortName,
                .regionId = enums::RegionId::FieldHospitalShortName,
            };
            static constexpr form::FormFieldLayoutDesc eventPlace{
                .caption = L"Tr_Field_event_place",
                .value = Entities::draft / &data::EventData::eventPlace,
                .regionId = enums::RegionId::FieldEventPlace,
            };
            static constexpr form::FormFieldLayoutDesc arrivalDate{
                .caption = L"Tr_Field_arrival_date",
                .value = Entities::draft / &data::EventData::arrivalDate,
                .regionId = enums::RegionId::FieldArrivalDate,
            };
            static constexpr form::FormFieldLayoutDesc departureDate{
                .caption = L"Tr_Field_departure_date",
                .value = Entities::draft / &data::EventData::departureDate,
                .regionId = enums::RegionId::FieldDepartureDate,
            };
            static constexpr form::FormFieldLayoutDesc departureTerm{
                .caption = L"Tr_Field_departure_term",
                .value = Entities::draft / &data::EventData::departureTerm,
                .regionId = enums::RegionId::FieldDepartureTerm,
            };
            static constexpr form::FormFieldLayoutDesc statusChangeDate{
                .caption = L"Tr_Field_status_changeDate",
                .value = Entities::draft / &data::EventData::statusChangeDate,
                .regionId = enums::RegionId::FieldStatusChangeDate,
            };
        };
    };
}