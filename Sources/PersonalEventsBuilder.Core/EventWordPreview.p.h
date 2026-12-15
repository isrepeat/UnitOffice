#pragma once
#include <UnitOffice/Templates.Core/TemplateCompiler.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Model/EventDraft.h"

#include <filesystem>
#include <stop_token>
#include <optional>
#include <string>
#include <mutex>

namespace unitoffice::personaleventsbuilder::core {
    class EventWordPreview {
    public:
        std::wstring Render(
            const std::filesystem::path& directory,
            const std::wstring& previewTemplateId,
            const model::EventDraft& eventDraft,
            bool reload,
            std::stop_token stopToken
        );

    private:
        std::mutex mutex;
        std::filesystem::path templatePath;
        std::optional<templates::core::CompiledTemplate<model::EventDraft>> compiledTemplate;
    };
}