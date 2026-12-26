#pragma once
#include <UnitOffice/Excel.Core/Workbook.h>

#include "../Configuration/Configuration.p.h"
#include "../Definitions/Hospitals.p.h"
#include "../Definitions/Personnel.p.h"
#include "../Definitions/Positions.p.h"
#include "../Definitions/Names.p.h"
#include "../Definitions/Ranks.p.h"

#include "DeclinableText.p.h"
#include "Personal.p.h"
#include "Hospital.p.h"

#include <unordered_map>
#include <stop_token>
#include <stdexcept>
#include <optional>
#include <utility>
#include <string>

namespace unitoffice::personaleventsbuilder::core::data {
    class Declensions {
    private:
        using Table_t = excel::core::Table<std::wstring>;
        using Forms_t = std::unordered_map<std::wstring, DeclinableText>;

    public:
        Declensions(const configuration::Configuration& configuration, const Table_t& personnel, std::stop_token stopToken) {
            // Справочники необязательны. При отсутствии формы остаётся исходный текст.
            this->mapTaxIdToName = st_Load<definitions::Names>(configuration, stopToken);
            this->mapRankToRank = st_Load<definitions::Ranks>(configuration, stopToken);
            this->mapCodeToPosition = st_Load<definitions::Positions>(configuration, stopToken);
            this->mapNameToHospital = st_Load<definitions::Hospitals>(configuration, stopToken);

            // Связываем справочные формы с исходными значениями, чтобы ручная правка сохранялась.
            using Columns_t = definitions::Personnel::Source::Columns;
            for (std::size_t index = 0; index < personnel.RowCount() && !stopToken.stop_requested(); ++index) {
                const auto row = personnel.RowAt(index);
                const auto& taxId = row[Columns_t::taxId];
                const auto& name = row[Columns_t::fullName];
                const auto [it, inserted] = this->mapNameToTaxId.try_emplace(name, taxId);
                if (!inserted && it->second != taxId) {
                    it->second.clear();
                }
                st_Associate(this->mapTaxIdToName, taxId, name);
                st_Associate(this->mapCodeToPosition, row[Columns_t::positionCode], row[Columns_t::position]);
            }
        }

        //
        // Api
        //
        void Apply(Personal& personal) const {
            auto taxId = personal.taxId;
            if (taxId.empty()) {
                const auto it = this->mapNameToTaxId.find(personal.fullName.nominative);
                if (it != this->mapNameToTaxId.end()) {
                    taxId = it->second;
                }
            }
            st_Apply(this->mapTaxIdToName, taxId, personal.fullName);
            st_Apply(this->mapRankToRank, personal.rank.nominative, personal.rank);
            st_Apply(this->mapCodeToPosition, personal.positionCode, personal.positionTitle);
        }

        void Apply(Hospital& hospital) const {
            st_Apply(this->mapNameToHospital, hospital.name.nominative, hospital.name);
        }

    private:
        template<class TDefinition>
        static Forms_t st_Load(const configuration::Configuration& configuration, std::stop_token stopToken) {
            if (stopToken.stop_requested()) {
                return {};
            }

            const auto table = st_ReadTable(TDefinition::source, configuration, stopToken);
            if (!table || stopToken.stop_requested()) {
                return {};
            }
            return st_Index<TDefinition>(*table, stopToken);
        }

        template<class TQuery>
        static std::optional<Table_t> st_ReadTable(
            const definitions::DeclensionSource<TQuery>& declensionSource,
            const configuration::Configuration& configuration,
            std::stop_token stopToken
        ) {
            // Необязательный справочник может отсутствовать в конфигурации или в самой книге.
            try {
                const auto source = declensionSource.Resolve(configuration);
                return excel::core::Workbook::st_Query(source.path, source.sql, {}, stopToken);
            } catch (const std::out_of_range&) {
                return std::nullopt;
            } catch (const std::runtime_error&) {
                return std::nullopt;
            }
        }

        template<class TDefinition>
        static Forms_t st_Index(const Table_t& table, std::stop_token stopToken) {
            using Entities_t = definitions::Declension::Entities;
            datatransfer::core::Transfer transfer{ TDefinition::transfer };
            Forms_t mapKeyToForms;
            for (std::size_t index = 0; index < table.RowCount() && !stopToken.stop_requested(); ++index) {
                const auto row = table.RowAt(index);
                const auto& key = row[TDefinition::source.key];
                if (key.empty()) {
                    continue;
                }

                // Читаем падежи по декларации конкретного справочника.
                DeclinableText declinableText;
                transfer.Bind(Entities_t::row, row);
                transfer.Bind(Entities_t::forms, declinableText);
                transfer.Execute();

                // При конфликте одного ключа не выбираем произвольный вариант.
                const auto [it, inserted] = mapKeyToForms.try_emplace(key, declinableText);
                if (!inserted && it->second != declinableText) {
                    it->second = {};
                }
            }
            return mapKeyToForms;
        }

        static void st_Associate(Forms_t& mapKeyToForms, const std::wstring& key, const std::wstring& value) {
            const auto it = mapKeyToForms.find(key);
            if (it == mapKeyToForms.end()) {
                return;
            }
            auto& text = it->second;
            if (text.nominative.empty()) {
                text.nominative = value;
            } else if (text.nominative != value) {
                mapKeyToForms.erase(it);
            }
        }

        static void st_Apply(const Forms_t& mapKeyToForms, const std::wstring& key, DeclinableText& declinableText) {
            const auto it = mapKeyToForms.find(key);
            if (it != mapKeyToForms.end() && !declinableText.nominative.empty() && it->second.nominative == declinableText.nominative) {
                declinableText = it->second;
            }
        }

    private:
        Forms_t mapRankToRank;
        Forms_t mapTaxIdToName;
        Forms_t mapCodeToPosition;
        Forms_t mapNameToHospital;
        std::unordered_map<std::wstring, std::wstring> mapNameToTaxId;
    };
}