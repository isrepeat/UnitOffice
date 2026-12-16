#pragma once
#include "CollectionBinding.h"
#include "FieldInfo.h"
#include "Path.h"

#include <string_view>
#include <type_traits>
#include <optional>
#include <variant>
#include <utility>
#include <memory>
#include <ranges>
#include <string>
#include <array>
#include <tuple>

namespace unitoffice::bindings::core {
    template<class TRoot, class TValue>
    class Binding {
    public:
        using WriteFn_t = bool (*)(TRoot&, const TValue&);

        template<class TGetter>
        explicit constexpr Binding(TGetter, WriteFn_t writeFn = nullptr)
            : read{ [](const TRoot& root) -> TValue {
                return TGetter{}(root);
            } }
            , writeFn{ writeFn } {
            static_assert(std::is_empty_v<TGetter>);
        }

        TValue Read(const TRoot& root) const {
            return this->read(root);
        }

        TValue Read(const TRoot&&) const = delete;

        bool CanWrite() const noexcept {
            return this->writeFn != nullptr;
        }

        bool TryWrite(TRoot& root, const TValue& value) const {
            return this->writeFn && this->writeFn(root, value);
        }

    private:
        TValue (*read)(const TRoot&);
        WriteFn_t writeFn;
    };

    template<class TRoot, class TValue>
    using Resolution_t = std::variant<Binding<TRoot, TValue>, BindingError>;

    namespace details {
        constexpr bool ValidName(std::wstring_view name) noexcept {
            return !name.empty() && name.front() != L' ' && name.back() != L' ' && name.find_first_of(L".\t\r\n[]()") == std::wstring_view::npos;
        }

        template<class TPath, class TSchema = std::monostate, bool Collection = false>
        struct Field {
            using Path_t = TPath;
            using Member_t = Value_t<typename TPath::Value_t>;
            using Type_t = typename Member_t::Type_t;

            static constexpr auto kind = Collection ? enums::FieldKind::Collection
                : std::is_same_v<TSchema, std::monostate> ? enums::FieldKind::Value : enums::FieldKind::Object;

            std::wstring_view name;
            TSchema schema;
            bool isDefault{};

            FieldInfo Describe() const {
                if constexpr (kind == enums::FieldKind::Value) {
                    return { std::wstring{ this->name }, kind, typeid(Type_t), Member_t::isOptional, {} };
                } else {
                    return { std::wstring{ this->name }, kind, typeid(typename TSchema::Root_t), Member_t::isOptional, this->schema.Describe() };
                }
            }
        };

        // Цепочка доступа не хранит указателей на схему и экземпляры модели.
        template<class TRoot, class TParent, class TField>
        struct Access {
            using Member_t = typename TField::Member_t;
            static constexpr bool isOptional = TParent::isOptional || Member_t::isOptional;

            using Path_t = typename TField::Path_t;
            using Reference_t = decltype(Path_t{}.Get(*TParent{}(std::declval<TRoot&>())));
            using Pointer_t = std::conditional_t<
                std::is_const_v<std::remove_reference_t<Reference_t>>,
                const typename TField::Type_t*,
                typename TField::Type_t*
            >;

            template<class T>
            auto operator()(T& root) const -> std::conditional_t<std::is_const_v<T>, const typename TField::Type_t*, Pointer_t> {
                auto* parent = TParent{}(root);
                if (!parent) {
                    return nullptr;
                }
                auto& value = Path_t{}.Get(*parent);
                if constexpr (Member_t::isOptional) {
                    return value ? std::addressof(*value) : nullptr;
                } else {
                    return std::addressof(value);
                }
            }
        };

        template<class TRoot>
        struct Identity {
            static constexpr bool isOptional = false;

            template<class T>
            T* operator()(T& root) const noexcept {
                return std::addressof(root);
            }
        };

        template<class TRoot, class TValue, bool Collection>
        struct Resolver {
            using Requested_t = Value_t<TValue>;
            using Type_t = typename Requested_t::Type_t;
            using Target_t = std::conditional_t<Collection, CollectionBinding<TRoot, TValue>, Binding<TRoot, TValue>>;
            using Result_t = std::variant<Target_t, BindingError>;
            using Code_t = enums::BindingErrorCode;

            std::wstring_view path;

            template<class TFields, class TParent>
            Result_t Resolve(const TFields& fields, std::wstring_view remaining, std::size_t segment, TParent parent) const {
                // Имена проверяются при подготовке правила, до чтения экземпляров модели.
                const auto dot = remaining.find(L'.');
                const auto name = remaining.substr(0, dot);
                const auto valid = details::ValidName(name);
                if (valid) {
                    std::optional<Result_t> result;
                    auto match = [&](const auto& field) {
                        if (field.name != name) {
                            return false;
                        }
                        result.emplace(this->Bind(field, parent, remaining, dot, segment));
                        return true;
                    };
                    std::apply(
                        [&](const auto&... field) {
                            static_cast<void>((match(field) || ...));
                        },
                        fields
                    );
                    if (result) {
                        return std::move(*result);
                    }
                }

                // Предлагаем имена только из текущей области.
                auto bindingError = this->Error(valid ? Code_t::UnknownField : Code_t::InvalidPath, segment, name);
                std::apply(
                    [&](const auto&... field) {
                        (bindingError.availableNames.emplace_back(field.name), ...);
                    },
                    fields
                );
                return bindingError;
            }

        private:
            BindingError Error(Code_t code, std::size_t segment, std::wstring_view name) const {
                return {
                    .bindingErrorCode = code,
                    .path = std::wstring{ this->path },
                    .segment = segment,
                    .segmentName = std::wstring{ name },
                    .expectedType = typeid(TValue),
                };
            }

            template<class TField, class TParent>
            Result_t Bind(const TField& field, TParent, std::wstring_view remaining, std::size_t dot, std::size_t segment) const {
                using Access_t = Access<TRoot, TParent, TField>;
                auto error = [&](Code_t code) {
                    auto bindingError = this->Error(code, segment, field.name);
                    bindingError.actualField = field.Describe();
                    return bindingError;
                };

                // Продолжать тот же путь разрешено только внутри объекта.
                if (dot != remaining.npos) {
                    if constexpr (TField::kind == enums::FieldKind::Object) {
                        return this->Resolve(field.schema.fields, remaining.substr(dot + 1), segment + 1, Access_t{});
                    }
                    return error(TField::kind == enums::FieldKind::Collection ? Code_t::CollectionScopeRequired : Code_t::NotObject);
                }

                // Тип конечного значения определяет способ чтения.
                if constexpr (TField::kind == enums::FieldKind::Collection) {
                    if constexpr (!Collection) {
                        return error(Code_t::CollectionScopeRequired);
                    } else if constexpr (std::is_same_v<TValue, typename decltype(field.schema)::Root_t>) {
                        return Target_t{ Access_t{} };
                    }
                } else if constexpr (Collection) {
                    return error(Code_t::NotCollection);
                } else if constexpr (TField::kind == enums::FieldKind::Object) {
                    if (!field.schema.defaultName.empty()) {
                        return this->Resolve(field.schema.fields, field.schema.defaultName, segment, Access_t{});
                    }
                } else if constexpr (TField::kind == enums::FieldKind::Value) {
                    using Member_t = typename TField::Type_t;
                    constexpr bool view = std::is_same_v<Member_t, std::wstring> && std::is_same_v<Type_t, std::wstring_view>;
                    if constexpr (std::is_same_v<Member_t, Type_t> || view) {
                        if constexpr (Access_t::isOptional && !Requested_t::isOptional) {
                            return error(Code_t::OptionalRequired);
                        } else {
                            auto readFn = [](const TRoot& root) -> TValue {
                                const auto* value = Access_t{}(root);
                                if constexpr (Requested_t::isOptional) {
                                    if (!value) {
                                        return std::nullopt;
                                    }
                                }
                                return Type_t(*value);
                            };

                            // Запись не создаёт отсутствующие промежуточные объекты.
                            using Path_t = typename TField::Path_t;
                            if constexpr (std::is_assignable_v<typename Access_t::Reference_t, const TValue&>) {
                                return Target_t{ readFn, [](TRoot& root, const TValue& value) {
                                    auto* parent = TParent{}(root);
                                    if (!parent) {
                                        return false;
                                    }
                                    Path_t{}.Get(*parent) = value;
                                    return true;
                                } };
                            } else {
                                return Target_t{ readFn };
                            }
                        }
                    }
                }
                return error(Code_t::TypeMismatch);
            }
        };
    }

    template<class TRoot, class... TFields>
    struct Schema {
        using Root_t = TRoot;
        std::tuple<TFields...> fields;
        std::wstring_view defaultName;

        constexpr auto Names() const {
            return std::apply([](const auto&... field) { return std::array{ field.name... }; }, this->fields);
        }

        std::vector<FieldInfo> Describe() const {
            return std::apply(
                [](const auto&... field) {
                    return std::vector<FieldInfo>{ field.Describe()... };
                },
                this->fields
            );
        }

        template<class TValue>
        Resolution_t<TRoot, TValue> Resolve(std::wstring_view path) const {
            return details::Resolver<TRoot, TValue, false>{ path }.Resolve(this->fields, path, 0, details::Identity<TRoot>{});
        }

        template<class TItem>
        std::variant<CollectionBinding<TRoot, TItem>, BindingError> ResolveCollection(std::wstring_view path) const {
            return details::Resolver<TRoot, TItem, true>{ path }.Resolve(this->fields, path, 0, details::Identity<TRoot>{});
        }
    };

    template<class TPath, class TSchema>
    consteval auto collection(std::wstring_view name, TPath, TSchema schema) requires std::is_empty_v<TPath> {
        using Range_t = typename details::Value_t<typename TPath::Value_t>::Type_t;
        static_assert(std::ranges::forward_range<const Range_t>);
        static_assert(std::is_same_v<std::ranges::range_reference_t<const Range_t>, const typename TSchema::Root_t&>);
        return details::Field<TPath, TSchema, true>{ name, schema };
    }

    template<auto Route, class TSchema>
    consteval auto collection(std::wstring_view name, TSchema schema) {
        return core::collection(name, StaticPath<Route>{}, schema);
    }

    template<class TPath>
    consteval auto field(std::wstring_view name, TPath) requires std::is_empty_v<TPath> {
        return details::Field<TPath>{ name, {} };
    }

    template<class TPath, class TSchema>
    consteval auto field(std::wstring_view name, TPath, TSchema schema) requires std::is_empty_v<TPath> {
        static_assert(std::is_same_v<typename details::Value_t<typename TPath::Value_t>::Type_t, typename TSchema::Root_t>);
        return details::Field<TPath, TSchema>{ name, schema };
    }

    template<auto Route, class... TArgs>
    consteval auto field(std::wstring_view name, TArgs... args) {
        return core::field(name, StaticPath<Route>{}, args...);
    }

    template<auto Route>
    consteval auto defaultField(std::wstring_view name) {
        return details::Field<StaticPath<Route>>{
            .name = name,
            .schema = {},
            .isDefault = true,
        };
    }

    template<class TRoot, class... TFields>
    consteval auto object(TFields... fields) {
        static_assert((std::is_same_v<TRoot, typename TFields::Path_t::Root_t> && ...));
        const std::array names{ fields.name... };
        for (std::size_t index = 0; index < names.size(); ++index) {
            if (!details::ValidName(names[index])) {
                throw "Invalid binding name";
            }
            for (std::size_t previous = 0; previous < index; ++previous) {
                if (names[index] == names[previous]) {
                    throw "Duplicate binding name";
                }
            }
        }
        std::wstring_view defaultName;
        for (const auto name : std::array{ (fields.isDefault ? fields.name : std::wstring_view{})... }) {
            if (!name.empty()) {
                if (!defaultName.empty()) {
                    throw "Duplicate default field";
                }
                defaultName = name;
            }
        }
        return Schema<TRoot, TFields...>{ { fields... }, defaultName };
    }
}