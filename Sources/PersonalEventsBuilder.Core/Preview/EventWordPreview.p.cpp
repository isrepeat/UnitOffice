#include "EventWordPreview.p.h"

#include <UnitOffice/Templates.Core/TemplateParser.h>

#include "../Definitions/Templates/EventSchema.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Helpers/Text/Characters.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core {
    namespace previewDetails {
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
                definitions::templates::eventSchema,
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