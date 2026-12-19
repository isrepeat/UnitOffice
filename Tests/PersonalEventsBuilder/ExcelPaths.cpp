#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Personnel.p.h"

#include <stdexcept>
#include <concepts>
#include <cassert>
#include <string>
#include <span>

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
struct refl::PathTraits<std::span<const std::wstring>, view::Self> {
    using Value_t = std::span<const std::wstring>;

    static const Value_t& Get(const Value_t& row, view::Self) {
        return row;
    }
};

namespace unitoffice::personaleventsbuilder::core::definitions::tests {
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
    unitoffice::personaleventsbuilder::core::definitions::tests::CheckPaths();
}