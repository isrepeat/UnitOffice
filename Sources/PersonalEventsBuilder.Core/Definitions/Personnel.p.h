#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"

namespace unitoffice::personaleventsbuilder::core::definitions::personnel {
    namespace form = presentation::form;

    namespace fields {
        inline constexpr data::FieldDesc<std::wstring> rank{};
        inline constexpr data::FieldDesc<std::wstring> name{};
        inline constexpr data::FieldDesc<std::wstring> taxId{};
        inline constexpr data::FieldDesc<std::wstring> positionCode{};
        inline constexpr data::FieldDesc<std::wstring> positionTitle{};
        inline constexpr data::FieldDesc<std::wstring> reportRank{};
        inline constexpr data::FieldDesc<std::wstring> reportName{};
        inline constexpr data::FieldDesc<std::wstring> reportPositionCode{};
        inline constexpr data::FieldDesc<std::wstring> incomingNumber{};
        inline constexpr data::FieldDesc<std::wstring> incomingDate{};
    }

    namespace layouts {
        inline constexpr form::FormFieldLayoutDesc rank{
            .fieldDesc = fields::rank,
            .regionId = enums::RegionId::FieldRank,
            .caption = L"Tr_Field_person_rank",
        };
        inline constexpr form::FormFieldLayoutDesc name{
            .fieldDesc = fields::name,
            .regionId = enums::RegionId::FieldName,
            .caption = L"Tr_Field_person_fullName",
        };
        inline constexpr form::FormFieldLayoutDesc taxId{
            .fieldDesc = fields::taxId,
            .regionId = enums::RegionId::FieldTaxId,
            .caption = L"Tr_Field_person_taxId",
        };
        inline constexpr form::FormFieldLayoutDesc positionCode{
            .fieldDesc = fields::positionCode,
            .regionId = enums::RegionId::FieldPositionCode,
            .caption = L"Tr_Field_position_code",
        };
        inline constexpr form::FormFieldLayoutDesc positionTitle{
            .fieldDesc = fields::positionTitle,
            .regionId = enums::RegionId::FieldPositionTitle,
            .caption = L"Tr_Field_position_title",
        };
        inline constexpr form::FormFieldLayoutDesc reportRank{
            .fieldDesc = fields::reportRank,
            .regionId = enums::RegionId::FieldReportRank,
            .caption = L"Tr_Field_report_rank",
        };
        inline constexpr form::FormFieldLayoutDesc reportName{
            .fieldDesc = fields::reportName,
            .regionId = enums::RegionId::FieldReportName,
            .caption = L"Tr_Field_report_fullName",
        };
        inline constexpr form::FormFieldLayoutDesc reportPositionCode{
            .fieldDesc = fields::reportPositionCode,
            .regionId = enums::RegionId::FieldReportPositionCode,
            .caption = L"Tr_Field_report_positionCode",
        };
        inline constexpr form::FormFieldLayoutDesc incomingNumber{
            .fieldDesc = fields::incomingNumber,
            .regionId = enums::RegionId::FieldIncomingNumber,
            .caption = L"Tr_Field_incoming_number",
        };
        inline constexpr form::FormFieldLayoutDesc incomingDate{
            .fieldDesc = fields::incomingDate,
            .regionId = enums::RegionId::FieldIncomingDate,
            .caption = L"Tr_Field_incoming_date",
        };
    }
}