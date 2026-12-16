#pragma once
#include "../Presentation/Workspace/FormDescription.p.h"

#include "Workbooks.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions::personnel {
    namespace form = presentation::workspace::form;

    namespace columns {
        inline constexpr auto fullName = refl::field(
            L"Прізвище, ім’я, по батькові",
            refl::Path{
                &model::Person::fullName,
                &model::DeclinableText::nominative
            }
        );
        inline constexpr auto rank = refl::field(
            L"Військове звання фактично",
            refl::Path{
                &model::Person::rank,
                &model::DeclinableText::nominative
            }
        );
        inline constexpr auto taxId = refl::field(L"ІПН", &model::Person::taxId);
        inline constexpr auto positionCode = refl::field(L"Код посади", &model::Person::positionCode);
        inline constexpr auto positionTitle = refl::field(
            L"Посада",
            refl::Path{
                &model::Person::positionTitle,
                &model::DeclinableText::nominative
            }
        );
    }

    namespace tables {
        inline constexpr DeclensionTableSpec names{
            .id = L"Names",
            .workbook = workbooks::personnel,
            .query = L"[АЛФ$]",
            .keyColumn = L"ІПН",
        };
        inline constexpr DeclensionTableSpec ranks{
            .id = L"Ranks",
            .workbook = workbooks::personnel,
            .query = L"[Звання$]",
            .keyColumn = L"Звання",
        };
        inline constexpr DeclensionTableSpec positions{
            .id = L"Positions",
            .workbook = workbooks::personnel,
            .query = L"[Посади$]",
            .keyColumn = L"Код",
        };
    }

    inline constexpr CandidateSourceSpec source{
        .id = L"Personnel",
        .workbook = workbooks::personnel,
        .query = L"[ОС$] ORDER BY [Прізвище, ім’я, по батькові], [ІПН]",
        .schema = refl::object<model::Person>(
            columns::fullName,
            columns::rank,
            columns::taxId,
            columns::positionCode,
            columns::positionTitle
        ),
        .transforms = std::tuple{
            DeclensionSpec{
                .table = tables::names,
                .key = &model::Person::taxId,
                .target = &model::Person::fullName,
            },
            DeclensionSpec{
                .table = tables::ranks,
                .key = columns::rank.path,
                .target = &model::Person::rank,
            },
            DeclensionSpec{
                .table = tables::positions,
                .key = &model::Person::positionCode,
                .target = &model::Person::positionTitle,
            },
        },
    };

    namespace groups {
        inline constexpr CandidateGroupSpec person{
            .id = enums::CandidateGroup::Person,
            .source = source
        };
        inline constexpr CandidateGroupSpec reportAuthor{
            .id = enums::CandidateGroup::ReportAuthor,
            .source = source
        };
    }

    namespace fields {
        inline constexpr refl::Path personPath{ &model::EventDraft::person };
        inline constexpr refl::Path reportPath{ &model::EventDraft::report };
        inline constexpr auto authorPath = reportPath / &model::Report::author;

        inline constexpr form::FieldSpec rank{
            .regionId = enums::RegionId::FieldRank,
            .caption = L"Tr_Field_person_rank",
            .value = personPath / &model::Person::rank,
            .candidate = form::CandidateSpec{
                .value = &model::Person::rank,
                .group = groups::person,
            },
        };
        inline constexpr form::FieldSpec name{
            .regionId = enums::RegionId::FieldName,
            .caption = L"Tr_Field_person_fullName",
            .value = personPath / &model::Person::fullName,
            .candidate = form::CandidateSpec{
                .value = &model::Person::fullName,
                .caption = L"Tr_CandidateColumnName",
                .group = groups::person,
                .search = columns::fullName,
            },
        };
        inline constexpr form::FieldSpec taxId{
            .regionId = enums::RegionId::FieldTaxId,
            .caption = L"Tr_Field_person_taxId",
            .value = personPath / &model::Person::taxId,
            .candidate = form::CandidateSpec{
                .value = &model::Person::taxId,
                .group = groups::person,
            },
        };
        inline constexpr form::FieldSpec positionCode{
            .regionId = enums::RegionId::FieldPositionCode,
            .caption = L"Tr_Field_position_code",
            .value = personPath / &model::Person::positionCode,
            .candidate = form::CandidateSpec{
                .value = &model::Person::positionCode,
                .group = groups::person,
            },
        };
        inline constexpr form::FieldSpec positionTitle{
            .regionId = enums::RegionId::FieldPositionTitle,
            .caption = L"Tr_Field_position_title",
            .value = personPath / &model::Person::positionTitle,
            .candidate = form::CandidateSpec{
                .value = &model::Person::positionTitle,
                .group = groups::person,
            },
        };
        inline constexpr form::FieldSpec reportRank{
            .regionId = enums::RegionId::FieldReportRank,
            .caption = L"Tr_Field_report_rank",
            .value = authorPath / &model::Person::rank,
            .candidate = form::CandidateSpec{
                .value = &model::Person::rank,
                .group = groups::reportAuthor,
            },
        };
        inline constexpr form::FieldSpec reportName{
            .regionId = enums::RegionId::FieldReportName,
            .caption = L"Tr_Field_report_fullName",
            .value = authorPath / &model::Person::fullName,
            .candidate = form::CandidateSpec{
                .value = &model::Person::fullName,
                .group = groups::reportAuthor,
                .search = columns::fullName,
            },
        };
        inline constexpr form::FieldSpec reportPositionCode{
            .regionId = enums::RegionId::FieldReportPositionCode,
            .caption = L"Tr_Field_report_positionCode",
            .value = authorPath / &model::Person::positionCode,
            .candidate = form::CandidateSpec{
                .value = &model::Person::positionCode,
                .group = groups::reportAuthor,
            },
        };
        inline constexpr form::FieldSpec incomingNumber{
            .regionId = enums::RegionId::FieldIncomingNumber,
            .caption = L"Tr_Field_incoming_number",
            .value = reportPath / &model::Report::incomingNumber,
        };
        inline constexpr form::FieldSpec incomingDate{
            .regionId = enums::RegionId::FieldIncomingDate,
            .caption = L"Tr_Field_incoming_date",
            .value = reportPath / &model::Report::incomingDate,
        };
    }
}