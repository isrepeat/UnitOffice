#pragma once
#include "../../Enums/RegionId.h"
#include "../../Enums/GroupId.h"
#include "../../Enums/Placement.h"
#include "../Grid/GridLayoutData.h"
#include "../Grid/RegionKey.h"

#include <variant>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::forms {
    struct FormFieldData {
        enums::RegionId id;
        std::wstring caption;
        enums::Placement placement;
        std::wstring value{};
        bool isReadOnly{};
    };

    struct FormButtonData {
        enums::RegionId id;
    };

    using FormRegionData_t = std::variant<FormFieldData, FormButtonData>;
    using FormLayout_t = grid::GridLayoutData<FormRegionData_t, grid::RegionKey>;

    constexpr const wchar_t* GetCaption(enums::RegionId regionId) {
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
            case enums::RegionId::FieldDocumentNumber: return L"Tr_Field_number";
            case enums::RegionId::FieldDocumentDate: return L"Tr_Field_date";
            case enums::RegionId::FieldTaxId: return L"Tr_Field_person_taxId";
            case enums::RegionId::FieldPositionCode: return L"Tr_Field_position_code";
            case enums::RegionId::FieldPositionTitle: return L"Tr_Field_position_title";
            case enums::RegionId::FieldReportRank: return L"Tr_Field_report_rank";
            case enums::RegionId::FieldReportName: return L"Tr_Field_report_fullName";
            case enums::RegionId::FieldReportPositionCode: return L"Tr_Field_report_positionCode";
            case enums::RegionId::FieldIncomingNumber: return L"Tr_Field_incoming_number";
            case enums::RegionId::FieldIncomingDate: return L"Tr_Field_incoming_date";
            case enums::RegionId::FieldHospital: return L"Tr_Field_hospital";
            case enums::RegionId::FieldHospitalShortName: return L"Tr_Field_hospital_shortName";
            case enums::RegionId::FieldDepartureDate: return L"Tr_Field_departure_date";
            default: return L"";
        }
    }
}