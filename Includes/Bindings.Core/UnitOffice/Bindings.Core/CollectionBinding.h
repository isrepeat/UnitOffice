#pragma once
#include <type_traits>
#include <functional>
#include <memory>

namespace unitoffice::bindings::core {
    template<class TRoot, class TItem>
    class CollectionBinding {
    private:
        using Visit_t = void (*)(void*, const TItem&);

    public:
        template<class TGetter>
        explicit constexpr CollectionBinding(TGetter)
            : visit{ [](const TRoot& root, void* context, Visit_t callback) {
                const auto* items = TGetter{}(root);
                if (!items) {
                    return false;
                }
                for (const auto& item : *items) {
                    callback(context, item);
                }
                return true;
            } } {
            static_assert(std::is_empty_v<TGetter>);
        }

        // Отсутствующая коллекция возвращает false, существующая пустая — true.
        template<class TVisitor>
        bool ForEach(const TRoot& root, TVisitor&& visitor) const {
            auto invoke = [&](const TItem& item) {
                std::invoke(visitor, item);
            };
            return this->visit(
                root,
                std::addressof(invoke),
                [](void* context, const TItem& item) {
                    (*static_cast<decltype(invoke)*>(context))(item);
                }
            );
        }

        template<class TVisitor>
        bool ForEach(const TRoot&&, TVisitor&&) const = delete;

    private:
        bool (*visit)(const TRoot&, void*, Visit_t);
    };
}