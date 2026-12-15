#include "EventWordPreview.p.h"

#include <UnitOffice/Templates.Core/TemplateParser.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Helpers/Text/Characters.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core {
    namespace details {
        namespace bind = unitoffice::bindings::core;

        constexpr auto person = bind::root<model::Person>();
        constexpr auto report = bind::root<model::Report>();
        constexpr auto hospital = bind::root<model::Hospital>();
        constexpr auto document = bind::root<model::Document>();
        constexpr auto eventDraft = bind::root<model::EventDraft>();

        constexpr auto personSchema = bind::object<model::Person>(
            bind::field<person / &model::Person::fullName>(L"fullName"),
            bind::field<person / &model::Person::rank>(L"rank"),
            bind::field<person / &model::Person::taxId>(L"taxId"),
            bind::field<person / &model::Person::positionCode>(L"positionCode"),
            bind::field<person / &model::Person::positionTitle>(L"positionTitle")
        );

        constexpr auto reportSchema = bind::object<model::Report>(
            bind::field<report / &model::Report::author>(L"author", details::personSchema),
            bind::field<report / &model::Report::incomingNumber>(L"incomingNumber"),
            bind::field<report / &model::Report::incomingDate>(L"incomingDate")
        );

        constexpr auto hospitalSchema = bind::object<model::Hospital>(
            bind::field<hospital / &model::Hospital::name>(L"name"),
            bind::field<hospital / &model::Hospital::shortName>(L"shortName")
        );

        constexpr auto documentSchema = bind::object<model::Document>(
            bind::field<document / &model::Document::type>(L"type"),
            bind::field<document / &model::Document::number>(L"number"),
            bind::field<document / &model::Document::date>(L"date")
        );

        constexpr auto eventSchema = bind::object<model::EventDraft>(
            bind::field<eventDraft / &model::EventDraft::person>(L"person", details::personSchema),
            bind::field<eventDraft / &model::EventDraft::report>(L"report", details::reportSchema),
            bind::field<eventDraft / &model::EventDraft::hospital>(L"hospital", details::hospitalSchema),
            bind::field<eventDraft / &model::EventDraft::eventDate>(L"eventDate"),
            bind::field<eventDraft / &model::EventDraft::primaryDocument>(L"primaryDocument", details::documentSchema),
            bind::collection<eventDraft / &model::EventDraft::documents>(L"documents", details::documentSchema)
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