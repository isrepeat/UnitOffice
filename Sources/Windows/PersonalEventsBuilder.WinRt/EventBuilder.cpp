#include "EventBuilder.h"

#include <UniversalDevKit/Diagnostic/Logging.h>

#include "EventBuilder.g.cpp"
#include "GridLayout.h"
#include "Table.h"

#include <limits>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    namespace core = ::unitoffice::personaleventsbuilder::core;

    EventBuilder::EventBuilder() = default;

    WinRt::IGridLayout EventBuilder::ResolveCandidateLayout() {
        const auto table = winrt::make<Table>(this->eventBuilder.GetCandidateTable());
        const int columnCount = table.ColumnCount();
        WinRt::GridSizeParams gridSizeParams{};
        std::vector<WinRt::IGridRegion> regions;
        if (columnCount > 0) {
            if (table.RowCount() == std::numeric_limits<int>::max()) {
                throw winrt::hresult_out_of_bounds();
            }
            const int rowCount = table.RowCount() + 1;
            gridSizeParams = {rowCount, columnCount};
            regions.push_back(winrt::make<GridRegion>(WinRt::GridArea{0, 0, columnCount, rowCount}, table));
        }
        return winrt::make<GridLayout>(gridSizeParams, std::move(regions));
    }

    static WinRt::EventModeDefinition st_ProjectMode(const core::EventModeDefinition& definition) {
        return {
            winrt::hstring{definition.id.value},
            static_cast<WinRt::EventModeGroup>(definition.group),
            static_cast<WinRt::EventModeSet>(definition.set),
        };
    }

    WinRt::EventModeDefinition EventBuilder::SelectedMode() {
        return st_ProjectMode(this->eventBuilder.SelectedMode());
    }

    winrt::com_array<WinRt::EventModeDefinition> EventBuilder::GetModes() {
        auto const& modes = this->eventBuilder.Catalog().Modes();
        std::vector<WinRt::EventModeDefinition> definitions;
        for (const auto& mode : modes) {
            definitions.push_back(st_ProjectMode(mode));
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