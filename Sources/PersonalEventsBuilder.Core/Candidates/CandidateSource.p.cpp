#include "CandidateSource.p.h"

#include <Windows.h>

#include <UnitOffice/Excel.Core/TableQuery.h>

#ifndef UNITOFFICE_PEB_SIMULATE_SLOW_SEARCH
#define UNITOFFICE_PEB_SIMULATE_SLOW_SEARCH 0
#endif

#if UNITOFFICE_PEB_SIMULATE_SLOW_SEARCH
#include <condition_variable>
#include <chrono>
#include <mutex>
#endif

namespace unitoffice::personaleventsbuilder::core {
    std::vector<std::wstring_view> CandidateSource::st_Headers(const Table_t& table) {
        std::vector<std::wstring_view> headers;
        headers.reserve(table.ColumnCount());
        for (std::size_t index = 0; index < table.ColumnCount(); ++index) {
            headers.push_back(table.ColumnAt(index).Metadata());
        }
        return headers;
    }

    Candidates_t CandidateSource::Find(std::wstring_view column, std::wstring_view text, std::stop_token stopToken) const {
        // Убираем пробелы по краям и проверяем длину запроса.
        constexpr auto whitespace = L" \r\n\t";
        const auto first = text.find_first_not_of(whitespace);
        if (first == std::wstring_view::npos) {
            return {};
        }
        const auto length = text.find_last_not_of(whitespace) - first + 1;
        if (length < 2 || length > 255) {
            return {};
        }

#if UNITOFFICE_PEB_SIMULATE_SLOW_SEARCH
        const auto started = std::chrono::steady_clock::now();
#endif

        // Сохраняем порядок строк, заданный запросом источника.
        const auto found = this->indices.find(column);
        if (found == this->indices.end()) {
            throw std::invalid_argument("Unknown search column");
        }
        const auto indices = excel::core::TableQuery::Select(
            *this->table,
            [&](auto row) {
                const auto& value = row[found->second];
                return !value.empty() && ::FindNLSStringEx(
                    LOCALE_NAME_USER_DEFAULT,
                    FIND_FROMSTART | NORM_IGNORECASE,
                    value.data(),
                    static_cast<int>(value.size()),
                    text.data() + first,
                    static_cast<int>(length),
                    nullptr,
                    nullptr,
                    nullptr,
                    0
                ) >= 0;
            },
            50,
            stopToken
        );

#if UNITOFFICE_PEB_SIMULATE_SLOW_SEARCH
        // Временно для проверки отмены: увеличиваем общее время поиска втрое.
        const auto elapsed = std::chrono::steady_clock::now() - started;
        std::mutex mutex;
        std::unique_lock lock{ mutex };
        std::condition_variable_any delay;
        delay.wait_until(
            lock,
            stopToken,
            started + elapsed * 3,
            [] {
                return false;
            }
        );
        if (stopToken.stop_requested()) {
            return {};
        }
#endif
        return stopToken.stop_requested() ? Candidates_t{} : this->read(*this->table, indices, stopToken);
    }
}