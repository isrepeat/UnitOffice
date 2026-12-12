#include "EventBuilder.p.h"

#include <UniversalDevKit/Diagnostic/Logging.h>

#include "Interop/GridLayoutInterop.p.h"
#include "Interop/EventModeInterop.p.h"
#include "EventBuilder.g.cpp"

#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    namespace core = ::unitoffice::personaleventsbuilder::core;

    static core::presentation::grid::RegionKey st_ToCore(WinRt::RegionKey const& regionKey) {
        return {
            { static_cast<core::enums::GroupId>(regionKey.Group.Id), regionKey.Group.Occurrence },
            static_cast<core::enums::RegionId>(regionKey.Id),
        };
    }

    EventBuilder::EventBuilder() = default;

    WinRt::IGridLayoutData EventBuilder::GetFormLayout() {
        return interop::st_ToWinRt(this->eventBuilder.GetFormLayout());
    }

    WinRt::IGridLayoutData EventBuilder::AddDocument() {
        this->eventBuilder.AddDocument();
        return this->GetFormLayout();
    }

    winrt::hstring EventBuilder::GetFieldValue(winrt::hstring const& mode, WinRt::RegionKey const& regionKey) {
        return winrt::hstring{ this->eventBuilder.GetFieldValue({ std::wstring{ mode } }, st_ToCore(regionKey)) };
    }

    void EventBuilder::SetFieldValue(winrt::hstring const& mode, WinRt::RegionKey const& regionKey, winrt::hstring const& value) {
        this->eventBuilder.SetFieldValue({ std::wstring{ mode } }, st_ToCore(regionKey), std::wstring{ value });
    }

    void EventBuilder::ApplyCandidate(int32_t index) {
        this->eventBuilder.ApplyCandidate(index);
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