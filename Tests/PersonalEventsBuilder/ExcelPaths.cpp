#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Personnel.p.h"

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
    }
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
    void CheckQuery() {
        using Query_t = Personnel::PersonnelQuery;
        using Table_t = excel::core::Table<std::wstring>;
        const auto table = Table_t::st_FromRows(
            { L"Звання", L"Посада", L"РНОКПП", L"ПІБ" },
            { { L"майор", L"Командир", L"00456", L"Петренко" }, { L"солдат", L"Водій", L"123", L"Іваненко" } }
        );
        assert(Query_t::query.BuildSql() == L"SELECT [ПІБ], [Звання], [РНОКПП] FROM [Personnel$]");

        // Колонка фильтра не обязана входить в результат, повторный индекс использует то же имя.
        constexpr auto query = excel::core::Query{
            L"SELECT {0}, {1} FROM [Personnel$] WHERE {2} = ? ORDER BY {0}",
            Query_t::fullName,
            Query_t::rank,
            Query_t::taxId,
        };
        assert(query.BuildSql() == L"SELECT [ПІБ], [Звання] FROM [Personnel$] WHERE [РНОКПП] = ? ORDER BY [ПІБ]");

        // Строка и колонка ссылаются на один буфер, заголовок хранится отдельно.
        const auto row = table.RowAt(0);
        const auto column = table.ColumnAt(Query_t::fullName);
        assert(row.Size() == 4 && column.Size() == 2 && column.Metadata() == L"ПІБ");
        assert(&row[Query_t::fullName] == &column[0] && &column[0] == &row[3]);
        assert(std::vector<std::wstring>(row.begin(), row.end()).at(1) == L"Командир");
        assert(std::vector<std::wstring>(column.begin(), column.end()).at(1) == L"Іваненко");

        // Дополнительная колонка и перестановка заголовков не меняют передачу.
        data::Personal author{};
        dt::Transfer transfer{ Personnel::Transfers::LoadAuthor(0) };
        transfer.Bind(Personnel::Entities::tbPersonnel, table).Bind(Personnel::Entities::objAuthor, author).Execute();
        assert(author.fullName == L"Петренко" && author.rank == L"майор" && author.taxId == L"00456");

        // Отсутствующие и неоднозначные заголовки проверяются при обращении.
        const auto duplicate = Table_t::st_FromRows({ L"ПІБ", L"ПІБ", L"Звання", L"РНОКПП" }, {});
        assert(duplicate.ColumnAt(0).Size() == 0);
        try {
            duplicate.ColumnAt(Query_t::fullName);
            assert(false);
        } catch (const std::invalid_argument&) {
        }
        try {
            const auto incomplete = Table_t::st_FromRows({ L"ПІБ", L"Звання" }, {});
            incomplete.ColumnAt(Query_t::taxId);
            assert(false);
        } catch (const std::out_of_range&) {
        }
    }

    void CheckPaths() {
        const auto table = excel::core::Table<std::wstring>::st_FromRows(
            { L"ПІБ", L"Звання", L"РНОКПП", L"Посада" },
            { { L"Іваненко", L"солдат", L"123", L"Водій" }, { L"Петренко", L"майор", L"00456", L"Командир" } }
        );

        // Обе записи пути возвращают ссылку на одну ячейку буфера таблицы.
        constexpr auto row = refl::IdentityPath<excel::core::Table<std::wstring>>{} / Row{ 1 };
        constexpr auto rank = row / Column{ 1 };
        constexpr auto cell = Personnel::Entities::tbPersonnel / Cell{ 1, 1 };
        static_assert(!view::concepts::CanReferenceView<decltype(row)>);
        static_assert(!view::concepts::CanReferenceView<decltype(Personnel::Entities::tbPersonnel / Row{ 0 })>);
        static_assert(!refl::concepts::WritablePath<decltype(rank)>);
        static_assert(!refl::concepts::ReferenceablePath<decltype(cell.path)>);
        static_assert(std::same_as<decltype(rank.Get(table)), const std::wstring&>);
        const auto& value = rank.Get(table);
        assert(&value == &table.RowAt(1)[1] && &value == &cell.Read(table));
        assert(value == L"майор");

        // Проверяем выбор строки при построении транзакции.
        data::Personal author{};
        dt::Transfer transfer{ Personnel::Transfers::LoadAuthor(1) };
        transfer.Bind(Personnel::Entities::tbPersonnel, table).Bind(Personnel::Entities::objAuthor, author).Execute();
        assert(author.fullName == L"Петренко" && author.rank == L"майор" && author.taxId == L"00456");

        // Отсутствие третьей колонки откатывает первые две записи.
        const auto incomplete = excel::core::Table<std::wstring>::st_FromRows(
            { L"ПІБ", L"Звання" },
            { { L"Іваненко", L"солдат" } }
        );
        try {
            dt::Transfer invalid{ Personnel::Transfers::LoadAuthor(0) };
            invalid.Bind(Personnel::Entities::tbPersonnel, incomplete).Bind(Personnel::Entities::objAuthor, author).Execute();
            assert(false);
        } catch (const std::out_of_range&) {
            assert(author.fullName == L"Петренко" && author.rank == L"майор" && author.taxId == L"00456");
        }
        try {
            (Personnel::Entities::tbPersonnel / Cell{ 2, 0 }).Read(table);
            assert(false);
        } catch (const std::out_of_range&) {
        }
    }
}

int main() {
    unitoffice::personaleventsbuilder::core::definitions::tests::CheckQuery();
    unitoffice::personaleventsbuilder::core::definitions::tests::CheckPaths();
}