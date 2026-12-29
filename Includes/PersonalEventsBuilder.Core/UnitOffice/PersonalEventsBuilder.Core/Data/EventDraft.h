#pragma once
#include <UniversalDevKit/Helpers/Event/Signal.h>

#include "EventData.h"

#include <type_traits>
#include <optional>
#include <cstddef>
#include <utility>
#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core::data {
    class EventDraft final {
    public:
        using ChangedFn_t = universaldevkit::helpers::event::Signal<void()>;
        using SubscriptionToken_t = std::shared_ptr<universaldevkit::helpers::event::ISubscriptionToken>;

        explicit EventDraft(EventData eventData = {})
            : eventData{ std::move(eventData) } {
        }

        const EventData& GetData() const noexcept {
            return this->eventData;
        }

        template<typename TValue>
        const std::wstring& Get(const TValue& path, std::optional<std::size_t> index) const {
            const auto accessor = path.Bind(st_Resolve<TValue>(this->eventData, index));
            static_assert(std::is_same_v<decltype(accessor.Get()), const std::wstring&>);
            return accessor.Get();
        }

        template<typename TValue>
        bool Set(const TValue& path, std::optional<std::size_t> index, const std::wstring& value) {
            auto accessor = path.Bind(st_Resolve<TValue>(this->eventData, index));
            auto& target = accessor.Ref();
            if (target == value) {
                return false;
            }

            // Ручной ввод имени отменяет выбор рапортующего. Склонения вычисляются на снимке.
            if (!accessor.CanWrite() || !accessor.Set(value)) {
                return false;
            }
            auto& author = this->eventData.report.author;
            if (&target == &author.fullName.nominative) {
                author.taxId.clear();
                author.positionTitle = {};
            }
            this->changed.Invoke();
            return true;
        }

        template<typename TEditFn>
        void Edit(TEditFn editFn) {
            // Перенос публикуется целиком и только после успешного выполнения.
            auto next = this->eventData;
            editFn(next);
            if (next != this->eventData) {
                this->eventData = std::move(next);
                this->changed.Invoke();
            }
        }

        [[nodiscard]] SubscriptionToken_t Subscribe(const ChangedFn_t::HandlerFunc_t& handlerFn) {
            return this->changed.Subscribe(handlerFn);
        }

    private:
        // После групповой записи или роста коллекции адрес документа может измениться.
        template<typename TValue, typename TData>
        static auto& st_Resolve(TData& eventData, std::optional<std::size_t> index) {
            if constexpr (std::is_same_v<typename TValue::Object_t, Document>) {
                return index ? eventData.documents.at(*index) : eventData.primaryDocument;
            } else {
                return eventData;
            }
        }

        EventData eventData;
        ChangedFn_t changed;
    };
}