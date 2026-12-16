#pragma once
#include <UnitOffice/Reflaction.Core/Projections/IndexedProjection.h>
#include <UnitOffice/Excel.Core/TableSnapshotSet.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Candidates/Candidates.h"

#include <string_view>
#include <type_traits>
#include <functional>
#include <stop_token>
#include <algorithm>
#include <stdexcept>
#include <cstddef>
#include <utility>
#include <memory>
#include <string>
#include <vector>
#include <span>

namespace unitoffice::personaleventsbuilder::core {
    template<class TSchema>
    struct CandidateSourceSpec {
        const wchar_t* tableId;
        TSchema schema;
        std::wstring_view searchColumn;
    };

    class CandidateSource {
        using Table_t = excel::core::Table<std::wstring>;

    public:
        template<class TSchema, class TEnrich = std::nullptr_t>
        CandidateSource(
            const std::shared_ptr<const excel::core::TableSnapshotSet>& tableSnapshotSet,
            const CandidateSourceSpec<TSchema>& spec,
            std::wstring fileName,
            TEnrich enrich = {}
        )
            : fileName{ std::move(fileName) }
            , table{ tableSnapshotSet, &tableSnapshotSet->GetTable(spec.tableId) } {
            // Привязываем имена колонок один раз при загрузке снимка.
            using Object_t = typename TSchema::Root_t;
            const auto headers = CandidateSource::st_Headers(*this->table);
            reflaction::core::projections::IndexedProjection<Object_t, std::wstring> projection{ spec.schema, headers };
            if (!projection.CanRead()) {
                throw std::invalid_argument("Read-only candidate field");
            }
            const auto names = spec.schema.Names();
            const auto found = std::ranges::find(names, spec.searchColumn);
            if (found == names.end()) {
                throw std::invalid_argument("Unknown search column");
            }
            this->searchIndex = projection.Index(static_cast<std::size_t>(found - names.begin()));

            // Создаём предметные объекты только для найденных строк.
            this->read = [projection = std::move(projection), enrich = std::move(enrich)](
                const Table_t& table,
                std::span<const std::size_t> indices,
                std::stop_token stopToken
            ) -> Candidates_t {
                std::vector<Object_t> objects;
                objects.reserve(indices.size());
                for (const auto index : indices) {
                    if (stopToken.stop_requested()) {
                        return {};
                    }
                    objects.emplace_back(projection.Read(table.RowAt(index)));
                    if constexpr (!std::is_same_v<TEnrich, std::nullptr_t>) {
                        enrich(objects.back());
                    }
                }
                return objects;
            };
        }

        Candidates_t Find(std::wstring_view text, std::stop_token stopToken) const;

        const std::wstring fileName;

    private:
        static std::vector<std::wstring_view> st_Headers(const Table_t& table);

        // Совместное владение снимком сохраняет и таблицу, и строки справочников падежей.
        std::shared_ptr<const Table_t> table;
        std::size_t searchIndex{};
        std::function<Candidates_t(const Table_t&, std::span<const std::size_t>, std::stop_token)> read;
    };
}