#pragma once
#include <UnitOffice/Excel.Core/TableSnapshotSet.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Model/Person.h"

#include <unordered_map>
#include <string_view>
#include <stdexcept>
#include <array>

namespace unitoffice::personaleventsbuilder::core {
    class PersonnelForms {
        class FormsIndex {
        public:
            explicit FormsIndex(const excel::core::Table<std::wstring>& table) {
                if (table.ColumnCount() != 4) {
                    throw std::invalid_argument("Expected a key and three grammatical forms");
                }

                // Все три запроса возвращают ключ и падежи в одинаковом порядке.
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

    public:
        explicit PersonnelForms(const excel::core::TableSnapshotSet& tableSnapshotSet)
            : names{ tableSnapshotSet.GetTable(L"Names") }
            , ranks{ tableSnapshotSet.GetTable(L"Ranks") }
            , positions{ tableSnapshotSet.GetTable(L"Positions") } {
        }

        void operator()(model::Person& person) const {
            this->names.Apply(person.taxId, person.fullName);
            this->ranks.Apply(person.rank.nominative, person.rank);
            this->positions.Apply(person.positionCode, person.positionTitle);
        }

    private:
        FormsIndex names;
        FormsIndex ranks;
        FormsIndex positions;
    };
}