#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/Workspace.h"

#include "Composition/CandidatesTableComposition.p.h"
#include "Composition/FormComposition.p.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace {
        constexpr layout::RegionKey candidatesKey{ { enums::GroupId::Candidates }, enums::RegionId::CandidatesTable };
    } // namespace

    Workspace::Workspace(const EventModeDefinition& eventModeDefinition)
        : formLayout{ layout::GroupLayout::st_Create(composition::FormComposition::composition, eventModeDefinition.formGroups) }
        , candidatesTableLayout{ layout::GroupLayout::st_Create(
            composition::CandidatesTableComposition::composition,
            eventModeDefinition.candidatesTableGroups,
            this->formLayout.GetLayoutData()
        ) } {
    }

    //
    // Api
    //
    void Workspace::AddDocument() {
        const auto key = this->formLayout.AppendGroup(enums::GroupId::FormExDocument);
        try {
            this->formLayout.Arrange();
        } catch (...) {
            this->formLayout.RemoveGroup(key);
            throw;
        }
    }

    void Workspace::UpdateCandidates(std::shared_ptr<const excel::core::Table<std::wstring>> data, enums::RegionId searchField) {
        auto& table = this->candidatesTableLayout.GetContent<content::TableContent>(candidatesKey);
        table.SetData(std::move(data), searchField);
        this->candidatesTableLayout.Arrange();
    }

    WorkspaceLayoutData Workspace::GetLayoutData() const & {
        return {
            this->formLayout.GetLayoutData(),
            this->candidatesTableLayout.GetLayoutData(),
        };
    }
}