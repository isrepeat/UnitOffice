#pragma once
#include "../Contracts/IPersonal.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableColumnLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/GridCompositor.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Pipeline/Ports.h"

#include <string_view>
#include <array>

namespace unitoffice::personaleventsbuilder::core::definitions::nodes {
    namespace dt = datatransfer::core;

    template<class TFields>
    struct Candidates {
        using Grid_t = framework::grid::GridCompositor;

        struct Entities {
            static constexpr dt::TransferEntityDesc<data::Personal> candidate{};
        };

        struct Columns {
            static constexpr Grid_t::Item_t reportRank = presentation::table::TableColumnLayoutDesc{
                .name = L"reportRank",
                .caption = TFields::reportRank.caption,
                .value = Entities::candidate / &data::Personal::rank / &data::DeclinableText::nominative,
            };
            static constexpr Grid_t::Item_t reportName = presentation::table::TableColumnLayoutDesc{
                .name = L"reportName",
                .caption = TFields::reportName.caption,
                .value = Entities::candidate / &data::Personal::fullName / &data::DeclinableText::nominative,
            };
            static constexpr Grid_t::Item_t reportPositionCode = presentation::table::TableColumnLayoutDesc{
                .name = L"reportPositionCode",
                .caption = TFields::reportPositionCode.caption,
                .value = Entities::candidate / &data::Personal::positionCode,
            };
            static constexpr Grid_t::Item_t rank = presentation::table::TableColumnLayoutDesc{
                .name = L"rank",
                .caption = TFields::rank.caption,
                .value = Entities::candidate / &data::Personal::rank / &data::DeclinableText::nominative,
            };
            static constexpr Grid_t::Item_t fullName = presentation::table::TableColumnLayoutDesc{
                .name = L"fullName",
                .caption = TFields::name.caption,
                .value = Entities::candidate / &data::Personal::fullName / &data::DeclinableText::nominative,
            };
            static constexpr Grid_t::Item_t taxId = presentation::table::TableColumnLayoutDesc{
                .name = L"taxId",
                .caption = TFields::taxId.caption,
                .value = Entities::candidate / &data::Personal::taxId,
            };
            static constexpr Grid_t::Item_t positionCode = presentation::table::TableColumnLayoutDesc{
                .name = L"positionCode",
                .caption = TFields::positionCode.caption,
                .value = Entities::candidate / &data::Personal::positionCode,
            };
            static constexpr Grid_t::Item_t position = presentation::table::TableColumnLayoutDesc{
                .name = L"position",
                .caption = TFields::positionTitle.caption,
                .value = Entities::candidate / &data::Personal::positionTitle / &data::DeclinableText::nominative,
            };
        };

        static constexpr std::array<std::wstring_view, 5> personColumns{
            Columns::rank.name,
            Columns::fullName.name,
            Columns::taxId.name,
            Columns::positionCode.name,
            Columns::position.name,
        };

        static constexpr std::array<std::wstring_view, 3> reportColumns{
            Columns::reportRank.name,
            Columns::reportName.name,
            Columns::reportPositionCode.name,
        };

        struct Inputs {
            static constexpr auto inCandidate = udk::pipeline::Input<contracts::IPersonal>(Entities::candidate);
        };

        struct Outputs {
            static constexpr auto outCandidate = udk::pipeline::Output<contracts::IPersonal>(Entities::candidate);
        };
    };
}