#pragma once
#include <UnitOffice/Templates.Core/TemplateCompiler.h>

#include "RenderContext.p.h"

#include <filesystem>
#include <stop_token>
#include <optional>
#include <string>
#include <mutex>

namespace unitoffice::personaleventsbuilder::core {
    class EventWordPreview {
    public:
        explicit EventWordPreview(localization::core::Localization::ProviderFn_t resourceProviderFn);

        //
        // Api
        //
        std::wstring Render(
            const std::filesystem::path& directory,
            const std::wstring& previewTemplateId,
            const preview::RenderContext& renderContext,
            bool reload,
            std::stop_token stopToken
        );

    private:
        localization::core::Localization::ProviderFn_t resourceProviderFn;

        std::mutex mutex;
        std::filesystem::path templatePath;
        std::optional<templates::core::CompiledTemplate<preview::RenderContext>> compiledTemplate;
    };
}