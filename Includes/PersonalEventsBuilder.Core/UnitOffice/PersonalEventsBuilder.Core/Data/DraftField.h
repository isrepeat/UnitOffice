#pragma once
#include "EventDraft.h"

#include <optional>
#include <cstddef>
#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core::data {
    struct DraftField {
        std::optional<std::size_t> index;
        std::shared_ptr<EventDraft> eventDraft;
    };

    // Путь к полю учитывает правила изменения черновика и экземпляр документа.
    template<typename TValue>
    struct DraftFieldPath {
        using Value_t = std::wstring;

        TValue value;

        const Value_t& Get(const DraftField& draftField) const {
            return draftField.eventDraft->Get(this->value, draftField.index);
        }

        bool Set(DraftField& draftField, const Value_t& value) const {
            return draftField.eventDraft->Set(this->value, draftField.index, value);
        }
    };
}