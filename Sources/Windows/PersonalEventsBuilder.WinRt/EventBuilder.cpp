#include "EventBuilder.h"

#include <UniversalDevKit/Diagnostic/Logging.h>

#include "EventBuilder.g.cpp"
#include "FormLayout.h"
#include "Table.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    namespace core = ::unitoffice::personaleventsbuilder::core;

    EventBuilder::EventBuilder() = default;

    void EventBuilder::SetFormTemplate(
        winrt::array_view<WinRt::Model::FormGroupTemplate const> groups,
        winrt::array_view<WinRt::Model::FormFieldTemplate const> fields
    ) {
        std::vector<core::model::FormGroupTemplate> definitions;
        for (const auto& group : groups) {
            definitions.push_back({
                static_cast<core::model::FormPlacement>(group.Placement),
                static_cast<core::model::FormGroupId>(group.Group),
                std::wstring(group.Anchor),
                std::wstring(group.LabelKey),
                std::wstring(group.ItemsSource),
                group.Row,
                group.Column,
                group.Vertical,
                {}
                });
        }
        for (const auto& field : fields) {
            definitions.at(field.GroupIndex).fields.push_back({std::wstring(field.Id), std::wstring(field.Field), field.Width, field.Height});
        }
        this->formTemplate = core::FormTemplate(std::move(definitions));
    }

    bool EventBuilder::CanAddAdditionalDocument() {
        return this->eventBuilder.CanAddAdditionalDocument();
    }

    bool EventBuilder::AddAdditionalDocument() {
        return this->eventBuilder.AddAdditionalDocument();
    }

    bool EventBuilder::RemoveAdditionalDocument(int documentId) {
        return this->eventBuilder.RemoveAdditionalDocument(documentId);
    }

    WinRt::IFormLayout EventBuilder::ResolveFormLayout() {
        const auto resolvedForm = this->eventBuilder.ResolveFormLayout(this->formTemplate);
        return winrt::make<FormLayout>(resolvedForm, this->formTemplate);
    }

    WinRt::ITable EventBuilder::GetCandidateTable() {
        return winrt::make<Table>(this->eventBuilder.GetCandidateTable());
    }

    static WinRt::EventModeDefinition ProjectMode(const core::EventModeDefinition& definition) {
        return {
            winrt::hstring{definition.id.value},
            static_cast<WinRt::EventModeGroup>(definition.group),
            static_cast<WinRt::EventModeSet>(definition.set),
        };
    }

    WinRt::EventModeDefinition EventBuilder::SelectedMode() {
        return ProjectMode(this->eventBuilder.SelectedMode());
    }

    winrt::com_array<WinRt::EventModeDefinition> EventBuilder::GetModes() {
        auto const& modes = this->eventBuilder.Catalog().Modes();
        std::vector<WinRt::EventModeDefinition> definitions;
        for (const auto& mode : modes) {
            definitions.push_back(ProjectMode(mode));
        }
        return winrt::com_array<WinRt::EventModeDefinition>(definitions.begin(), definitions.end());
    }

    void EventBuilder::SelectMode(winrt::hstring const& id) {
        this->eventBuilder.SelectMode({std::wstring{id}});
    }

    bool EventBuilder::st_InitializeLogging(winrt::hstring const& filePath) {
        universaldevkit::diagnostic::LoggerOptions loggerOptions;
        loggerOptions.filePath = filePath.c_str();
        return universaldevkit::diagnostic::Logger::TryInitialize(loggerOptions);
    }

    void EventBuilder::st_LogInfo(winrt::hstring const& message) {
        UDK_LOG_INFO("PersonalEventsBuilder", L"{}", message.c_str());
        universaldevkit::diagnostic::Logger::Flush();
    }

    void EventBuilder::st_LogError(winrt::hstring const& message) {
        UDK_LOG_ERROR("PersonalEventsBuilder", L"{}", message.c_str());
        universaldevkit::diagnostic::Logger::Flush();
    }
}