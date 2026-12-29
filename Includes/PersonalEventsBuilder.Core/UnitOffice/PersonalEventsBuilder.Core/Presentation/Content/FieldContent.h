#pragma once
#include <UnitOffice/Reflaction.Core/IAccessor.h>

#include "../../Enums/Placement.h"
#include "../../Enums/RegionId.h"
#include "../../Data/DraftField.h"

#include <string_view>
#include <type_traits>
#include <stdexcept>
#include <optional>
#include <cstddef>
#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::content {
    class FieldContent final {
    public:
        using Accessor_t = reflaction::core::IAccessor<std::wstring>;

        struct Description {
            bool isReadOnly;
            const wchar_t* caption;
            enums::RegionId regionId;
        };

        template<typename TDesc>
        FieldContent(const TDesc& desc, enums::Placement placement)
            : description{ desc.isReadOnly, desc.caption, desc.regionId }
            , placement{ placement } {
            using Value_t = decltype(desc.value);
            if constexpr (!std::is_same_v<Value_t, std::nullptr_t>) {
                this->accessor = reflaction::core::Erase(
                    reflaction::core::Bind(this->draftField, data::DraftFieldPath{ desc.value })
                );
            }
        }

        // Accessor ссылается на draftField внутри этого экземпляра.
        FieldContent(const FieldContent&) = delete;
        FieldContent& operator=(const FieldContent&) = delete;

        const Description& GetDesc() const noexcept {
            return this->description;
        }

        enums::Placement GetPlacement() const noexcept {
            return this->placement;
        }

        const std::wstring& GetValue() const {
            static const std::wstring empty;
            return this->accessor && this->draftField.eventDraft ? this->accessor->Get() : empty;
        }

        void Bind(const std::shared_ptr<data::EventDraft>& eventDraft, std::optional<std::size_t> index = {}) {
            this->draftField = { index, eventDraft };
        }

        [[nodiscard]] data::EventDraft::SubscriptionToken_t SubscribeValueChanged(
            const data::EventDraft::ChangedFn_t::HandlerFunc_t& handlerFn
        ) {
            if (!this->draftField.eventDraft || !this->accessor) {
                throw std::logic_error("Unbound field");
            }
            // Signal копирует обработчики при вызове. Снимок значения общий для всех копий подписки.
            return this->draftField.eventDraft->Subscribe([
                weak = std::weak_ptr{ this->accessor },
                previous = std::make_shared<std::wstring>(this->GetValue()),
                handlerFn
            ] {
                if (const auto currentAccessor = weak.lock()) {
                    const auto& current = currentAccessor->Get();
                    if (*previous != current) {
                        *previous = current;
                        handlerFn();
                    }
                }
            });
        }

        bool SetValue(std::wstring_view newValue) {
            if (this->GetValue() == newValue) {
                return false;
            }
            if (this->description.isReadOnly || !this->draftField.eventDraft || !this->accessor) {
                throw std::logic_error("Field is read-only or unbound");
            }
            return this->accessor->Set(std::wstring{ newValue });
        }

    private:
        Description description;
        enums::Placement placement;

        data::DraftField draftField;
        std::shared_ptr<Accessor_t> accessor;
    };
}