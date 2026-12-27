#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../Traits/PathTraitsSpecializations.p.h"
#include "../Data/Document.p.h"
#include "../Data/Hospital.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/FormValues.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"

namespace unitoffice::personaleventsbuilder::core::definitions {
    namespace dt = datatransfer::core;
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

        struct Entities {
            static constexpr dt::TransferEntityDesc<data::Document> document{};
            static constexpr dt::TransferEntityDesc<data::Hospital> hospital{};
            static constexpr dt::TransferEntityDesc<presentation::workspace::FormValues::Values_t> formValues{};
        };

        struct Transfers {
            static constexpr auto readDocument = dt::TransferDesc{
                Entities::formValues / Fields::documentDate.regionId
                    >> Entities::document / &data::Document::date,
                Entities::formValues / Fields::documentType.regionId
                    >> Entities::document / &data::Document::type,
                Entities::formValues / Fields::documentNumber.regionId
                    >> Entities::document / &data::Document::number,
            };

            static constexpr auto readHospital = dt::TransferDesc{
                Entities::formValues / Fields::hospitalShortName.regionId
                    >> Entities::hospital / &data::Hospital::shortName,
                Entities::formValues / Fields::hospital.regionId
                    >> Entities::hospital / &data::Hospital::name / &data::DeclinableText::nominative,
            };
        };
    };
}