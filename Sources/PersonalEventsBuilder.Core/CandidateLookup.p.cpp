#include "CandidateLookup.p.h"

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
    std::vector<CandidateRecord> CandidateLookup::st_Find(
        const LookupTable& lookupTable,
        const std::wstring& text,
        std::stop_token stopToken
    ) {
        // Убираем пробелы по краям и проверяем длину запроса.
        constexpr auto whitespace = L" \r\n\t";
        const auto first = text.find_first_not_of(whitespace);
        if (first == std::wstring::npos) {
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
        const auto indices = excel::core::TableQuery::Select(
            lookupTable.GetTable(),
            [&](auto row) {
                const auto& value = lookupTable.GetFullName(row);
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

        std::vector<CandidateRecord> candidates;
        candidates.reserve(indices.size());
        for (const auto index : indices) {
            candidates.push_back(lookupTable.GetCandidate(index));
        }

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
        return candidates;
    }
}