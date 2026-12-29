#pragma once
#include <UniversalDevKit/Helpers/Event/Signal.h>

#include "../Enums/ValueId.h"

#include <unordered_map>
#include <string_view>
#include <utility>
#include <memory>
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::data {
    using Values_t = std::unordered_map<enums::ValueId, std::wstring>;

    struct EventValues {
        Values_t mapValueIdToValue;
        Values_t mapValueIdToDocumentValue;
        std::vector<Values_t> documents;
    };

    class ValueStore final {
    public:
        using ChangedFn_t = universaldevkit::helpers::event::Signal<void()>;
        using SubscriptionToken_t = std::shared_ptr<universaldevkit::helpers::event::ISubscriptionToken>;

        explicit ValueStore(Values_t mapValueIdToValue = {})
            : mapValueIdToValue{ std::move(mapValueIdToValue) } {
        }

        //
        // Api
        //
        const Values_t& GetValues() const noexcept {
            return this->mapValueIdToValue;
        }

        const std::wstring& Get(enums::ValueId valueId) const {
            static const std::wstring empty;
            const auto found = this->mapValueIdToValue.find(valueId);
            return found == this->mapValueIdToValue.end() ? empty : found->second;
        }

        bool Set(enums::ValueId valueId, std::wstring_view value) {
            if (this->Get(valueId) == value) {
                return false;
            }
            Values_t mapValueIdToChange{
                { valueId, std::wstring{ value } },
            };

            // Ручной ввод ФИО отменяет привязку к выбранному рапортующему.
            if (valueId == enums::ValueId::ReportAuthorName) {
                mapValueIdToChange[enums::ValueId::ReportAuthorTaxId].clear();
                mapValueIdToChange[enums::ValueId::ReportAuthorPositionTitle].clear();
            }
            return this->Apply(mapValueIdToChange);
        }

        bool Apply(const Values_t& mapValueIdToChange) {
            // До первого уведомления публикуем все значения выбранной строки.
            auto mapValueIdToNextValue = this->mapValueIdToValue;
            std::vector<enums::ValueId> changed;
            for (const auto& [id, value] : mapValueIdToChange) {
                if (this->Get(id) != value) {
                    mapValueIdToNextValue.insert_or_assign(id, value);
                    changed.push_back(id);
                }
            }
            if (changed.empty()) {
                return false;
            }

            this->mapValueIdToValue.swap(mapValueIdToNextValue);
            for (const auto id : changed) {
                const auto it = this->mapValueIdToSignal.find(id);
                if (it != this->mapValueIdToSignal.end()) {
                    it->second.Invoke();
                }
            }
            this->changed.Invoke();
            return true;
        }

        [[nodiscard]] SubscriptionToken_t Subscribe(enums::ValueId valueId, const ChangedFn_t::HandlerFunc_t& handlerFn) {
            return this->mapValueIdToSignal[valueId].Subscribe(handlerFn);
        }

        [[nodiscard]] SubscriptionToken_t Subscribe(const ChangedFn_t::HandlerFunc_t& handlerFn) {
            return this->changed.Subscribe(handlerFn);
        }

    private:
        Values_t mapValueIdToValue;

        ChangedFn_t changed;
        std::unordered_map<enums::ValueId, ChangedFn_t> mapValueIdToSignal;
    };
}