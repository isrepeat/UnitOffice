#pragma once
#include "../Schema.h"

#include <functional>
#include <ranges>

namespace unitoffice::reflaction::core::collections {
    template<class T, class TObject, class TSchema>
    consteval Field<Path<T TObject::*>, TSchema, true> collection(std::wstring_view name, T TObject::* member, TSchema schema) {
        using Range_t = typename details::Value_t<T>::Type_t;
        static_assert(std::ranges::forward_range<const Range_t>);
        static_assert(std::is_same_v<std::ranges::range_reference_t<const Range_t>, const typename TSchema::Root_t&>);
        return { name, Path{ member }, schema };
    }

    template<class TRoot, class TItem>
    class CollectionBinding {
    public:
        using VisitFn_t = std::function<void(const TItem&)>;
        using ForEachFn_t = std::function<bool(const TRoot&, const VisitFn_t&)>;

        explicit CollectionBinding(ForEachFn_t forEachFn)
            : forEachFn{ std::move(forEachFn) } {
        }

        //
        // Api
        //
        bool ForEach(const TRoot& root, const VisitFn_t& visitFn) const {
            return this->forEachFn(root, visitFn);
        }

    private:
        ForEachFn_t forEachFn;
    };

    template<class TItem, class TRoot, class... TFields>
    std::variant<CollectionBinding<TRoot, TItem>, BindingError> ResolveCollection(
        const Schema<TRoot, TFields...>& schema,
        std::wstring_view path
    ) {
        using Binding_t = CollectionBinding<TRoot, TItem>;
        std::optional<Binding_t> binding;
        BindingError error{ BindingErrorCode::NotCollection, std::wstring{ path }, 0, typeid(TItem), {}, {} };

        // Тип элемента и путь фиксируются при разрешении имени.
        auto failure = schema.VisitPath(path, [&]<class TField>(const TField& field, [[maybe_unused]] const auto& parent, std::size_t segment) {
            error.segment = segment;
            error.actualType = typeid(typename TField::Value_t);
            if constexpr (TField::collection) {
                using Item_t = typename decltype(field.schema)::Root_t;
                if constexpr (std::is_same_v<Item_t, TItem>) {
                    binding.emplace([access = details::Access{ parent, field.path }](const TRoot& root, const typename Binding_t::VisitFn_t& visitFn) {
                        const auto* items = access(root);
                        if (!items) {
                            return false;
                        }
                        for (const auto& item : *items) {
                            visitFn(item);
                        }
                        return true;
                    });
                } else {
                    error.actualType = typeid(Item_t);
                    error.code = BindingErrorCode::TypeMismatch;
                }
            }
        });
        if (failure) {
            failure->expectedType = typeid(TItem);
            return std::move(*failure);
        }
        if (binding) {
            return std::move(*binding);
        }
        return error;
    }
}