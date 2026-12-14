#include "PersonnelLookup.p.h"

#include <UnitOffice/Excel.Core/Workbook.h>

#ifndef UNITOFFICE_PEB_SIMULATE_SLOW_SEARCH
#define UNITOFFICE_PEB_SIMULATE_SLOW_SEARCH 1
#endif

#if UNITOFFICE_PEB_SIMULATE_SLOW_SEARCH
#include <condition_variable>
#include <chrono>
#include <mutex>
#endif
#include <array>

namespace unitoffice::personaleventsbuilder::core {
    bool PersonnelLookup::Matches(const model::EventDraft& eventDraft, const std::wstring& field) noexcept {
        return &field == &eventDraft.person.fullName;
    }

    std::wstring CandidateRecord::* PersonnelLookup::Column(const model::EventDraft& eventDraft, const std::wstring& field) noexcept {
        struct Mapping {
            std::wstring model::Person::*target;
            std::wstring CandidateRecord::*source;
        };
        static constexpr Mapping mappings[] = {
            { &model::Person::fullName, &CandidateRecord::name },
            { &model::Person::rank, &CandidateRecord::rank },
            { &model::Person::taxId, &CandidateRecord::taxId },
            { &model::Person::positionCode, &CandidateRecord::positionCode },
            { &model::Person::positionTitle, &CandidateRecord::positionTitle },
        };

        // Одинаковый текст у разных участников события не делает их поля общими.
        for (const auto& [target, source] : mappings) {
            if (&field == &(eventDraft.person.*target)) {
                return source;
            }
        }
        return nullptr;
    }

    std::vector<CandidateRecord> PersonnelLookup::Find(const std::wstring& path, const std::wstring& text, std::stop_token stopToken) {
        // Профиль Personnel из VBA ограничивает длину поискового запроса снизу.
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

        // InStr воспринимает символы шаблонов как обычный текст.
        const std::array parameters{ text.substr(first, length) };
        const auto table = excel::core::Workbook::st_Query(
            path,
            L"SELECT TOP 50 [Прізвище, ім’я, по батькові], [Військове звання фактично], [ІПН], [Код посади], [Посада] "
            L"FROM [ОС$] WHERE InStr(1, [Прізвище, ім’я, по батькові], ?, 1) > 0 "
            L"ORDER BY [Прізвище, ім’я, по батькові], [ІПН]",
            parameters,
            stopToken
        );

        // При совпадении ключей сортировки ACE может вернуть больше строк, чем задано в TOP.
        std::vector<CandidateRecord> candidates;
        for (std::size_t index = 0; index < table.RowCount() && index < 50; ++index) {
            const auto row = table.RowAt(index);
            candidates.push_back({
                .name = row[0],
                .rank = row[1],
                .taxId = row[2],
                .positionCode = row[3],
                .positionTitle = row[4],
            });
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