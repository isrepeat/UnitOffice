#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/GridCompositor.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/EventData.h"

namespace unitoffice::personaleventsbuilder::core::definitions::nodes {
    namespace form = presentation::form;

    template<class TOutputs>
    struct Form {
        using Grid_t = framework::grid::GridCompositor;

        struct Fields {
            static constexpr Grid_t::Item_t rank = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_person_rank",
                .value = TOutputs::outPerson.entity / &data::Personal::rank / &data::DeclinableText::nominative,
                .regionId = enums::RegionId::FieldRank,
            };
            static constexpr Grid_t::Item_t name = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_person_fullName",
                .value = TOutputs::outPerson.entity / &data::Personal::fullName / &data::DeclinableText::nominative,
                .regionId = enums::RegionId::FieldName,
            };
            static constexpr Grid_t::Item_t taxId = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_person_taxId",
                .value = TOutputs::outPerson.entity / &data::Personal::taxId,
                .regionId = enums::RegionId::FieldTaxId,
            };
            static constexpr Grid_t::Item_t positionCode = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_position_code",
                .value = TOutputs::outPerson.entity / &data::Personal::positionCode,
                .regionId = enums::RegionId::FieldPositionCode,
            };
            static constexpr Grid_t::Item_t positionTitle = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_position_title",
                .value = TOutputs::outPerson.entity / &data::Personal::positionTitle / &data::DeclinableText::nominative,
                .regionId = enums::RegionId::FieldPositionTitle,
            };
            static constexpr Grid_t::Item_t reportRank = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_report_rank",
                .value = TOutputs::outReportAuthor.entity / &data::Personal::rank / &data::DeclinableText::nominative,
                .regionId = enums::RegionId::FieldReportRank,
            };
            static constexpr Grid_t::Item_t reportName = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_report_fullName",
                .value = TOutputs::outReportAuthor.entity / &data::Personal::fullName / &data::DeclinableText::nominative,
                .regionId = enums::RegionId::FieldReportName,
            };
            static constexpr Grid_t::Item_t reportPositionCode = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_report_positionCode",
                .value = TOutputs::outReportAuthor.entity / &data::Personal::positionCode,
                .regionId = enums::RegionId::FieldReportPositionCode,
            };
            static constexpr Grid_t::Item_t incomingNumber = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_incoming_number",
                .value = TOutputs::outReport.entity / &data::Report::incomingNumber,
                .regionId = enums::RegionId::FieldIncomingNumber,
            };
            static constexpr Grid_t::Item_t incomingDate = form::FormFieldLayoutDesc{
                .caption = L"Tr_Field_incoming_date",
                .value = TOutputs::outReport.entity / &data::Report::incomingDate,
                .regionId = enums::RegionId::FieldIncomingDate,
            };
        };
    };
}