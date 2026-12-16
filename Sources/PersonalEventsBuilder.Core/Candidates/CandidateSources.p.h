#pragma once
#include "CandidateSource.p.h"

namespace unitoffice::personaleventsbuilder::core::sources {
    namespace refl = unitoffice::reflaction::core;

    inline constexpr auto fullName = L"Прізвище, ім’я, по батькові";
    inline constexpr auto hospitalName = L"Назва";

    inline constexpr auto personnelSchema = refl::object<model::Person>(
        refl::field(fullName, refl::Path{ &model::Person::fullName, &model::DeclinableText::nominative }),
        refl::field(L"Військове звання фактично", refl::Path{ &model::Person::rank, &model::DeclinableText::nominative }),
        refl::field(L"ІПН", &model::Person::taxId),
        refl::field(L"Код посади", &model::Person::positionCode),
        refl::field(L"Посада", refl::Path{ &model::Person::positionTitle, &model::DeclinableText::nominative })
    );
    inline constexpr auto hospitalSchema = refl::object<model::Hospital>(
        refl::field(hospitalName, refl::Path{ &model::Hospital::name, &model::DeclinableText::nominative }),
        refl::field(L"Позначення", &model::Hospital::shortName),
        refl::field(L"Родовий", refl::Path{ &model::Hospital::name, &model::DeclinableText::genitive }),
        refl::field(L"Знахідний", refl::Path{ &model::Hospital::name, &model::DeclinableText::accusative })
    );

    inline constexpr CandidateSourceSpec personnel{
        .tableId = L"Personnel",
        .schema = personnelSchema,
        .searchColumn = fullName,
    };

    inline constexpr CandidateSourceSpec hospitals{
        .tableId = L"Hospitals",
        .schema = hospitalSchema,
        .searchColumn = hospitalName,
    };
}