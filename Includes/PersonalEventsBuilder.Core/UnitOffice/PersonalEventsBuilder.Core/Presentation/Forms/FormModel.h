#pragma once
#include "../../Enums/RegionId.h"
#include "../../Enums/GroupId.h"
#include "../../Enums/Placement.h"
#include "../Grid/GridLayoutData.h"
#include "../Grid/RegionKey.h"

namespace unitoffice::personaleventsbuilder::core::presentation::forms {
    struct FormFieldData {
        enums::RegionId id;
        const wchar_t* captionResourceKey;
        enums::Placement placement;
    };

    using FormLayout_t = grid::GridLayoutData<FormFieldData, grid::RegionKey>;

    constexpr const wchar_t* GetCaptionResourceKey(enums::RegionId regionId) {
        switch (regionId) {
            case enums::RegionId::FieldName: return L"Tr_Field_person_fullName";
            case enums::RegionId::FieldRank: return L"Tr_Field_person_rank";
            case enums::RegionId::FieldDocumentType: return L"Tr_Field_document_type";
            case enums::RegionId::FieldSourcePlace: return L"Tr_Field_sourcePlace_name";
            case enums::RegionId::FieldDestinationPlace: return L"Tr_Field_destinationPlace_name";
            case enums::RegionId::FieldEventPlace: return L"Tr_Field_event_place";
            case enums::RegionId::FieldArrivalDate: return L"Tr_Field_arrival_date";
            case enums::RegionId::FieldDepartureTerm: return L"Tr_Field_departure_term";
            case enums::RegionId::FieldStatusChangeDate: return L"Tr_Field_status_changeDate";
            case enums::RegionId::FieldDocumentKind: return L"Tr_Field_type";
            case enums::RegionId::FieldDocumentNumber: return L"Tr_Field_number";
            case enums::RegionId::FieldDocumentDate: return L"Tr_Field_date";
            default: return L"";
        }
    }
}