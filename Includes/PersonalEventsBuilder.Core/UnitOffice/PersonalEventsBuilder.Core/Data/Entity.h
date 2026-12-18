#pragma once
#include "EntityDesc.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core::data {
    template<class TObject>
    class Entity {
    public:
        explicit Entity(const EntityDesc<TObject>& entityDesc, TObject data = {})
            : entityDesc{ entityDesc }
            , data{ std::move(data) } {
        }

        Entity(const EntityDesc<TObject>&&, TObject = {}) = delete;

        const EntityDesc<TObject>& GetTransferDesc() const noexcept {
            return this->entityDesc;
        }

        TObject& GetData() & noexcept {
            return this->data;
        }

        const TObject& GetData() const & noexcept {
            return this->data;
        }

    private:
        const EntityDesc<TObject>& entityDesc;
        TObject data;
    };
}