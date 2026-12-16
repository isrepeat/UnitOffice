#pragma once
#include <UnitOffice/Excel.Core/TableSnapshotSet.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Model/DeclinableText.h"

#include "SourceDescription.p.h"

#include <unordered_map>
#include <string_view>
#include <stdexcept>
#include <array>

namespace unitoffice::personaleventsbuilder::core {
    class DeclensionLookup {
    public:
        explicit DeclensionLookup(const excel::core::Table<std::wstring>& table) {
            if (table.ColumnCount() != 4) {
                throw std::invalid_argument("Expected a key and three grammatical forms");
            }

            // Запросы справочников возвращают ключ и падежи в одинаковом порядке.
            for (std::size_t index = 0; index < table.RowCount(); ++index) {
                const auto row = table.RowAt(index);
                if (row[0].empty()) {
                    continue;
                }
                const std::array<std::wstring_view, 3> forms{
                    row[1],
                    row[2],
                    row[3]
                };
                auto [it, inserted] = this->rows.try_emplace(row[0], forms);
                // Не выбираем произвольную запись при конфликте форм одного ключа.
                if (!inserted && it->second != forms) {
                    it->second = {};
                }
            }
        }

        void Apply(std::wstring_view key, model::DeclinableText& declinableText) const {
            const auto it = this->rows.find(key);
            if (it != this->rows.end() && !declinableText.nominative.empty()) {
                declinableText.genitive = it->second[0];
                declinableText.dative = it->second[1];
                declinableText.accusative = it->second[2];
            }
        }

    private:
        // Снимок удерживается источником до завершения всех запросов.
        std::unordered_map<std::wstring_view, std::array<std::wstring_view, 3>> rows;
    };

    template<class TKey, class TTarget>
    auto PrepareTransform(const excel::core::TableSnapshotSet& snapshot, const DeclensionSpec<TKey, TTarget>& spec) {
        return [
            lookup = DeclensionLookup{ snapshot.GetTable(spec.table.id) },
            key = refl::Path{ spec.key },
            target = refl::Path{ spec.target }
        ](auto& object) {
            lookup.Apply(key.Get(object), target.Get(object));
        };
    }
}