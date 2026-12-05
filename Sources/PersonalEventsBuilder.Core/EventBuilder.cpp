#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core {
    //
    // Api
    //
    unitoffice::excel::core::Table<std::wstring> EventBuilder::GetCandidateTable() const {
        return unitoffice::excel::core::Table<std::wstring>::st_FromRows(
            {L"Name", L"Rank"},
            {
                {L"Olena Kovalenko", L"Sergeant"},
                {L"Andrii Bondar", L"Private"},
            }
        );
    }

    GridLayout EventBuilder::GetFormLayout() const {
        return {
            .rowCount = 3,
            .columnCount = 18,
            .regions = {
                { .bounds = { .column = 0, .row = 0, .width = 2, .height = 1 } },
                { .bounds = { .column = 3, .row = 0, .width = 1, .height = 2 } },
                { .bounds = { .column = 1, .row = 2, .width = 3, .height = 1 } },
            },
        };
    }

    GridLayout EventBuilder::GetCandidateLayout() const {
        auto table = this->GetCandidateTable();
        if (table.ColumnCount() == 0) {
            return {};
        }
        const TablePresentation tablePresentation{
            .columns = {
                { .index = 0, .units = 2 },
                { .index = 1, .units = 4 },
            },
            .rows = {
                { .index = 0, .units = 2 },
            },
        };
        PresentedTable presentedTable(std::move(table), tablePresentation);
        GridLayout gridLayout{
            .rowCount = presentedTable.height,
            .columnCount = presentedTable.width,
        };
        gridLayout.regions.push_back({
            .bounds = {
                .column = 0,
                .row = 0,
                .width = presentedTable.width,
                .height = presentedTable.height,
            },
            .content = std::move(presentedTable),
            .presentation = {
                .showBackgroundGridLines = false,
            },
        });
        return gridLayout;
    }

    EventModeCatalog& EventBuilder::Catalog() noexcept {
        return this->eventModeCatalog;
    }

    const EventModeDefinition& EventBuilder::SelectedMode() const {
        return this->eventModeCatalog.Find(this->selectedMode);
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        this->selectedMode = this->eventModeCatalog.Find(eventModeId).id;
    }
}