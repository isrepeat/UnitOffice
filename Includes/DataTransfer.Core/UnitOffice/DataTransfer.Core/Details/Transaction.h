#pragma once
#include "../TransactionTraits.h"

#include <functional>
#include <typeindex>
#include <utility>
#include <memory>
#include <vector>

namespace unitoffice::datatransfer::core::details {
    struct Transaction {
        Transaction() = default;
        Transaction(const Transaction&) = delete;
        Transaction& operator=(const Transaction&) = delete;

        ~Transaction() {
            for (auto it = this->rollbacks.rbegin(); it != this->rollbacks.rend(); ++it) {
                it->restore();
            }
        }

        template<class TObject>
        void Track(TObject& object) {
            using Traits_t = TransactionTraits<TObject>;
            using Snapshot_t = decltype(Traits_t::Save(object));
            static_assert(noexcept(Traits_t::Restore(object, std::declval<Snapshot_t&>())));

            // Один экземпляр может участвовать в нескольких ролях.
            for (const Entry& entry : this->rollbacks) {
                if (entry.address == std::addressof(object) && entry.type == typeid(TObject)) {
                    return;
                }
            }

            // Снимок должен попасть в журнал до первой записи.
            std::shared_ptr<Snapshot_t> snapshot = std::make_shared<Snapshot_t>(Traits_t::Save(object));
            this->rollbacks.push_back({
                std::addressof(object),
                typeid(TObject),
                [&object, snapshot]() noexcept { Traits_t::Restore(object, *snapshot); }
            });
        }

        void Commit() noexcept {
            this->rollbacks.clear();
        }

    private:
        struct Entry {
            const void* address;
            std::type_index type;
            std::function<void()> restore;
        };

        std::vector<Entry> rollbacks;
    };
}