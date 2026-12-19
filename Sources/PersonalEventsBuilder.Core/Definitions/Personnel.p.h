#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"

namespace unitoffice::personaleventsbuilder::core::definitions::personnel {
    namespace form = presentation::form;

    namespace layouts {
        inline constexpr form::FormFieldLayoutDesc rank{
            .regionId = enums::RegionId::FieldRank,
            .caption = L"Tr_Field_person_rank",
        };
        inline constexpr form::FormFieldLayoutDesc name{
            .regionId = enums::RegionId::FieldName,
            .caption = L"Tr_Field_person_fullName",
        };
        inline constexpr form::FormFieldLayoutDesc taxId{
            .regionId = enums::RegionId::FieldTaxId,
            .caption = L"Tr_Field_person_taxId",
        };
        inline constexpr form::FormFieldLayoutDesc positionCode{
            .regionId = enums::RegionId::FieldPositionCode,
            .caption = L"Tr_Field_position_code",
        };
        inline constexpr form::FormFieldLayoutDesc positionTitle{
            .regionId = enums::RegionId::FieldPositionTitle,
            .caption = L"Tr_Field_position_title",
        };
        inline constexpr form::FormFieldLayoutDesc reportRank{
            .regionId = enums::RegionId::FieldReportRank,
            .caption = L"Tr_Field_report_rank",
        };
        inline constexpr form::FormFieldLayoutDesc reportName{
            .regionId = enums::RegionId::FieldReportName,
            .caption = L"Tr_Field_report_fullName",
        };
        inline constexpr form::FormFieldLayoutDesc reportPositionCode{
            .regionId = enums::RegionId::FieldReportPositionCode,
            .caption = L"Tr_Field_report_positionCode",
        };
        inline constexpr form::FormFieldLayoutDesc incomingNumber{
            .regionId = enums::RegionId::FieldIncomingNumber,
            .caption = L"Tr_Field_incoming_number",
        };
        inline constexpr form::FormFieldLayoutDesc incomingDate{
            .regionId = enums::RegionId::FieldIncomingDate,
            .caption = L"Tr_Field_incoming_date",
        };
    }
}