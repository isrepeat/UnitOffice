#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"

namespace unitoffice::personaleventsbuilder::core::definitions {
    namespace form = presentation::form;

    struct Event {
        struct Fields {
            static constexpr form::FormFieldLayoutDesc documentType{
                .regionId = enums::RegionId::FieldDocumentType,
                .caption = L"Tr_Field_document_type",
            };
            static constexpr form::FormFieldLayoutDesc documentNumber{
                .regionId = enums::RegionId::FieldDocumentNumber,
                .caption = L"Tr_Field_number",
            };
            static constexpr form::FormFieldLayoutDesc documentDate{
                .regionId = enums::RegionId::FieldDocumentDate,
                .caption = L"Tr_Field_date",
            };
            static constexpr form::FormFieldLayoutDesc hospital{
                .regionId = enums::RegionId::FieldHospital,
                .caption = L"Tr_Field_hospital",
            };
            static constexpr form::FormFieldLayoutDesc hospitalShortName{
                .regionId = enums::RegionId::FieldHospitalShortName,
                .caption = L"Tr_Field_hospital_shortName",
            };
            static constexpr form::FormFieldLayoutDesc eventPlace{
                .regionId = enums::RegionId::FieldEventPlace,
                .caption = L"Tr_Field_event_place",
            };
            static constexpr form::FormFieldLayoutDesc arrivalDate{
                .regionId = enums::RegionId::FieldArrivalDate,
                .caption = L"Tr_Field_arrival_date",
            };
            static constexpr form::FormFieldLayoutDesc departureDate{
                .regionId = enums::RegionId::FieldDepartureDate,
                .caption = L"Tr_Field_departure_date",
            };
            static constexpr form::FormFieldLayoutDesc departureTerm{
                .regionId = enums::RegionId::FieldDepartureTerm,
                .caption = L"Tr_Field_departure_term",
            };
            static constexpr form::FormFieldLayoutDesc statusChangeDate{
                .regionId = enums::RegionId::FieldStatusChangeDate,
                .caption = L"Tr_Field_status_changeDate",
            };
        };
    };
}