#pragma once
#include <type_traits>
#include <utility>

namespace unitoffice::datatransfer::core {
    template<class TObject>
    struct TransactionTraits {
        static TObject Save(const TObject& object) {
            return object;
        }

        static void Restore(TObject& object, TObject& snapshot) noexcept {
            static_assert(std::is_nothrow_swappable_v<TObject>, "Provide TransactionTraits for this participant");
            using std::swap;
            swap(object, snapshot);
        }
    };
}