#include "EventBuilder.h"

#include <UniversalDevKit/Diagnostic/Logging.h>

#include "PlacedFormField.h"
#include "EventBuilder.g.cpp"
#include "GridLayout.h"
#include "Table.h"

#include <limits>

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

    WinRt::IGridLayout EventBuilder::ResolveFormLayout() {
        const auto resolvedForm = this->eventBuilder.ResolveFormLayout(this->formTemplate);
        WinRt::GridExtent gridExtent{
            resolvedForm.rowCount, resolvedForm.lastColumn, resolvedForm.firstColumn, resolvedForm.center, true,
        };
        std::vector<WinRt::IGridRegion> regions;
        regions.reserve(resolvedForm.fields.size());
        for (const auto& field : resolvedForm.fields) {
            const auto& area = field.area;
            WinRt::GridArea gridArea{area.column, area.row, area.right - area.column, area.bottom - area.row};
            regions.push_back(winrt::make<GridRegion>(
                gridArea,
                winrt::make<PlacedFormField>(field, this->formTemplate.Group(field.groupIndex))
            ));
        }
        return winrt::make<GridLayout>(gridExtent, std::move(regions));
    }

    WinRt::IGridLayout EventBuilder::ResolveCandidateLayout() {
        const auto table = winrt::make<Table>(this->eventBuilder.GetCandidateTable());
        const int columnCount = table.ColumnCount();
        WinRt::GridExtent gridExtent{};
        std::vector<WinRt::IGridRegion> regions;
        if (columnCount > 0) {
            if (table.RowCount() == std::numeric_limits<int>::max()) {
                throw winrt::hresult_out_of_bounds();
            }
            const int rowCount = table.RowCount() + 1;
            gridExtent = {rowCount, columnCount, 0, 0, false};
            regions.push_back(winrt::make<GridRegion>(WinRt::GridArea{0, 0, columnCount, rowCount}, table));
        }
        return winrt::make<GridLayout>(gridExtent, std::move(regions));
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