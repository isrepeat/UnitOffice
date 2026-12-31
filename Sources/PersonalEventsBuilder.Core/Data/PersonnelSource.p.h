#pragma once
#include <Windows.h>

#include <UnitOffice/Excel.Core/TableQuery.h>
#include <UnitOffice/Excel.Core/Workbook.h>

#include "../Definitions/Nodes/Personnel.p.h"

#include <string_view>
#include <stop_token>
#include <utility>
#include <memory>
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::data {
    struct PersonnelSource {
        using Table_t = excel::core::Table<std::wstring>;

        static std::shared_ptr<const Table_t> st_Load(const configuration::Configuration& configuration, std::stop_token stopToken) {
            const auto source = definitions::nodes::Personnel::Source::Resolve(
                configuration,
                definitions::nodes::Personnel::Source::Queries::load
            );
            auto table = excel::core::Workbook::st_Query(source.path, source.sql, {}, stopToken);
            if (stopToken.stop_requested()) {
                return {};
            }
            table.ColumnAt(definitions::nodes::Personnel::Source::Columns::fullName);
            return std::make_shared<const Table_t>(std::move(table));
        }

        static std::shared_ptr<const Table_t> st_Find(
            const Table_t& table,
            excel::core::Column column,
            std::wstring_view text,
            std::stop_token stopToken
        ) {
            // Для короткого или пустого запроса возвращаем только схему.
            constexpr auto whitespace = L" \r\n\t";
            const auto first = text.find_first_not_of(whitespace);
            text = first == text.npos ? std::wstring_view{} : text.substr(first, text.find_last_not_of(whitespace) - first + 1);
            std::vector<std::wstring> names;
            for (std::size_t i = 0; i < table.ColumnCount(); ++i) {
                names.push_back(table.ColumnAt(i).Metadata());
            }
            if (text.size() < 2 || text.size() > 255) {
                return std::make_shared<const Table_t>(Table_t::st_FromRows(std::move(names), {}));
            }

            // Ищем подстроку без учёта регистра, сохраняя порядок SQL-выборки.
            const auto indices = excel::core::TableQuery::Select(
                table,
                [&](auto row) {
                    const auto& value = row[column];
                    return !value.empty() && ::FindNLSStringEx(
                        LOCALE_NAME_USER_DEFAULT,
                        FIND_FROMSTART | NORM_IGNORECASE,
                        value.data(),
                        static_cast<int>(value.size()),
                        text.data(),
                        static_cast<int>(text.size()),
                        nullptr,
                        nullptr,
                        nullptr,
                        0
                    ) >= 0;
                },
                50,
                stopToken
            );

            // Копируем только найденные строки.
            std::vector<Table_t::Row_t> rows;
            for (const auto index : indices) {
                const auto row = table.RowAt(index);
                rows.emplace_back(row.begin(), row.end());
            }
            return std::make_shared<const Table_t>(Table_t::st_FromRows(std::move(names), std::move(rows)));
        }
    };
}