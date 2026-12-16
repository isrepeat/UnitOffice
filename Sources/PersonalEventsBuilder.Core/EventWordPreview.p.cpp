#include "EventWordPreview.p.h"

#include <UnitOffice/Templates.Core/TemplateParser.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Helpers/Text/Characters.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core {
    namespace details {
        namespace refl = unitoffice::reflaction::core;

        constexpr auto declinableTextSchema = refl::object<model::DeclinableText>(
            refl::defaultField(L"nominative", &model::DeclinableText::nominative),
            refl::field(L"genitive", &model::DeclinableText::GetGenitive),
            refl::field(L"dative", &model::DeclinableText::GetDative),
            refl::field(L"accusative", &model::DeclinableText::GetAccusative),
            refl::field(L"instrumental", &model::DeclinableText::GetInstrumental),
            refl::field(L"locative", &model::DeclinableText::GetLocative),
            refl::field(L"vocative", &model::DeclinableText::GetVocative)
        );

        constexpr auto personSchema = refl::object<model::Person>(
            refl::field(L"fullName", &model::Person::fullName, details::declinableTextSchema),
            refl::field(L"rank", &model::Person::rank, details::declinableTextSchema),
            refl::field(L"taxId", &model::Person::taxId),
            refl::field(L"positionCode", &model::Person::positionCode),
            refl::field(L"positionTitle", &model::Person::positionTitle, details::declinableTextSchema)
        );

        constexpr auto reportSchema = refl::object<model::Report>(
            refl::field(L"author", &model::Report::author, details::personSchema),
            refl::field(L"incomingNumber", &model::Report::incomingNumber),
            refl::field(L"incomingDate", &model::Report::incomingDate)
        );

        constexpr auto hospitalSchema = refl::object<model::Hospital>(
            refl::field(L"name", &model::Hospital::name, details::declinableTextSchema),
            refl::field(L"shortName", &model::Hospital::shortName)
        );

        constexpr auto documentSchema = refl::object<model::Document>(
            refl::field(L"type", &model::Document::type),
            refl::field(L"number", &model::Document::number),
            refl::field(L"date", &model::Document::date)
        );

        constexpr auto eventSchema = refl::object<model::EventDraft>(
            refl::field(L"person", &model::EventDraft::person, details::personSchema),
            refl::field(L"report", &model::EventDraft::report, details::reportSchema),
            refl::field(L"hospital", &model::EventDraft::hospital, details::hospitalSchema),
            refl::field(L"eventDate", &model::EventDraft::eventDate),
            refl::field(L"primaryDocument", &model::EventDraft::primaryDocument, details::documentSchema),
            refl::collections::collection(L"documents", &model::EventDraft::documents, details::documentSchema)
        );

        std::wstring Initials(std::wstring_view value) {
            const auto start = value.find_first_not_of(L" \t");
            if (start == value.npos) {
                return {};
            }
            value.remove_prefix(start);
            const auto end = value.find_first_of(L" \t");
            std::wstring result{ value.substr(0, end) };
            for (auto pos = end; pos != value.npos; pos = value.find_first_of(L" \t", pos)) {
                pos = value.find_first_not_of(L" \t", pos);
                if (pos == value.npos) {
                    break;
                }
                result += udk::helpers::text::nonBreakingSpace;
                result += value[pos];
                result += L'.';
            }
            return result;
        }

        const templates::core::Formatters_t formatters{
            { L"initials", details::Initials }
        };
    } // namespace details

    EventWordPreview::EventWordPreview(localization::core::Localization::ProviderFn_t resourceProvider)
        : resourceProvider{ std::move(resourceProvider) } {
    }

    std::wstring EventWordPreview::Render(
        const std::filesystem::path& directory,
        const std::wstring& previewTemplateId,
        const model::EventDraft& eventDraft,
        bool reload,
        std::stop_token stopToken
    ) {
        const auto path = directory / (previewTemplateId + L".xml");
        std::lock_guard lock{ this->mutex };
        if (stopToken.stop_requested()) {
            return {};
        }

        if (reload || !this->compiledTemplate || this->templatePath != path) {
            // При ошибке повторного чтения не показываем устаревший текст.
            this->compiledTemplate.reset();
            const auto document = templates::core::TemplateParser::st_Load(path);
            if (document.id != previewTemplateId) {
                throw templates::core::TemplateError(path.wstring(), {}, L"Expected template id: " + previewTemplateId);
            }
            this->templatePath = path;
            std::optional<localization::core::Localization> localization;
            if (!document.culture.empty()) {
                try {
                    localization.emplace(document.culture, this->resourceProvider);
                } catch (const std::exception& error) {
                    const std::string_view reason = error.what();
                    throw templates::core::TemplateError(
                        path.wstring(),
                        {},
                        std::wstring{ reason.begin(), reason.end() } + L": " + document.culture
                    );
                }
            }
            this->compiledTemplate = templates::core::TemplateCompiler::st_Compile(
                document,
                details::eventSchema,
                details::formatters,
                localization ? &*localization : nullptr,
                [&directory](std::wstring_view id) {
                    std::wstring fileName{ id };
                    for (auto pos = fileName.find(L"::"); pos != fileName.npos; pos = fileName.find(L"::", pos + 1)) {
                        fileName.replace(pos, 2, L".");
                    }
                    return templates::core::TemplateParser::st_Load(directory / (fileName + L".xml"));
                }
            );
        }
        if (stopToken.stop_requested()) {
            return {};
        }
        return this->compiledTemplate->Render(eventDraft);
    }
}