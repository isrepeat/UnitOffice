#pragma once
#include "../Presentation/Workspace/FormDescription.p.h"

#include "Workbooks.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions::hospitals {
    namespace form = presentation::workspace::form;

    namespace columns {
        inline constexpr auto name = refl::field(
            L"Назва",
            refl::Path{
                &model::Hospital::name,
                &model::DeclinableText::nominative
            }
        );
        inline constexpr auto shortName = refl::field(L"Позначення", &model::Hospital::shortName);
        inline constexpr auto genitive = refl::field(
            L"Родовий",
            refl::Path{
                &model::Hospital::name,
                &model::DeclinableText::genitive
            }
        );
        inline constexpr auto accusative = refl::field(
            L"Знахідний",
            refl::Path{
                &model::Hospital::name,
                &model::DeclinableText::accusative
            }
        );
    }

    inline constexpr CandidateSourceSpec source{
        .id = L"Hospitals",
        .workbook = workbooks::institutions,
        .query = L"[Лікувальні Заклади$B5:F1048576] WHERE [Група установи] = 'Hospital' ORDER BY [Назва]",
        .schema = refl::object<model::Hospital>(
            columns::name,
            columns::shortName,
            columns::genitive,
            columns::accusative
        ),
    };

    namespace groups {
        inline constexpr CandidateGroupSpec hospital{
            .id = enums::CandidateGroup::Hospital,
            .source = source
        };
    }

    namespace fields {
        inline constexpr refl::Path hospitalPath{ &model::EventDraft::hospital };

        inline constexpr form::FieldSpec hospital{
            .regionId = enums::RegionId::FieldHospital,
            .caption = L"Tr_Field_hospital",
            .value = hospitalPath / &model::Hospital::name,
            .candidate = form::CandidateSpec{
                .value = &model::Hospital::name,
                .group = groups::hospital,
                .search = columns::name,
            },
        };
        inline constexpr form::FieldSpec hospitalShortName{
            .regionId = enums::RegionId::FieldHospitalShortName,
            .caption = L"Tr_Field_hospital_shortName",
            .value = hospitalPath / &model::Hospital::shortName,
            .candidate = form::CandidateSpec{
                .value = &model::Hospital::shortName,
                .group = groups::hospital,
            },
        };
    }
}