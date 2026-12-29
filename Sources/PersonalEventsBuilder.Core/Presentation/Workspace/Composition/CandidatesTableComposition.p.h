#pragma once
#include "../../Table/TableLayoutDesc.p.h"

#include "FormComposition.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::composition {
    struct CandidatesTableComposition {
        using Column_t = table::KeyedColumn<enums::ValueId, enums::ValueName>;
        using Grid_t = framework::grid::GridCompositor;

        static constexpr Column_t hospital{
            .key = definitions::Event::Fields::hospital.valueId,
            .caption = L"",
        };
        static constexpr Column_t hospitalShortName{
            .key = definitions::Event::Fields::hospitalShortName.valueId,
            .caption = L"",
        };
        static constexpr Column_t eventPlace{
            .key = definitions::Event::Fields::eventPlace.valueId,
            .caption = L"",
        };
        static constexpr Column_t incomingNumber{
            .key = definitions::Personnel::Fields::incomingNumber.valueId,
            .caption = L"",
        };
        static constexpr Column_t incomingDate{
            .key = definitions::Personnel::Fields::incomingDate.valueId,
            .caption = L"",
        };
        static constexpr Column_t documentType{
            .key = definitions::Event::Fields::documentType.valueId,
            .caption = L"",
        };
        static constexpr Column_t documentNumber{
            .key = definitions::Event::Fields::documentNumber.valueId,
            .caption = L"",
        };
        static constexpr Column_t documentDate{
            .key = definitions::Event::Fields::documentDate.valueId,
            .caption = L"",
        };
        static constexpr Column_t arrivalDate{
            .key = definitions::Event::Fields::arrivalDate.valueId,
            .caption = L"",
        };
        static constexpr Column_t departureDate{
            .key = definitions::Event::Fields::departureDate.valueId,
            .caption = L"",
        };
        static constexpr Column_t statusChangeDate{
            .key = definitions::Event::Fields::statusChangeDate.valueId,
            .caption = L"",
        };
        static constexpr Column_t departureTerm{
            .key = definitions::Event::Fields::departureTerm.valueId,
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