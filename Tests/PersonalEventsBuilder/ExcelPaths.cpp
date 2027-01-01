#include <UnitOffice/DataTransfer.Core/Transfer.h>
#include <UnitOffice/Excel.Core/TableQuery.h>

#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Composition.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Hospitals.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Positions.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Names.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Search/CandidateRows.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Ranks.p.h"

#include <stdexcept>
#include <concepts>
#include <cassert>
#include <string>
#include <vector>

namespace dt = unitoffice::datatransfer::core;
namespace refl = unitoffice::reflaction::core;

namespace view {
    struct Self {};

    namespace concepts {
        template<class TPath>
        concept CanReferenceView = requires(TPath path) { path / Self{}; };
    } // namespace concepts
}

// Ссылка на само временное представление стала бы висячей.
template<>
struct refl::PathTraits<unitoffice::excel::core::Table<std::wstring>::RowView_t, view::Self> {
    using Value_t = unitoffice::excel::core::Table<std::wstring>::RowView_t;

    static const Value_t& Get(const Value_t& row, view::Self) {
        return row;
    }
};

namespace unitoffice::personaleventsbuilder::core::definitions::tests {
    using Personnel_t = nodes::Personnel;
    using Columns_t = Personnel_t::Source::Columns;
    inline constexpr dt::TransferEntityDesc<data::Personal> authorEntity{};
    inline constexpr auto inAuthor = pipeline::Input<contracts::IPersonal>(authorEntity);
    inline constexpr auto loadAuthor = pipeline::Pipeline{
        [](pipeline::Flow& flow) {
            flow
                .Node<void, contracts::IPersonalSource>(Composition::nodePersonnel.outRow)
                .Node<contracts::IPersonalSource, contracts::IPersonal>(Composition::nodePersonnel.readAuthor)
                .Node<contracts::IPersonal, void>(inAuthor);
        }
    }.Between(Composition::nodePersonnel.outRow, inAuthor);
    using Rows_t = Personnel_t::Source::Rows;

    template<class TDefinition>
    data::DeclinableText ReadForms(const excel::core::Table<std::wstring>& table) {
        const auto row = table.RowAt(0);
        data::DeclinableText forms;
        dt::Transfer transfer{ TDefinition::transfer };
        transfer.Bind(Declension::Entities::row, row);
        transfer.Bind(Declension::Entities::forms, forms);
        transfer.Execute();
        return forms;
    }

    void CheckPersonalPipeline() {
        constexpr auto directImport = pipeline::Pipeline{
            [](pipeline::Flow& flow) {
                flow
                    .Node<void, contracts::IPersonalSource>(Composition::nodePersonnel.outRow)
                    .Node<contracts::IPersonalSource, contracts::IPersonal>(Composition::nodePersonnel.readPersonal)
                    .Node<contracts::IPersonal, void>(Composition::nodeDraft.inReportAuthor);
            }
        }.Between(Composition::nodePersonnel.outRow, Composition::nodeDraft.inReportAuthor);

        static_assert(pipeline::concepts::Compatible<contracts::IPersonal, decltype(nodes::Draft::Entities::reportAuthor)>);
        static_assert(!pipeline::concepts::Compatible<contracts::IPersonal, decltype(nodes::Draft::Entities::report)>);
        static_assert(&directImport.Target().Root() == &nodes::Draft::Entities::draft);

        using Table_t = excel::core::Table<std::wstring>;
        const auto table = Table_t::st_FromRows(
            { L"position", L"rank", L"fullName", L"taxId", L"positionCode" },
            { { L"Engineer", L"Major", L"Taylor", L"00123", L"42" } }
        );
        using Pipeline_t = Composition::Pipeline_t;
        const auto candidates = search::CandidateRows<Pipeline_t>::Read(table);
        assert(candidates.size() == 1 && candidates.front().taxId == L"00123");
        data::EventData selected{};
        selected.report.author.taxId = L"unchanged";
        Pipeline_t::Visit(Composition::Form_t::Fields::name.regionId, [&](auto route) {
            route.apply.Execute(candidates.front(), selected);
        });
        assert(selected.person.taxId == L"00123" && selected.report.author.taxId == L"unchanged");
        selected.person.taxId = L"retained";
        Pipeline_t::Visit(Composition::Form_t::Fields::reportName.regionId, [&](auto route) {
            route.apply.Execute(candidates.front(), selected);
        });
        assert(selected.person.taxId == L"retained" && selected.report.author.taxId == L"00123");

        data::EventData eventData{};
        eventData.person.taxId = L"original";
        directImport.Execute(table.RowAt(0), eventData);
        const auto& author = eventData.report.author;
        assert(eventData.person.taxId == L"original");
        assert(author.fullName.nominative == L"Taylor" && author.rank.nominative == L"Major");
        assert(author.taxId == L"00123" && author.positionCode == L"42" && author.positionTitle.nominative == L"Engineer");

        // A missing final column must roll back the nested transfer as well.
        const auto incomplete = Table_t::st_FromRows(
            { L"rank", L"fullName", L"taxId", L"positionCode" },
            { { L"Captain", L"Smith", L"77777", L"99" } }
        );
        try {
            directImport.Execute(incomplete.RowAt(0), eventData);
            assert(false);
        } catch (const std::out_of_range&) {
            assert(author.fullName.nominative == L"Taylor" && author.rank.nominative == L"Major");
            assert(author.taxId == L"00123" && author.positionCode == L"42" && author.positionTitle.nominative == L"Engineer");
        }
    }

    void CheckDeclensions() {
        using Table_t = excel::core::Table<std::wstring>;
        const auto personnel = Table_t::st_FromRows(
            { L"accusative", L"rank", L"dative", L"genitive", },
            { { L"A", L"N", L"D", L"G", }, }
        );
        const auto rank = tests::ReadForms<Ranks>(personnel);
        assert(rank.nominative == L"N" && rank.genitive == L"G" && rank.dative == L"D" && rank.accusative == L"A");
        assert(tests::ReadForms<Names>(personnel).nominative.empty());
        assert(tests::ReadForms<Positions>(personnel).genitive == L"G");

        // Лишняя колонка не меняет состав падежей больницы.
        const auto hospitals = Table_t::st_FromRows(
            { L"genitive", L"dative", L"name", L"accusative", },
            { { L"G", L"ignored", L"N", L"A", }, }
        );
        const auto hospital = tests::ReadForms<Hospitals>(hospitals);
        assert(hospital.nominative == L"N" && hospital.genitive == L"G" && hospital.accusative == L"A");
        assert(hospital.dative.empty() && hospital.GetDative() == L"N");
    }

    void CheckFilter() {
        using Table_t = excel::core::Table<int>;
        const auto table = Table_t::st_FromRows(
            { 7, 3 },
            { { L"a", L"1" }, { L"b", L"2" }, { L"a", L"3" }, { L"a", L"4" } }
        );
        const auto match = [](auto row) { return row[0] == L"a"; };
        const auto result = excel::core::TableQuery::Filter(table, match, 2, {});
        assert(result.ColumnAt(0).Metadata() == 7 && result.ColumnAt(1).Metadata() == 3);
        assert(result.RowCount() == 2);
        assert(result.RowAt(0)[1] == L"1" && result.RowAt(1)[1] == L"3");

        const auto empty = excel::core::TableQuery::Filter(table, match, 0, {});
        assert(empty.RowCount() == 0 && empty.ColumnAt(1).Metadata() == 3);
        std::stop_source cancellation;
        cancellation.request_stop();
        const auto cancelled = excel::core::TableQuery::Filter(table, match, 2, cancellation.get_token());
        assert(cancelled.RowCount() == 0 && cancelled.ColumnCount() == 2);
    }

    void CheckQuery() {
        using Table_t = excel::core::Table<std::wstring>;
        const auto table = Table_t::st_FromRows(
            { L"rank", L"position", L"taxId", L"fullName" },
            { { L"майор", L"Командир", L"00456", L"Петренко" }, { L"солдат", L"Водій", L"123", L"Іваненко" } }
        );
        const auto sql = Personnel_t::Source::Queries::load.BuildSql();
        assert(sql.find(L"FROM [Personnel$]") != std::wstring::npos);
        assert(sql.find(L"[ПІБ] AS [fullName]") != std::wstring::npos);
        assert(Personnel_t::Source::Queries::findByTaxId.BuildSql().find(L"WHERE [РНОКПП] = ?") != std::wstring::npos);

        // Колонка фильтра не обязана входить в результат, повторный индекс использует то же имя.
        constexpr auto query = excel::core::Query{
            L"SELECT {0:name} AS {0:alias}, {1:name} AS {1:alias} "
            L"FROM {3:name} "
            L"WHERE {2:name} = ? "
            L"ORDER BY {0:name}",
            Columns_t::fullName,
            Columns_t::rank,
            Columns_t::taxId,
            Personnel_t::Source::sheet,
        };
        assert(query.BuildSql() == L"SELECT [ПІБ] AS [fullName], [Звання] AS [rank] FROM [Personnel$] WHERE [РНОКПП] = ? ORDER BY [ПІБ]");

        try {
            constexpr auto positional = excel::core::Query{ L"SELECT {0:name} FROM [Personnel$]", Columns_t::At(0) };
            positional.BuildSql();
            assert(false);
        } catch (const std::format_error&) {
        }

        const excel::core::ColumnNames_t names{
            { L"fullName", L"Повне ім'я" },
            { L"taxId", L"ІПН" },
            { L"Personnel$", L"ignored" },
        };
        assert(query.BuildSql(names) == L"SELECT [Повне ім'я] AS [fullName], [Звання] AS [rank] FROM [Personnel$] WHERE [ІПН] = ? ORDER BY [Повне ім'я]");
        assert(query.BuildSql().find(L"[ПІБ]") != std::wstring::npos);

        constexpr excel::core::Column plain{ .name = L"ПІБ" };
        assert(std::format(L"{0:name} AS {0:alias}", plain) == L"[ПІБ] AS [ПІБ]");
        try {
            constexpr excel::core::Column invalid{ .name = L"ПІБ", .alias = L"bad]" };
            (void)std::format(L"{0:alias}", invalid);
            assert(false);
        } catch (const std::format_error&) {
        }

        // Строка и колонка ссылаются на один буфер, заголовок хранится отдельно.
        const auto row = table[Rows_t::first];
        const auto column = table[Columns_t::fullName];
        assert(&row[Columns_t::fullName] == &column[Rows_t::first]);
        assert(&table[Rows_t::At(1)][Columns_t::At(3)] == &table[Columns_t::At(3)][Rows_t::At(1)]);
        assert(&table.RowAt(0)[3] == &table.ColumnAt(3)[0]);
        assert(row.Size() == 4 && column.Size() == 2 && column.Metadata() == L"fullName");
        assert(&row[Columns_t::fullName] == &column[0] && &column[0] == &row[3]);
        assert(std::vector<std::wstring>(row.begin(), row.end()).at(1) == L"Командир");
        assert(std::vector<std::wstring>(column.begin(), column.end()).at(1) == L"Іваненко");

        // Дополнительная колонка и перестановка заголовков не меняют передачу.
        data::Personal author{};
        loadAuthor.Execute(table.RowAt(0), author);
        assert(author.fullName.nominative == L"Петренко" && author.rank.nominative == L"майор" && author.taxId == L"00456");

        // Отсутствующие и неоднозначные заголовки проверяются при обращении.
        const auto duplicate = Table_t::st_FromRows({ L"fullName", L"fullName", L"rank", L"taxId" }, {});
        assert(duplicate.ColumnAt(0).Size() == 0);
        try {
            duplicate.ColumnAt(Columns_t::fullName);
            assert(false);
        } catch (const std::invalid_argument&) {
        }
        try {
            const auto incomplete = Table_t::st_FromRows({ L"fullName", L"rank" }, {});
            incomplete.ColumnAt(Columns_t::taxId);
            assert(false);
        } catch (const std::out_of_range&) {
        }
    }

    void CheckPaths() {
        const auto table = excel::core::Table<std::wstring>::st_FromRows(
            { L"fullName", L"rank", L"taxId", L"position" },
            { { L"Іваненко", L"солдат", L"123", L"Водій" }, { L"Петренко", L"майор", L"00456", L"Командир" } }
        );

        // Обе записи пути возвращают ссылку на одну ячейку буфера таблицы.
        constexpr auto row = refl::IdentityPath<excel::core::Table<std::wstring>>{} / Rows_t::At(1);
        constexpr auto rank = row / Columns_t::At(1);
        constexpr auto cell = Personnel_t::Entities::table / Columns_t::rank / Rows_t::At(1);
        static_assert(!view::concepts::CanReferenceView<decltype(row)>);
        static_assert(!view::concepts::CanReferenceView<decltype(Personnel_t::Entities::table / Rows_t::first)>);
        static_assert(!refl::concepts::WritablePath<decltype(rank)>);
        static_assert(!refl::concepts::ReferenceablePath<decltype(cell.path)>);
        static_assert(std::same_as<decltype(rank.Get(table)), const std::wstring&>);
        const auto& value = rank.Get(table);
        assert(&value == &table.RowAt(1)[1] && &value == &cell.Read(table));
        assert(value == L"майор");
        constexpr auto firstName = Personnel_t::Entities::table / Columns_t::fullName / Rows_t::first;
        assert(&firstName.Read(table) == &table[Rows_t::first][Columns_t::fullName]);

        // Проверяем выбор строки при построении транзакции.
        data::Personal author{};
        loadAuthor.Execute(table.RowAt(1), author);
        assert(author.fullName.nominative == L"Петренко" && author.rank.nominative == L"майор" && author.taxId == L"00456");

        // Отсутствие третьей колонки откатывает первые две записи.
        const auto incomplete = excel::core::Table<std::wstring>::st_FromRows(
            { L"fullName", L"rank" },
            { { L"Іваненко", L"солдат" } }
        );
        try {
            loadAuthor.Execute(incomplete.RowAt(0), author);
            assert(false);
        } catch (const std::out_of_range&) {
            assert(author.fullName.nominative == L"Петренко" && author.rank.nominative == L"майор" && author.taxId == L"00456");
        }
        try {
            (Personnel_t::Entities::table / Columns_t::At(0) / Rows_t::At(2)).Read(table);
            assert(false);
        } catch (const std::out_of_range&) {
        }
    }
}

int main() {
    unitoffice::personaleventsbuilder::core::definitions::tests::CheckPersonalPipeline();
    unitoffice::personaleventsbuilder::core::definitions::tests::CheckDeclensions();
    unitoffice::personaleventsbuilder::core::definitions::tests::CheckQuery();
    unitoffice::personaleventsbuilder::core::definitions::tests::CheckFilter();
    unitoffice::personaleventsbuilder::core::definitions::tests::CheckPaths();
}