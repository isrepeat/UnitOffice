#pragma once
#include "BindingError.h"
#include "Binding.h"
#include "Field.h"

#include <string_view>
#include <type_traits>
#include <optional>
#include <variant>
#include <vector>
#include <array>
#include <tuple>

namespace unitoffice::reflaction::core {
    template<class TRoot, class TValue>
    using Resolution_t = std::variant<Binding<TRoot, TValue>, BindingError>;

    namespace details {
        constexpr bool ValidName(std::wstring_view name) noexcept {
            return !name.empty() && name.front() != L' ' && name.back() != L' ' && name.find_first_of(L".\t\r\n") == name.npos;
        }

        template<class TRoot, class TValue>
        struct Resolver {
            using Result_t = Resolution_t<TRoot, TValue>;
            std::wstring_view path;

            template<class TSchema, class TPrefix>
            Result_t Resolve(const TSchema& schema, std::size_t offset, std::size_t segment, const TPrefix& prefix) const {
                const auto dot = this->path.find(L'.', offset);
                const auto name = this->path.substr(offset, dot - offset);
                if (!details::ValidName(name)) {
                    return this->Error(BindingErrorCode::InvalidPath, segment);
                }

                // Продолжаем путь только через явно опубликованные вложенные схемы.
                std::optional<Result_t> result;
                auto match = [&]<class TField>(const TField& field) -> bool {
                    if (field.name != name) {
                        return false;
                    }
                    const auto route = prefix / field.path;
                    using Member_t = std::remove_const_t<typename TField::Value_t>;
                    if (dot != this->path.npos) {
                        if constexpr (TField::nested) {
                            result.emplace(this->Resolve(field.schema, dot + 1, segment + 1, route));
                        } else {
                            result.emplace(this->Error(BindingErrorCode::NotObject, segment, typeid(Member_t)));
                        }
                    } else if constexpr (std::is_same_v<Member_t, TValue>) {
                        result.emplace(Binding<TRoot, TValue>{ route });
                    } else {
                        result.emplace(this->Error(BindingErrorCode::TypeMismatch, segment, typeid(Member_t)));
                    }
                    return true;
                };
                std::apply([&]<class... TFields>(const TFields&... fields) {
                    static_cast<void>((match(fields) || ...));
                }, schema.fields);
                if (result) {
                    return std::move(*result);
                }

                auto error = this->Error(BindingErrorCode::UnknownField, segment);
                for (const auto available : schema.Names()) {
                    error.availableNames.emplace_back(available);
                }
                return error;
            }

            BindingError Error(BindingErrorCode code, std::size_t segment, std::optional<std::type_index> actualType = {}) const {
                return {
                    .code = code,
                    .path = std::wstring{ this->path },
                    .segment = segment,
                    .expectedType = typeid(TValue),
                    .actualType = actualType,
                    .availableNames = {},
                };
            }
        };

        struct Start {
            template<class TPath>
            constexpr TPath operator/(const TPath& path) const {
                return path;
            }
        };
    } // namespace details

    template<class TRoot, class... TFields>
    class Schema {
    public:
        using Root_t = TRoot;

        consteval explicit Schema(TFields... fields)
            : fields{ fields... } {
            static_assert((std::is_same_v<TRoot, typename TFields::Root_t> && ...));
            const auto names = this->Names();
            for (std::size_t i = 0; i < names.size(); ++i) {
                if (!details::ValidName(names[i])) {
                    throw "Invalid field name";
                }
                for (std::size_t j = 0; j < i; ++j) {
                    if (names[i] == names[j]) {
                        throw "Duplicate field name";
                    }
                }
            }
        }

        //
        // Api
        //
        constexpr std::array<std::wstring_view, sizeof...(TFields)> Names() const {
            return std::apply([](const TFields&... fields) -> std::array<std::wstring_view, sizeof...(TFields)> {
                return { fields.name... };
            }, this->fields);
        }

        std::vector<FieldInfo> Describe() const {
            return std::apply([](const TFields&... fields) -> std::vector<FieldInfo> {
                return { Schema::st_Describe(fields)... };
            }, this->fields);
        }

        template<class TValue>
        Resolution_t<TRoot, TValue> Resolve(std::wstring_view path) const {
            return details::Resolver<TRoot, TValue>{ path }.Resolve(*this, 0, 0, details::Start{});
        }

    private:
        template<class, class>
        friend struct details::Resolver;

        template<class TField>
        static FieldInfo st_Describe(const TField& field) {
            using Value_t = typename TField::Value_t;
            FieldInfo info{
                .name = std::wstring{ field.name },
                .typeIndex = typeid(Value_t),
                .isReadable = true,
                .isWritable = std::is_assignable_v<Value_t&, const Value_t&>,
                .children = {},
            };
            if constexpr (TField::nested) {
                info.children = field.schema.Describe();
                if constexpr (std::is_const_v<Value_t>) {
                    Schema::st_MarkReadOnly(info.children);
                }
            }
            return info;
        }

        static void st_MarkReadOnly(std::vector<FieldInfo>& children) {
            for (auto& child : children) {
                child.isWritable = false;
                Schema::st_MarkReadOnly(child.children);
            }
        }

    private:
        std::tuple<TFields...> fields;
    };

    template<class TRoot, class... TFields>
    consteval Schema<TRoot, TFields...> object(TFields... fields) {
        return Schema<TRoot, TFields...>{ fields... };
    }
}