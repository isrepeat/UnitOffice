#pragma once
#include "BindingError.h"
#include "Binding.h"
#include "Field.h"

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

        template<class TObject, class TSetter, class TValue>
        bool Assign(TObject& object, TSetter setter, const TValue& value) {
            using Result_t = std::invoke_result_t<TSetter, TObject&, const TValue&>;
            if constexpr (std::is_same_v<Result_t, bool>) {
                return (object.*setter)(value);
            } else {
                static_assert(std::is_void_v<Result_t>);
                (object.*setter)(value);
                return true;
            }
        }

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

                // Вычисляемое свойство всегда проходит через его методы доступа.
                if constexpr (TField::computed) {
                    if constexpr (writable) {
                        setFn = [parent, setter = field.setter](TRoot& root, const TValue& value) -> bool {
                            auto* owner = parent(root);
                            if (!owner) {
                                return false;
                            }
                            if constexpr (Requested_t::optional && !Value_t<Member_t>::optional) {
                                return value && details::Assign(*owner, setter, *value);
                            } else {
                                return details::Assign(*owner, setter, value);
                            }
                        };
                    }
                    return Target_t{
                        [parent, getter = field.getter](const TRoot& root) -> TValue {
                            const auto* owner = parent(root);
                            if constexpr (TParent::optional) {
                                if (!owner) {
                                    return std::nullopt;
                                }
                            }
                            return (owner->*getter)();
                        },
                        std::move(setFn)
                    };
                } else {
                    // Ссылка допустима только для реального члена с точным типом.
                    if constexpr (std::is_same_v<std::remove_const_t<Member_t>, TValue>) {
                        refFn = [parent, route = field.path](const TRoot& root) -> const TValue* {
                            const auto* owner = parent(root);
                            return owner ? std::addressof(route.Get(*owner)) : nullptr;
                        };
                        if constexpr (writable) {
                            mutableRefFn = [parent, route = field.path](TRoot& root) -> TValue* {
                                auto* owner = parent(root);
                                return owner ? std::addressof(route.Get(*owner)) : nullptr;
                            };
                        }
                    }
                    if constexpr (writable) {
                        setFn = [parent, route = field.path](TRoot& root, const TValue& value) -> bool {
                            auto* owner = parent(root);
                            if (!owner) {
                                return false;
                            }
                            if constexpr (Requested_t::optional && !Value_t<Member_t>::optional) {
                                if (!value) {
                                    return false;
                                }
                                route.Set(*owner, *value);
                            } else {
                                route.Set(*owner, value);
                            }
                            return true;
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
            }
        };
    } // namespace details

}