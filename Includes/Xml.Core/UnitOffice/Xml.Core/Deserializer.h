#pragma once
#include "Schema.h"

#include <stdexcept>
#include <charconv>
#include <concepts>
#include <optional>
#include <utility>
#include <string>
#include <vector>
#include <set>

namespace unitoffice::xml::core {
    namespace details {
        struct Node {
            std::wstring name;
            std::wstring value;
            std::vector<Node> attributes;
            std::vector<Node> children;
            unsigned line{};
            unsigned column{};

            [[noreturn]] void Fail(std::wstring_view message, std::wstring_view field = {}) const;
        };

        Node Read(std::string_view xml);

        template<class T>
        T Convert(const Node& node) {
            if constexpr (std::same_as<T, std::wstring>) {
                return node.value;
            } else if constexpr (std::same_as<T, bool>) {
                if (node.value == L"true" || node.value == L"1") {
                    return true;
                }
                if (node.value == L"false" || node.value == L"0") {
                    return false;
                }
                node.Fail(L"Invalid boolean");
            } else if constexpr (std::integral<T>) {
                if (node.value.find_first_not_of(L"-0123456789") != node.value.npos) {
                    node.Fail(L"Invalid integer");
                }
                std::string digits;
                digits.reserve(node.value.size());
                for (const auto digit : node.value) {
                    digits.push_back(static_cast<char>(digit));
                }
                const auto* end = digits.data() + digits.size();
                T value{};
                const auto result = std::from_chars(digits.data(), end, value);
                if (result.ec != std::errc{} || result.ptr != end) {
                    node.Fail(L"Invalid integer");
                }
                return value;
            } else {
                static_assert(std::same_as<T, std::optional<typename T::value_type>>, "Unsupported XML attribute type");
                return Convert<typename T::value_type>(node);
            }
        }

        template<class TSchema>
        typename TSchema::Root_t Decode(const Node& node, const TSchema& schema) {
            typename TSchema::Root_t object{};
            std::set<std::wstring_view> seen;

            // Проверяем вид каждого поля и заполняем новый объект до его публикации.
            const auto bindFn = [&](const Node& item, bool isAttribute) {
                const bool found = schema.VisitField(item.name, [&]<class TField>(const TField& field) {
                    using Metadata_t = decltype(field.metadata);
                    static_assert(std::same_as<Metadata_t, Attribute> || std::same_as<Metadata_t, Element>);
                    if (isAttribute != std::same_as<Metadata_t, Attribute>) {
                        item.Fail(L"Expected a different XML field kind");
                    }
                    if (!seen.insert(field.name).second && !TField::collection) {
                        item.Fail(L"Duplicate XML field");
                    }
                    auto target = reflaction::core::Bind(object, field);
                    if constexpr (std::same_as<Metadata_t, Attribute>) {
                        if (!target.Set(Convert<typename TField::Value_t>(item))) {
                            item.Fail(L"Rejected attribute value");
                        }
                    } else if constexpr (TField::collection) {
                        if constexpr (TField::optional) {
                            auto& items = target.Ref();
                            if (!items) {
                                items.emplace();
                            }
                            items->push_back(Decode(item, field.schema));
                        } else {
                            target.Ref().push_back(Decode(item, field.schema));
                        }
                    } else if (!target.Set(Decode(item, field.schema))) {
                        item.Fail(L"Rejected element value");
                    }
                });
                if (!found) {
                    item.Fail(L"Unknown XML field");
                }
            };
            for (const auto& attribute : node.attributes) {
                bindFn(attribute, true);
            }
            for (const auto& child : node.children) {
                bindFn(child, false);
            }

            // Пустые коллекции и отсутствующие optional допустимы.
            schema.VisitFields([&]<class TField>(const TField& field) {
                if constexpr (!TField::optional && !TField::collection) {
                    if (!seen.contains(field.name)) {
                        node.Fail(L"Missing XML field", field.name);
                    }
                }
            });
            return object;
        }
    } // namespace details

    template<class TSchema>
    typename TSchema::Root_t Deserialize(std::string_view xml, std::wstring_view root, const TSchema& schema) {
        const auto node = details::Read(xml);
        if (node.name != root) {
            node.Fail(L"Expected XML root", root);
        }
        return details::Decode(node, schema);
    }
}