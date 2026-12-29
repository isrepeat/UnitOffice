#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../Traits/PathTraitsSpecializations.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/GridCompositor.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/EventData.h"

namespace unitoffice::personaleventsbuilder::core::definitions {
    namespace dt = datatransfer::core;
    namespace form = presentation::form;

    struct Event {
        using Grid_t = framework::grid::GridCompositor;

        struct Entities {
            static constexpr dt::TransferEntityDesc<data::Document> document{};
            static constexpr dt::TransferEntityDesc<data::EventData> draft{};
            static constexpr auto hospital = draft / &data::EventData::hospital;
        };

        struct Fields {
            static constexpr Grid_t::Item_t documentType = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_document_type",
                .value = Entities::document / &data::Document::type,
                .regionId = enums::RegionId::FieldDocumentType,
            };
            static constexpr Grid_t::Item_t documentNumber = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_number",
                .value = Entities::document / &data::Document::number,
                .regionId = enums::RegionId::FieldDocumentNumber,
            };
            static constexpr Grid_t::Item_t documentDate = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_date",
                .value = Entities::document / &data::Document::date,
                .regionId = enums::RegionId::FieldDocumentDate,
            };
            static constexpr Grid_t::Item_t hospital = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_hospital",
                .value = Entities::hospital / &data::Hospital::name / &data::DeclinableText::nominative,
                .regionId = enums::RegionId::FieldHospital,
            };
            static constexpr Grid_t::Item_t hospitalShortName = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_hospital_shortName",
                .value = Entities::hospital / &data::Hospital::shortName,
                .regionId = enums::RegionId::FieldHospitalShortName,
            };
            static constexpr Grid_t::Item_t eventPlace = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_event_place",
                .value = Entities::draft / &data::EventData::eventPlace,
                .regionId = enums::RegionId::FieldEventPlace,
            };
            static constexpr Grid_t::Item_t arrivalDate = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_arrival_date",
                .value = Entities::draft / &data::EventData::arrivalDate,
                .regionId = enums::RegionId::FieldArrivalDate,
            };
            static constexpr Grid_t::Item_t departureDate = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_departure_date",
                .value = Entities::draft / &data::EventData::departureDate,
                .regionId = enums::RegionId::FieldDepartureDate,
            };
            static constexpr Grid_t::Item_t departureTerm = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_departure_term",
                .value = Entities::draft / &data::EventData::departureTerm,
                .regionId = enums::RegionId::FieldDepartureTerm,
            };
            static constexpr Grid_t::Item_t statusChangeDate = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_status_changeDate",
                .value = Entities::draft / &data::EventData::statusChangeDate,
                .regionId = enums::RegionId::FieldStatusChangeDate,
            };
        };
    };
}