#pragma once
#include "BindingError.h"
#include "Accessor.h"
#include "Binding.h"

namespace unitoffice::reflaction::core {
    template<class TRoot, class TValue>
    using Resolution_t = std::variant<Binding<TRoot, TValue>, BindingError>;

    namespace details {
        struct Identity {
            static constexpr bool optional = false;

            template<class T>
            T* operator()(T& root) const {
                return std::addressof(root);
            }
        };

        // Цепочка хранит пути по значению и не удерживает экземпляр модели.
        template<class TParent, class TPath>
        struct Access {
            using Member_t = Value_t<typename TPath::Value_t>;
            static constexpr bool optional = TParent::optional || Member_t::optional;

            TParent parent;
            TPath path;

            template<class T>
            auto operator()(T& root) const {
                auto* owner = this->parent(root);
                using Pointer_t = decltype(std::addressof(this->path.Get(*owner)));
                if constexpr (Member_t::optional) {
                    using ItemPointer_t = decltype(std::addressof(*this->path.Get(*owner)));
                    if (owner) {
                        auto& item = this->path.Get(*owner);
                        if (item) {
                            return std::addressof(*item);
                        }
                    }
                    return ItemPointer_t{};
                } else {
                    return owner ? std::addressof(this->path.Get(*owner)) : Pointer_t{};
                }
            }
        };

        template<class TRoot, class TValue>
        struct Resolver {
            using Target_t = Binding<TRoot, TValue>;
            using Requested_t = Value_t<TValue>;
            std::wstring_view path;

            template<class TField, class TParent>
            Resolution_t<TRoot, TValue> Bind(const TField& field, TParent parent, std::size_t segment) const {
                using Member_t = Value_t<typename TField::Value_t>;
                using Type_t = typename Member_t::Type_t;
                auto error = [&](BindingErrorCode code) -> BindingError {
                    return { code, std::wstring{ this->path }, segment, typeid(TValue), typeid(Type_t), {} };
                };

                // Для объекта сначала пробуем точный тип, затем его свойство по умолчанию.
                if constexpr (TField::collection) {
                    return error(BindingErrorCode::CollectionScopeRequired);
                } else if constexpr (!std::is_same_v<Type_t, typename Requested_t::Type_t>) {
                    if constexpr (TField::nested) {
                        if (!field.schema.DefaultName().empty()) {
                            std::optional<Resolution_t<TRoot, TValue>> result;
                            field.schema.VisitField(field.schema.DefaultName(), [&](const auto& child) {
                                result.emplace(this->Bind(child, Access{ parent, field.path }, segment));
                            });
                            return std::move(*result);
                        }
                    }
                    return error(BindingErrorCode::TypeMismatch);
                } else if constexpr ((TParent::optional || Member_t::optional) && !Requested_t::optional) {
                    return error(BindingErrorCode::OptionalRequired);
                } else {
                    return this->Create(field, parent);
                }
            }

            template<class TField, class TParent>
            Target_t Create(const TField& field, TParent parent) const {
                using Owner_t = std::remove_pointer_t<decltype(parent(std::declval<TRoot&>()))>;
                using Member_t = typename TField::Value_t;
                constexpr bool writable = TField::writable && !std::is_const_v<Owner_t>;
                typename Target_t::SetFn_t setFn;
                typename Target_t::Base_t::RefFn_t refFn;
                typename Target_t::MutableRefFn_t mutableRefFn;

                // Ссылки выдаём только при точном совпадении типа и стабильном адресе значения.
                using Path_t = decltype(field.path);
                if constexpr (std::is_same_v<std::remove_const_t<Member_t>, TValue> && !TField::computed) {
                    refFn = [parent, route = field.path](const TRoot& root) -> const TValue* {
                        const auto* owner = parent(root);
                        return owner ? core::Bind(*owner, route).TryGetRef() : nullptr;
                    };
                    if constexpr (writable && concepts::ReferenceablePath<Path_t>) {
                        mutableRefFn = [parent, route = field.path](TRoot& root) -> TValue* {
                            auto* owner = parent(root);
                            return owner ? std::addressof(route.Ref(*owner)) : nullptr;
                        };
                    }
                }

                // Пустой родитель не создаётся при записи во вложенное свойство.
                if constexpr (writable) {
                    setFn = [parent, route = field.path](TRoot& root, const TValue& value) -> bool {
                        auto* owner = parent(root);
                        if (!owner) {
                            return false;
                        }
                        if constexpr (Requested_t::optional && !Value_t<Member_t>::optional) {
                            return value && core::Bind(*owner, route).Set(*value);
                        } else {
                            return core::Bind(*owner, route).Set(value);
                        }
                    };
                }
                return Target_t{
                    [parent, route = field.path](const TRoot& root) -> TValue {
                        const auto* owner = parent(root);
                        if constexpr (TParent::optional) {
                            if (!owner) {
                                return std::nullopt;
                            }
                        }
                        return route.Get(*owner);
                    },
                    std::move(setFn),
                    std::move(refFn),
                    std::move(mutableRefFn)
                };
            }
        };
    } // namespace details

}