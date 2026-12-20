#pragma once
#include "Access.h"

#include <string_view>
#include <type_traits>
#include <optional>
#include <variant>
#include <vector>
#include <array>
#include <tuple>

namespace unitoffice::reflaction::core {
    namespace details {
        constexpr bool ValidName(std::wstring_view name) noexcept {
            return !name.empty() && name.front() != L' ' && name.back() != L' ' && name.find_first_of(L".\t\r\n") == name.npos;
        }
    } // namespace details

    template<class TRoot, class... TFields>
    class Schema {
    public:
        using Root_t = TRoot;

        consteval explicit Schema(TFields... fields)
            : fields{ fields... } {
            static_assert((std::is_same_v<TRoot, typename TFields::Root_t> && ...));
            const std::array<std::wstring_view, sizeof...(TFields)> names{ fields.name... };
            const std::array<bool, sizeof...(TFields)> defaults{ fields.isDefault... };
            for (std::size_t i = 0; i < names.size(); ++i) {
                if (!details::ValidName(names[i])) {
                    throw "Invalid field name";
                }
                if (defaults[i]) {
                    if (!this->defaultName.empty()) {
                        throw "Duplicate default field";
                    }
                    this->defaultName = names[i];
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

        constexpr std::wstring_view DefaultName() const noexcept {
            return this->defaultName;
        }

        template<class TVisitor>
        constexpr void VisitFields(TVisitor&& visitor) const {
            std::apply([&](const TFields&... fields) {
                (visitor(fields), ...);
            }, this->fields);
        }

        template<class TVisitor>
        constexpr bool VisitField(std::wstring_view name, TVisitor&& visitor) const {
            return std::apply([&](const TFields&... fields) -> bool {
                return ((fields.name == name && (visitor(fields), true)) || ...);
            }, this->fields);
        }

        template<class TVisitor>
        std::optional<BindingError> VisitPath(std::wstring_view path, TVisitor&& visitor) const {
            return this->Visit(path, 0, 0, details::Identity{}, visitor);
        }

        template<class TValue>
        Resolution_t<TRoot, TValue> Resolve(std::wstring_view path) const {
            std::optional<Resolution_t<TRoot, TValue>> result;
            auto error = this->VisitPath(path, [&](const auto& field, const auto& parent, std::size_t segment) {
                result.emplace(details::Resolver<TRoot, TValue>{ path }.Bind(field, parent, segment));
            });
            if (error) {
                error->expectedType = typeid(TValue);
                return std::move(*error);
            }
            return std::move(*result);
        }

    private:
        template<class, class...>
        friend class Schema;

        template<class TParent, class TVisitor>
        std::optional<BindingError> Visit(
            std::wstring_view path,
            std::size_t offset,
            std::size_t segment,
            TParent parent,
            TVisitor& visitor
        ) const {
            const auto dot = path.find(L'.', offset);
            const auto name = path.substr(offset, dot - offset);
            auto failure = [&](BindingErrorCode code) -> BindingError {
                return { code, std::wstring{ path }, segment, typeid(void), {}, {} };
            };
            if (!details::ValidName(name)) {
                return failure(BindingErrorCode::InvalidPath);
            }

            // Продолжаем путь только через явно опубликованную схему объекта.
            std::optional<BindingError> error;
            const bool found = this->VisitField(name, [&]<class TField>(const TField& field) {
                if (dot == path.npos) {
                    visitor(field, parent, segment);
                } else if constexpr (TField::nested) {
                    error = field.schema.Visit(path, dot + 1, segment + 1, details::Access{ parent, field.path }, visitor);
                } else {
                    error = failure(TField::collection ? BindingErrorCode::CollectionScopeRequired : BindingErrorCode::NotObject);
                    error->actualType = typeid(typename TField::Value_t);
                }
            });
            if (!found) {
                error = failure(BindingErrorCode::UnknownField);
                for (const auto available : this->Names()) {
                    error->availableNames.emplace_back(available);
                }
            }
            return error;
        }

        template<class TField>
        static FieldInfo st_Describe(const TField& field) {
            using Value_t = typename TField::Value_t;
            FieldInfo info{
                .name = std::wstring{ field.name },
                .typeIndex = typeid(Value_t),
                .isReadable = true,
                .isWritable = TField::writable && !TField::collection,
                .isOptional = details::Value_t<Value_t>::optional,
                .isDefault = field.isDefault,
                .isCollection = TField::collection,
                .children = {},
            };
            if constexpr (TField::nested || TField::collection) {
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
        std::wstring_view defaultName{};
    };

    template<class TRoot, class... TFields>
    consteval Schema<TRoot, TFields...> object(TFields... fields) {
        return Schema<TRoot, TFields...>{ fields... };
    }
}