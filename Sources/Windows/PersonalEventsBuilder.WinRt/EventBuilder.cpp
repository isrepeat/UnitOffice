#include "EventBuilder.h"

#include <UniversalDevKit/Diagnostic/Logging.h>
#include <winrt/PersonalEventsBuilder.WinRt.enums.h>

#include "EventBuilder.g.cpp"
#include "PresentedTable.h"
#include "GridRegion.h"
#include "GridLayout.h"

#include <utility>
#include <variant>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    namespace details {
        namespace core = ::unitoffice::personaleventsbuilder::core;

        struct GridContentProjection {
            winrt::Windows::Foundation::IInspectable operator()(std::monostate) const {
                return nullptr;
            }

            winrt::Windows::Foundation::IInspectable operator()(core::presentation::tables::PresentedTable&& presentedTable) const {
                return winrt::make<PresentedTable>(std::move(presentedTable));
            }
        };

        static winrt::Windows::Foundation::IInspectable st_ProjectContent(core::enums::FormFieldId id) {
            return winrt::box_value(static_cast<WinRt::enums::FormFieldId>(id));
        }

        static winrt::Windows::Foundation::IInspectable st_ProjectContent(std::variant<std::monostate, core::presentation::tables::PresentedTable>&& content) {
            return std::visit(GridContentProjection{}, std::move(content));
        }

        template<typename TContent>
        static WinRt::IGridLayout st_ProjectLayout(
                core::presentation::grid::GridLayout<TContent> gridLayout
            ) {
            const WinRt::GridSizeParams gridSizeParams{
                .RowCount = gridLayout.rowCount,
                .ColumnCount = gridLayout.columnCount,
                .CenterColumn = gridLayout.centerColumn,
                .CenterWidth = gridLayout.centerWidth,
            };
            std::vector<WinRt::IGridRegion> regions;
            regions.reserve(gridLayout.regions.size());
            for (auto& region : gridLayout.regions) {
                const WinRt::GridArea gridArea{
                    .Column = region.bounds.column,
                    .Row = region.bounds.row,
                    .Width = region.bounds.width,
                    .Height = region.bounds.height,
                };
                const WinRt::GridPresentationParams gridPresentationParams{
                    .ShowBackgroundGridLines = region.presentation.showBackgroundGridLines,
                };
                auto content = details::st_ProjectContent(std::move(region.content));
                regions.push_back(winrt::make<GridRegion>(gridArea, std::move(content), gridPresentationParams));
            }
            return winrt::make<GridLayout>(gridSizeParams, std::move(regions));
        }

        static WinRt::EventModeDefinition st_ProjectMode(const core::EventModeDefinition& definition) {
            return {
                winrt::hstring{definition.id.value},
                static_cast<WinRt::enums::EventModeGroup>(definition.group),
                static_cast<WinRt::enums::EventModeSet>(definition.set),
            };
        }
    } // namespace details

    EventBuilder::EventBuilder() = default;

    WinRt::IGridLayout EventBuilder::GetFormLayout() {
        return details::st_ProjectLayout(this->eventBuilder.GetFormLayout());
    }

    WinRt::IGridLayout EventBuilder::GetCandidateLayout() {
        return details::st_ProjectLayout(this->eventBuilder.GetCandidateLayout());
    }

    WinRt::EventModeDefinition EventBuilder::SelectedMode() {
        return details::st_ProjectMode(this->eventBuilder.SelectedMode());
    }

    winrt::com_array<WinRt::EventModeDefinition> EventBuilder::GetModes() {
        auto const& modes = this->eventBuilder.Catalog().Modes();
        std::vector<WinRt::EventModeDefinition> definitions;
        for (const auto& mode : modes) {
            definitions.push_back(details::st_ProjectMode(mode));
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