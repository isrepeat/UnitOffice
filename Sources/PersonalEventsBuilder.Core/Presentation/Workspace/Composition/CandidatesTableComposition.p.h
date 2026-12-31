#pragma once
#include "../../Table/TableLayoutDesc.p.h"

#include "FormComposition.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::composition {
    struct CandidatesTableComposition {
        using Column_t = table::TableColumnLayoutDesc<>;
        using Grid_t = framework::grid::GridCompositor;

        static constexpr Grid_t::Item_t hospital = Column_t{
            .name = L"hospital",
            .caption = L"",
        };
        static constexpr Grid_t::Item_t hospitalShortName = Column_t{
            .name = L"hospitalShortName",
            .caption = L"",
        };
        static constexpr Grid_t::Item_t eventPlace = Column_t{
            .name = L"eventPlace",
            .caption = L"",
        };
        static constexpr Grid_t::Item_t incomingNumber = Column_t{
            .name = L"incomingNumber",
            .caption = L"",
        };
        static constexpr Grid_t::Item_t incomingDate = Column_t{
            .name = L"incomingDate",
            .caption = L"",
        };
        static constexpr Grid_t::Item_t documentType = Column_t{
            .name = L"documentType",
            .caption = L"",
        };
        static constexpr Grid_t::Item_t documentNumber = Column_t{
            .name = L"documentNumber",
            .caption = L"",
        };
        static constexpr Grid_t::Item_t documentDate = Column_t{
            .name = L"documentDate",
            .caption = L"",
        };
        static constexpr Grid_t::Item_t arrivalDate = Column_t{
            .name = L"arrivalDate",
            .caption = L"",
        };
        static constexpr Grid_t::Item_t departureDate = Column_t{
            .name = L"departureDate",
            .caption = L"",
        };
        static constexpr Grid_t::Item_t statusChangeDate = Column_t{
            .name = L"statusChangeDate",
            .caption = L"",
        };
        static constexpr Grid_t::Item_t departureTerm = Column_t{
            .name = L"departureTerm",
            .caption = L"",
        };

        static constexpr table::TableRowLayoutDesc header{};
        static constexpr table::TableRowLayoutDesc row{};
        static constexpr auto rows = Grid_t::st_Rows(
            header.Height(5),
            Grid_t::st_Items(table::TableData::rows, row.Height(6))
        );

        static constexpr auto columns = Grid_t::st_Columns(
            hospital.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Event::Fields::hospital).Optional()
            ),
            hospitalShortName.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Event::Fields::hospitalShortName).Optional()
            ),
            eventPlace.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Event::Fields::eventPlace).Optional()
            ),
            definitions::Composition::Candidates_t::Columns::rank.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Composition::Form_t::Fields::rank)
            ),
            definitions::Composition::Candidates_t::Columns::fullName.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Composition::Form_t::Fields::name)
            ),
            definitions::Composition::Candidates_t::Columns::taxId.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Composition::Form_t::Fields::taxId)
            ),
            definitions::Composition::Candidates_t::Columns::positionCode.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Composition::Form_t::Fields::positionCode)
            ),
            definitions::Composition::Candidates_t::Columns::position.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Composition::Form_t::Fields::positionTitle)
            ),
            definitions::Composition::Candidates_t::Columns::reportRank.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Composition::Form_t::Fields::reportRank)
            ),
            definitions::Composition::Candidates_t::Columns::reportName.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Composition::Form_t::Fields::reportName)
            ),
            definitions::Composition::Candidates_t::Columns::reportPositionCode.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Composition::Form_t::Fields::reportPositionCode)
            ),
            incomingNumber.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Composition::Form_t::Fields::incomingNumber)
            ),
            incomingDate.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Composition::Form_t::Fields::incomingDate)
            ),
            documentType.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(enums::GroupId::Form, definitions::Event::Fields::documentType)
            ),
            documentNumber.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(enums::GroupId::Form, definitions::Event::Fields::documentNumber)
            ),
            documentDate.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(enums::GroupId::Form, definitions::Event::Fields::documentDate)
            ),
            arrivalDate.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Event::Fields::arrivalDate).Optional()
            ),
            departureDate.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Event::Fields::departureDate).Optional()
            ),
            statusChangeDate.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Event::Fields::statusChangeDate).Optional()
            ),
            departureTerm.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Event::Fields::departureTerm).Optional()
            )
        );

        static constexpr table::TableLayoutDesc candidates{
            enums::RegionId::CandidatesTable,
            Grid_t::st_Grid(columns, rows),
        };

        static constexpr auto composition = Grid_t::st_Compose(
            Grid_t::st_Primary(enums::GroupId::Candidates, candidates)
        );
    };
}