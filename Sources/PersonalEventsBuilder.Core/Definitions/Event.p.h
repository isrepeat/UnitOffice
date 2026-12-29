#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../Traits/PathTraitsSpecializations.p.h"
#include "../Data/Document.p.h"
#include "../Data/Hospital.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/Values.h"

namespace unitoffice::personaleventsbuilder::core::definitions {
    namespace dt = datatransfer::core;
    namespace form = presentation::form;

    struct Event {
        struct Fields {
            static constexpr form::FormFieldLayoutDesc documentType{
                .caption = L"Tr_Field_document_type",
                .valueId = enums::ValueId::DocumentType,
                .regionId = enums::RegionId::FieldDocumentType,
            };
            static constexpr form::FormFieldLayoutDesc documentNumber{
                .caption = L"Tr_Field_number",
                .valueId = enums::ValueId::DocumentNumber,
                .regionId = enums::RegionId::FieldDocumentNumber,
            };
            static constexpr form::FormFieldLayoutDesc documentDate{
                .caption = L"Tr_Field_date",
                .valueId = enums::ValueId::DocumentDate,
                .regionId = enums::RegionId::FieldDocumentDate,
            };
            static constexpr form::FormFieldLayoutDesc hospital{
                .caption = L"Tr_Field_hospital",
                .valueId = enums::ValueId::HospitalName,
                .regionId = enums::RegionId::FieldHospital,
            };
            static constexpr form::FormFieldLayoutDesc hospitalShortName{
                .caption = L"Tr_Field_hospital_shortName",
                .valueId = enums::ValueId::HospitalShortName,
                .regionId = enums::RegionId::FieldHospitalShortName,
            };
            static constexpr form::FormFieldLayoutDesc eventPlace{
                .caption = L"Tr_Field_event_place",
                .valueId = enums::ValueId::EventPlace,
                .regionId = enums::RegionId::FieldEventPlace,
            };
            static constexpr form::FormFieldLayoutDesc arrivalDate{
                .caption = L"Tr_Field_arrival_date",
                .valueId = enums::ValueId::ArrivalDate,
                .regionId = enums::RegionId::FieldArrivalDate,
            };
            static constexpr form::FormFieldLayoutDesc departureDate{
                .caption = L"Tr_Field_departure_date",
                .valueId = enums::ValueId::DepartureDate,
                .regionId = enums::RegionId::FieldDepartureDate,
            };
            static constexpr form::FormFieldLayoutDesc departureTerm{
                .caption = L"Tr_Field_departure_term",
                .valueId = enums::ValueId::DepartureTerm,
                .regionId = enums::RegionId::FieldDepartureTerm,
            };
            static constexpr form::FormFieldLayoutDesc statusChangeDate{
                .caption = L"Tr_Field_status_changeDate",
                .valueId = enums::ValueId::StatusChangeDate,
                .regionId = enums::RegionId::FieldStatusChangeDate,
            };
        };

        struct Entities {
            static constexpr dt::TransferEntityDesc<data::Document> document{};
            static constexpr dt::TransferEntityDesc<data::Hospital> hospital{};
            static constexpr dt::TransferEntityDesc<data::Values_t> values{};
        };

        struct Transfers {
            static constexpr auto readDocument = dt::TransferDesc{
                Entities::values / enums::ValueId::DocumentDate
                    >> Entities::document / &data::Document::date,
                Entities::values / enums::ValueId::DocumentType
                    >> Entities::document / &data::Document::type,
                Entities::values / enums::ValueId::DocumentNumber
                    >> Entities::document / &data::Document::number,
            };

            static constexpr auto readHospital = dt::TransferDesc{
                Entities::values / enums::ValueId::HospitalShortName
                    >> Entities::hospital / &data::Hospital::shortName,
                Entities::values / enums::ValueId::HospitalName
                    >> Entities::hospital / &data::Hospital::name / &data::DeclinableText::nominative,
            };
        };
    };
}