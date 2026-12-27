#pragma once
#include <UnitOffice/Reflaction.Core/Collections/CollectionBinding.h>

#include "../../Preview/RenderContext.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions::templates {
    namespace refl = unitoffice::reflaction::core;

    inline constexpr auto declinableTextSchema = refl::object<data::DeclinableText>(
        refl::defaultField(L"nominative", &data::DeclinableText::nominative),
        refl::field(L"genitive", &data::DeclinableText::GetGenitive),
        refl::field(L"dative", &data::DeclinableText::GetDative),
        refl::field(L"accusative", &data::DeclinableText::GetAccusative),
        refl::field(L"instrumental", &data::DeclinableText::GetInstrumental),
        refl::field(L"locative", &data::DeclinableText::GetLocative),
        refl::field(L"vocative", &data::DeclinableText::GetVocative)
    );

    inline constexpr auto personSchema = refl::object<data::Personal>(
        refl::field(L"fullName", &data::Personal::fullName, declinableTextSchema),
        refl::field(L"rank", &data::Personal::rank, declinableTextSchema),
        refl::field(L"taxId", &data::Personal::taxId),
        refl::field(L"positionCode", &data::Personal::positionCode),
        refl::field(L"positionTitle", &data::Personal::positionTitle, declinableTextSchema)
    );

    inline constexpr auto reportSchema = refl::object<data::Report>(
        refl::field(L"author", &data::Report::author, personSchema),
        refl::field(L"incomingNumber", &data::Report::incomingNumber),
        refl::field(L"incomingDate", &data::Report::incomingDate)
    );

    inline constexpr auto hospitalSchema = refl::object<data::Hospital>(
        refl::field(L"name", &data::Hospital::name, declinableTextSchema),
        refl::field(L"shortName", &data::Hospital::shortName)
    );

    inline constexpr auto documentSchema = refl::object<data::Document>(
        refl::field(L"type", &data::Document::type),
        refl::field(L"number", &data::Document::number),
        refl::field(L"date", &data::Document::date)
    );

    inline constexpr auto eventSchema = refl::object<preview::RenderContext>(
        refl::field(L"person", &preview::RenderContext::person, personSchema),
        refl::field(L"report", &preview::RenderContext::report, reportSchema),
        refl::field(L"hospital", &preview::RenderContext::hospital, hospitalSchema),
        refl::field(L"eventDate", &preview::RenderContext::eventDate),
        refl::field(L"primaryDocument", &preview::RenderContext::primaryDocument, documentSchema),
        refl::collections::collection(L"documents", &preview::RenderContext::documents, documentSchema)
    );
}