#pragma once
#include <UnitOffice/Reflaction.Core/Projections/IndexedProjection.h>
#include <UnitOffice/Excel.Core/TableSnapshotSet.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Candidates/Candidates.h"

#include "../DataSources/DeclensionLookup.p.h"

#include <string_view>
#include <functional>
#include <stop_token>
#include <stdexcept>
#include <cstddef>
#include <utility>
#include <memory>
#include <string>
#include <vector>
#include <tuple>
#include <span>
#include <map>

namespace unitoffice::personaleventsbuilder::core {
    class CandidateSource {
        using Table_t = excel::core::Table<std::wstring>;

    public:
        template<class TSchema, class TTransforms>
        CandidateSource(
            const std::shared_ptr<const excel::core::TableSnapshotSet>& tableSnapshotSet,
            const CandidateSourceSpec<TSchema, TTransforms>& spec,
            std::wstring fileName
        )
            : fileName{ std::move(fileName) }
            , table{ tableSnapshotSet, &tableSnapshotSet->GetTable(spec.id) } {
            // Привязываем имена колонок один раз при загрузке снимка.
            using Object_t = typename TSchema::Root_t;
            const auto headers = CandidateSource::st_Headers(*this->table);
            reflaction::core::projections::IndexedProjection<Object_t, std::wstring> projection{ spec.schema, headers };
            if (!projection.CanRead()) {
                throw std::invalid_argument("Read-only candidate field");
            }
            const auto names = spec.schema.Names();
            for (std::size_t i = 0; i < names.size(); ++i) {
                this->indices.emplace(std::wstring{ names[i] }, projection.Index(i));
            }

            // Готовим индексы дополнительных справочников один раз на снимок.
            auto transforms = std::apply([&](const auto&... transform) {
                return std::tuple{ PrepareTransform(*tableSnapshotSet, transform)... };
            }, spec.transforms);

            // Создаём предметные объекты только для найденных строк.
            this->read = [projection = std::move(projection), transforms = std::move(transforms)](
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
                    std::apply([&](const auto&... transform) {
                        (transform(objects.back()), ...);
                    }, transforms);
                }
                return objects;
            };
        }

        Candidates_t Find(std::wstring_view column, std::wstring_view text, std::stop_token stopToken) const;

        const std::wstring fileName;

    private:
        static std::vector<std::wstring_view> st_Headers(const Table_t& table);

        // Совместное владение снимком сохраняет и таблицу, и строки справочников падежей.
        std::shared_ptr<const Table_t> table;
        std::map<std::wstring, std::size_t, std::less<>> indices;
        std::function<Candidates_t(const Table_t&, std::span<const std::size_t>, std::stop_token)> read;
    };
}