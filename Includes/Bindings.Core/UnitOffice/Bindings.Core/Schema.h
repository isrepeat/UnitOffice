#pragma once
#include "Enums/BindingErrorCode.h"

#include "Path.h"

#include <string_view>
#include <type_traits>
#include <variant>
#include <cstddef>
#include <string>
#include <array>
#include <tuple>

namespace unitoffice::bindings::core {
    struct BindingError {
        enums::BindingErrorCode bindingErrorCode;
        std::wstring path;
        std::size_t segment;
    };

    template<class TRoot, class TValue>
    class Binding {
    public:
        template<class TGetter>
        explicit constexpr Binding(TGetter)
            : read{ [](const TRoot& root) -> TValue {
                return TGetter{}(root);
            } } {
            static_assert(std::is_empty_v<TGetter>);
        }

        TValue Read(const TRoot& root) const {
            return this->read(root);
        }

        TValue Read(const TRoot&&) const = delete;

    private:
        TValue (*read)(const TRoot&);
    };

    template<class TRoot, class TValue>
    using Resolution_t = std::variant<Binding<TRoot, TValue>, BindingError>;

    namespace details {
        constexpr bool ValidName(std::wstring_view name) noexcept {
            return !name.empty() && name.find_first_of(L". \t\r\n[]()") == std::wstring_view::npos;
        }

        template<class TPath, class TSchema = std::monostate>
        struct Field {
            using Path_t = TPath;
            std::wstring_view name;
            TSchema schema;
        };

        template<class TRoot, class TValue, class TFields, class TGetter>
        Resolution_t<TRoot, TValue> Resolve(const TFields& fields, std::wstring_view path, std::size_t segment, TGetter) {
            // Разбираем очередной сегмент только при загрузке правила.
            const auto dot = path.find(L'.');
            const auto name = path.substr(0, dot);
            using Code_t = enums::BindingErrorCode;
            using Result_t = Resolution_t<TRoot, TValue>;
            if (!details::ValidName(name)) {
                return BindingError{ Code_t::InvalidPath, {}, segment };
            }

            // В готовую привязку попадает только цепочка доступа без данных схемы.
            auto resolveField = [&]<class TPath, class TSchema>(const Field<TPath, TSchema>& field) -> Result_t {
                auto get = [](const TRoot& root) -> decltype(auto) {
                    return TPath{}.Get(TGetter{}(root));
                };
                if constexpr (std::is_same_v<TSchema, std::monostate>) {
                    if (dot != path.npos) {
                        return BindingError{ Code_t::NotObject, {}, segment };
                    }
                    using Member_t = std::remove_cv_t<typename TPath::Value_t>;
                    if constexpr (std::is_same_v<Member_t, TValue> || (std::is_same_v<Member_t, std::wstring> && std::is_same_v<TValue, std::wstring_view>)) {
                        return Binding<TRoot, TValue>{ get };
                    }
                } else if (dot != path.npos) {
                    return details::Resolve<TRoot, TValue>(field.schema.fields, path.substr(dot + 1), segment + 1, get);
                }
                return BindingError{ Code_t::TypeMismatch, {}, segment };
            };

            Result_t result = BindingError{ Code_t::UnknownField, {}, segment };
            auto match = [&](const auto& field) {
                if (field.name != name) {
                    return false;
                }
                result = resolveField(field);
                return true;
            };
            std::apply(
                [&](const auto&... field) {
                    static_cast<void>((match(field) || ...));
                },
                fields
            );
            return result;
        }
    }

    template<class TRoot, class... TFields>
    struct Schema {
        using Root_t = TRoot;
        std::tuple<TFields...> fields;

        template<class TValue>
        Resolution_t<TRoot, TValue> Resolve(std::wstring_view path) const {
            auto identity = [](const TRoot& root) -> const TRoot& {
                return root;
            };
            auto result = details::Resolve<TRoot, TValue>(this->fields, path, 0, identity);
            if (auto* error = std::get_if<BindingError>(&result)) {
                error->path = path;
            }
            return result;
        }
    };

    template<class TPath>
    consteval auto field(std::wstring_view name, TPath) requires std::is_empty_v<TPath> {
        return details::Field<TPath>{ name, {} };
    }

    template<class TPath, class TSchema>
    consteval auto field(std::wstring_view name, TPath, TSchema schema) requires std::is_empty_v<TPath> {
        static_assert(std::is_same_v<std::remove_cv_t<typename TPath::Value_t>, typename TSchema::Root_t>);
        return details::Field<TPath, TSchema>{ name, schema };
    }

    template<auto Route, class... TArgs>
    consteval auto field(std::wstring_view name, TArgs... args) {
        return core::field(name, StaticPath<Route>{}, args...);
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
        return Schema<TRoot, TFields...>{ { fields... } };
    }
}