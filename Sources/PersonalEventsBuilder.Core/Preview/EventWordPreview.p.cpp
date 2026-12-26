#include "EventWordPreview.p.h"

#include <UnitOffice/Templates.Core/TemplateParser.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Helpers/Text/Characters.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core {
    namespace previewDetails {
        namespace refl = unitoffice::reflaction::core;

        constexpr auto declinableTextSchema = refl::object<data::DeclinableText>(
            refl::defaultField(L"nominative", &data::DeclinableText::nominative),
            refl::field(L"genitive", &data::DeclinableText::GetGenitive),
            refl::field(L"dative", &data::DeclinableText::GetDative),
            refl::field(L"accusative", &data::DeclinableText::GetAccusative),
            refl::field(L"instrumental", &data::DeclinableText::GetInstrumental),
            refl::field(L"locative", &data::DeclinableText::GetLocative),
            refl::field(L"vocative", &data::DeclinableText::GetVocative)
        );

        constexpr auto personSchema = refl::object<data::Personal>(
            refl::field(L"fullName", &data::Personal::fullName, previewDetails::declinableTextSchema),
            refl::field(L"rank", &data::Personal::rank, previewDetails::declinableTextSchema),
            refl::field(L"taxId", &data::Personal::taxId),
            refl::field(L"positionCode", &data::Personal::positionCode),
            refl::field(L"positionTitle", &data::Personal::positionTitle, previewDetails::declinableTextSchema)
        );

        constexpr auto reportSchema = refl::object<data::Report>(
            refl::field(L"author", &data::Report::author, previewDetails::personSchema),
            refl::field(L"incomingNumber", &data::Report::incomingNumber),
            refl::field(L"incomingDate", &data::Report::incomingDate)
        );

        constexpr auto hospitalSchema = refl::object<data::Hospital>(
            refl::field(L"name", &data::Hospital::name, previewDetails::declinableTextSchema),
            refl::field(L"shortName", &data::Hospital::shortName)
        );

        constexpr auto documentSchema = refl::object<data::Document>(
            refl::field(L"type", &data::Document::type),
            refl::field(L"number", &data::Document::number),
            refl::field(L"date", &data::Document::date)
        );

        constexpr auto eventSchema = refl::object<preview::RenderContext>(
            refl::field(L"person", &preview::RenderContext::person, previewDetails::personSchema),
            refl::field(L"report", &preview::RenderContext::report, previewDetails::reportSchema),
            refl::field(L"hospital", &preview::RenderContext::hospital, previewDetails::hospitalSchema),
            refl::field(L"eventDate", &preview::RenderContext::eventDate),
            refl::field(L"primaryDocument", &preview::RenderContext::primaryDocument, previewDetails::documentSchema),
            refl::collections::collection(L"documents", &preview::RenderContext::documents, previewDetails::documentSchema)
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
            { L"initials", previewDetails::Initials }
        };
    } // namespace previewDetails

    EventWordPreview::EventWordPreview(localization::core::Localization::ProviderFn_t resourceProviderFn)
        : resourceProviderFn{ std::move(resourceProviderFn) } {
    }

    //
    // Api
    //
    std::wstring EventWordPreview::Render(
        const std::filesystem::path& directory,
        const std::wstring& previewTemplateId,
        const preview::RenderContext& renderContext,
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
                    localization.emplace(document.culture, this->resourceProviderFn);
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
                previewDetails::eventSchema,
                previewDetails::formatters,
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
        return this->compiledTemplate->Render(renderContext);
    }
}