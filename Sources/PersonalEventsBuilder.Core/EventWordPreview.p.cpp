#include "EventWordPreview.p.h"

#include <UnitOffice/Templates.Core/TemplateParser.h>

#include <chrono>
#include <format>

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

        std::wstring LongDate(std::wstring_view value) {
            static constexpr std::wstring_view months[]{
                L"січня", L"лютого", L"березня", L"квітня", L"травня", L"червня",
                L"липня", L"серпня", L"вересня", L"жовтня", L"листопада", L"грудня"
            };
            if (value.size() != 10 || value[2] != L'.' || value[5] != L'.') {
                return std::wstring{ value };
            }
            const auto numberFn = [](std::wstring_view digits) {
                unsigned result = 0;
                for (const auto digit : digits) {
                    if (digit < L'0' || digit > L'9') {
                        return 0u;
                    }
                    result = result * 10 + (digit - L'0');
                }
                return result;
            };
            const auto day = numberFn(value.substr(0, 2));
            const auto month = numberFn(value.substr(3, 2));
            const auto year = numberFn(value.substr(6));
            if (!year || !(std::chrono::year{ static_cast<int>(year) } / month / day).ok()) {
                return std::wstring{ value };
            }
            return std::format(L"{} {} {} року", value.substr(0, 2), months[month - 1], value.substr(6));
        }

        std::wstring LowerFirstLetter(std::wstring_view value) {
            constexpr std::wstring_view upper = L"АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯ";
            constexpr std::wstring_view lower = L"абвгґдеєжзиіїйклмнопрстуфхцчшщьюя";
            std::wstring result{ value };
            if (!value.empty()) {
                const auto index = upper.find(value.front());
                if (index != upper.npos) {
                    result.front() = lower[index];
                }
            }
            return result;
        }

        std::wstring Reporter(std::wstring_view value) {
            const auto start = value.find_first_not_of(L" \t");
            if (start == value.npos) {
                return {};
            }
            value = value.substr(start, value.find_last_not_of(L" \t") - start + 1);
            if (value.size() == 3 && (value[0] == L'С' || value[0] == L'с')
                && (value[1] == L'А' || value[1] == L'а') && (value[2] == L'М' || value[2] == L'м')) {
                return {};
            }
            return std::wstring{ value };
        }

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
                result += L' ';
                result += value[pos];
                result += L'.';
            }
            return result;
        }

        const templates::core::Formatters_t formatters{
            { L"longDate", details::LongDate },
            { L"lowerFirstLetter", details::LowerFirstLetter },
            { L"reporter", details::Reporter },
            { L"initials", details::Initials }
        };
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
            this->compiledTemplate = templates::core::TemplateCompiler::st_Compile(document, details::eventSchema, details::formatters);
        }
        if (stopToken.stop_requested()) {
            return {};
        }
        return this->compiledTemplate->Render(eventDraft);
    }
}