#include "PersonnelLookup.p.h"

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

    std::vector<CandidateRecord> PersonnelLookup::Find(
        const PersonnelTable& personnelTable,
        const std::wstring& text,
        std::stop_token stopToken
    ) {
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

        // При загрузке ACE уже упорядочил строки по ФИО и ІПН.
        const auto indices = excel::core::TableQuery::Select(
            personnelTable.GetTable(),
            [&](auto row) {
                const auto& name = personnelTable.GetFullName(row);
                return !name.empty() && ::FindNLSStringEx(
                    LOCALE_NAME_USER_DEFAULT,
                    FIND_FROMSTART | NORM_IGNORECASE,
                    name.data(),
                    static_cast<int>(name.size()),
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
            candidates.push_back(personnelTable.GetCandidate(index));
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