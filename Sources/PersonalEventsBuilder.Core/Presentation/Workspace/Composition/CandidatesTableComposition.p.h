#pragma once
#include "../../Table/TableLayoutDesc.p.h"

#include "FormComposition.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::composition {
    struct CandidatesTableComposition {
        using Column_t = table::TableColumnLayoutDesc<>;
        using Grid_t = framework::grid::GridCompositor;

        static constexpr Column_t hospital{
            .name = L"hospital",
            .caption = L"",
        };
        static constexpr Column_t hospitalShortName{
            .name = L"hospitalShortName",
            .caption = L"",
        };
        static constexpr Column_t eventPlace{
            .name = L"eventPlace",
            .caption = L"",
        };
        static constexpr Column_t incomingNumber{
            .name = L"incomingNumber",
            .caption = L"",
        };
        static constexpr Column_t incomingDate{
            .name = L"incomingDate",
            .caption = L"",
        };
        static constexpr Column_t documentType{
            .name = L"documentType",
            .caption = L"",
        };
        static constexpr Column_t documentNumber{
            .name = L"documentNumber",
            .caption = L"",
        };
        static constexpr Column_t documentDate{
            .name = L"documentDate",
            .caption = L"",
        };
        static constexpr Column_t arrivalDate{
            .name = L"arrivalDate",
            .caption = L"",
        };
        static constexpr Column_t departureDate{
            .name = L"departureDate",
            .caption = L"",
        };
        static constexpr Column_t statusChangeDate{
            .name = L"statusChangeDate",
            .caption = L"",
        };
        static constexpr Column_t departureTerm{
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
            definitions::Personnel::Columns::rank.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Personnel::Fields::rank)
            ),
            definitions::Personnel::Columns::fullName.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Personnel::Fields::name)
            ),
            definitions::Personnel::Columns::taxId.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Personnel::Fields::taxId)
            ),
            definitions::Personnel::Columns::positionCode.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Personnel::Fields::positionCode)
            ),
            definitions::Personnel::Columns::position.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Personnel::Fields::positionTitle)
            ),
            definitions::Personnel::Columns::reportRank.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Personnel::Fields::reportRank)
            ),
            definitions::Personnel::Columns::reportName.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Personnel::Fields::reportName)
            ),
            definitions::Personnel::Columns::reportPositionCode.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Personnel::Fields::reportPositionCode)
            ),
            incomingNumber.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Personnel::Fields::incomingNumber)
            ),
            incomingDate.AlignHorizontallyTo(
                FormComposition::composition.GetHorizontalRange(definitions::Personnel::Fields::incomingDate)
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