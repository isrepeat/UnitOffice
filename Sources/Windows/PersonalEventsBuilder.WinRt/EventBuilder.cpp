#include "EventBuilder.p.h"

#include <UniversalDevKit/Diagnostic/Logging.h>

#include "Interop/GridLayoutInterop.p.h"
#include "Interop/EventModeInterop.p.h"
#include "EventBuilder.g.cpp"

#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    EventBuilder::EventBuilder() = default;

    WinRt::IGridLayoutData EventBuilder::GetFormLayout() {
        return interop::st_ToWinRt(this->eventBuilder.GetFormLayout());
    }

    WinRt::IGridLayoutData EventBuilder::GetCandidateLayout() {
        return interop::st_ToWinRt(this->eventBuilder.GetCandidateLayout());
    }

    WinRt::EventModeDefinition EventBuilder::SelectedMode() {
        return interop::st_ToWinRt(this->eventBuilder.SelectedMode());
    }

    winrt::com_array<WinRt::EventModeDefinition> EventBuilder::GetModes() {
        auto const& modes = this->eventBuilder.Catalog().Modes();
        std::vector<WinRt::EventModeDefinition> definitions;
        for (const auto& mode : modes) {
            definitions.push_back(interop::st_ToWinRt(mode));
        }
        return winrt::com_array<WinRt::EventModeDefinition>(definitions.begin(), definitions.end());
    }

    void EventBuilder::SelectMode(winrt::hstring const& id) {
        this->eventBuilder.SelectMode({std::wstring{id}});
    }

    winrt::hstring EventBuilder::st_GetFormFieldCaptionKey(WinRt::enums::RegionId regionId) {
        namespace core = ::unitoffice::personaleventsbuilder::core;
        return winrt::hstring{ core::presentation::forms::GetCaptionResourceKey(static_cast<core::enums::RegionId>(regionId)) };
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