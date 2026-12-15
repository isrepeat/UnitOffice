#pragma once
#include <UnitOffice/Localization.Core/Localization.h>
#include <UnitOffice/Bindings.Core/Schema.h>

#include "TemplateError.h"
#include "Template.h"

#include <functional>
#include <utility>
#include <map>

namespace unitoffice::templates::core {
    using FormatterFn_t = std::function<std::wstring(std::wstring_view)>;
    using Formatters_t = std::map<std::wstring, FormatterFn_t, std::less<>>;

    template<class TRoot>
    class CompiledTemplate {
    public:
        using RenderFn_t = std::function<void(std::wstring&, const TRoot&, const TRoot&)>;

        explicit CompiledTemplate(std::vector<RenderFn_t> parts)
            : parts{ std::move(parts) } {
        }

        std::wstring Render(const TRoot& root) const {
            std::wstring text;
            for (const auto& renderFn : this->parts) {
                renderFn(text, root, root);
            }
            return text;
        }

    private:
        std::vector<RenderFn_t> parts;
    };

    class TemplateCompiler {
    public:
        template<class TSchema>
        static CompiledTemplate<typename TSchema::Root_t> st_Compile(
            const Template& document,
            const TSchema& schema,
            const Formatters_t& formatters = {},
            const localization::core::Localization* localization = nullptr
        ) {
            if (!document.culture.empty() && (!localization || localization->Culture() != document.culture)) {
                throw TemplateError(document.source, {}, L"Expected localization for " + document.culture);
            }
            using Compiled_t = CompiledTemplate<typename TSchema::Root_t>;
            std::vector<typename Compiled_t::RenderFn_t> parts;
            for (const auto& paragraph : document.paragraphs) {
                if (&paragraph != &document.paragraphs.front()) {
                    parts.emplace_back([](auto& text, const auto&, const auto&) { text += L'\n'; });
                }
                TemplateCompiler compiler{ document.source, paragraph, formatters, localization };
                parts.emplace_back(compiler.Block(schema, schema, {}, {}, 0));
            }
            return Compiled_t{ std::move(parts) };
        }

    private:
        template<class TRoot, class TItem>
        using RenderFn_t = std::function<void(std::wstring&, const TRoot&, const TItem&)>;

        template<class TRoot, class TItem>
        using ReadFn_t = std::function<std::wstring(const TRoot&, const TItem&)>;

        std::wstring_view source;
        const Paragraph_t& paragraph;
        const Formatters_t& formatters;
        const localization::core::Localization* localization;
        std::size_t index{};

        TemplateCompiler(
            std::wstring_view source,
            const Paragraph_t& paragraph,
            const Formatters_t& formatters,
            const localization::core::Localization* localization
        )
            : source{ source }, paragraph{ paragraph }, formatters{ formatters }, localization{ localization } {
        }

        static std::wstring st_Describe(const bindings::core::BindingError& bindingError);
        std::wstring Resource(std::wstring_view key, Location location) const;
        FormatterFn_t Formatter(std::wstring_view name, Location location) const;
        std::vector<FormatterFn_t> ParseFormatters(std::wstring_view expression, Location location) const;

        template<class TSchema>
        auto Resolve(const TSchema& schema, std::wstring_view path, Location location) const {
            if (path.starts_with(L'[') && path.ends_with(L']')) {
                path = path.substr(1, path.size() - 2);
            }
            auto result = schema.template Resolve<std::wstring_view>(path);
            if (const auto* error = std::get_if<bindings::core::BindingError>(&result)) {
                throw TemplateError(this->source, location, st_Describe(*error));
            }
            return std::get<bindings::core::Binding<typename TSchema::Root_t, std::wstring_view>>(result);
        }

        template<class TSchema, class TScope>
        auto Expression(const TSchema& schema, const TScope& scope, std::wstring_view alias, std::wstring_view expression, Location location) const {
            const auto path = expression.substr(0, expression.find(L'|'));
            ReadFn_t<typename TSchema::Root_t, typename TScope::Root_t> readFn;
            if (path.starts_with(L'@')) {
                readFn = [value = this->Resource(path.substr(1), location)](const auto&, const auto&) { return value; };
            } else if (!alias.empty() && path.starts_with(alias) && path.substr(alias.size()).starts_with(L'.')) {
                const auto binding = this->Resolve(scope, path.substr(alias.size() + 1), location);
                readFn = [binding](const auto&, const auto& item) { return std::wstring{ binding.Read(item) }; };
            } else {
                const auto binding = this->Resolve(schema, path, location);
                readFn = [binding](const auto& root, const auto&) { return std::wstring{ binding.Read(root) }; };
            }
            return [readFn, chain = this->ParseFormatters(expression, location)](const auto& root, const auto& item) {
                auto value = readFn(root, item);
                for (const auto& formatFn : chain) {
                    value = formatFn(value);
                }
                return value;
            };
        }

        template<class TSchema, class TScope>
        auto Condition(const TSchema& schema, const TScope& scope, std::wstring_view alias, std::wstring_view expression, Location location) const {
            using TestFn_t = std::function<bool(const typename TSchema::Root_t&, const typename TScope::Root_t&)>;
            std::vector<std::vector<TestFn_t>> groups(1);
            // Сначала связываем #and, затем проверяем альтернативы #or.
            while (true) {
                const auto andAt = expression.find(L" #and ");
                const auto orAt = expression.find(L" #or ");
                const auto end = andAt < orAt ? andAt : orAt;
                auto term = expression.substr(0, end);
                const bool negate = term.starts_with(L"#not ");
                if (negate) {
                    term.remove_prefix(5);
                }
                auto readFn = this->Expression(schema, scope, alias, term, location);
                groups.back().emplace_back([readFn, negate](const auto& root, const auto& item) {
                    return (readFn(root, item).find_first_not_of(L" \t\r\n") != std::wstring::npos) != negate;
                });
                if (end == expression.npos) {
                    break;
                }
                if (end == orAt) {
                    groups.emplace_back();
                }
                expression.remove_prefix(end + (end == orAt ? 5 : 6));
            }
            return [groups = std::move(groups)](const auto& root, const auto& item) {
                for (const auto& group : groups) {
                    bool matches = true;
                    for (const auto& testFn : group) {
                        if (!testFn(root, item)) {
                            matches = false;
                            break;
                        }
                    }
                    if (matches) {
                        return true;
                    }
                }
                return false;
            };
        }

        template<class TSchema, class TScope>
        RenderFn_t<typename TSchema::Root_t, typename TScope::Root_t> Block(
            const TSchema& schema,
            const TScope& scope,
            std::wstring_view alias,
            std::wstring_view closing,
            int depth
        ) {
            using PartFn_t = RenderFn_t<typename TSchema::Root_t, typename TScope::Root_t>;
            std::vector<PartFn_t> parts;
            while (this->index < this->paragraph.size()) {
                const auto& part = this->paragraph[this->index];
                if (const auto* literal = std::get_if<std::wstring>(&part)) {
                    parts.emplace_back([value = *literal](auto& text, const auto&, const auto&) { text += value; });
                    ++this->index;
                    continue;
                }

                // Закрывающую директиву забирает владелец блока.
                const auto& placeholder = std::get<Placeholder>(part);
                const std::wstring_view token = placeholder.path;
                const auto location = placeholder.location;
                if (token == closing || (closing == L"#endif" && token == L"#else")) {
                    break;
                }
                ++this->index;
                if (depth >= 64) {
                    throw TemplateError(this->source, location, L"Template nesting limit exceeded");
                }

                // Обе ветви проверяются при компиляции независимо от данных формы.
                if (token.starts_with(L"#if ")) {
                    auto conditionFn = this->Condition(schema, scope, alias, token.substr(4), location);
                    auto thenFn = this->Block(schema, scope, alias, L"#endif", depth + 1);
                    PartFn_t elseFn;
                    if (this->IsCurrentToken(L"#else")) {
                        ++this->index;
                        elseFn = this->Block(schema, scope, alias, L"#endif", depth + 1);
                    }
                    if (!this->IsCurrentToken(L"#endif")) {
                        throw TemplateError(this->source, location, L"Expected #endif");
                    }
                    ++this->index;
                    parts.emplace_back([conditionFn, thenFn, elseFn](auto& text, const auto& root, const auto& item) {
                        if (conditionFn(root, item)) {
                            thenFn(text, root, item);
                        } else if (elseFn) {
                            elseFn(text, root, item);
                        }
                    });
                } else if (token.starts_with(L"#for ") && alias.empty()) {
                    parts.emplace_back(this->Loop(schema, scope, token.substr(5), location, depth));
                } else if (token.starts_with(L'#')) {
                    throw TemplateError(this->source, location, L"Unexpected directive: " + placeholder.path);
                } else {
                    auto readFn = this->Expression(schema, scope, alias, token, location);
                    parts.emplace_back([readFn](auto& text, const auto& root, const auto& item) { text += readFn(root, item); });
                }
            }
            return [parts = std::move(parts)](auto& text, const auto& root, const auto& item) {
                for (const auto& renderFn : parts) {
                    renderFn(text, root, item);
                }
            };
        }

        template<class TSchema, class TScope>
        RenderFn_t<typename TSchema::Root_t, typename TScope::Root_t> Loop(
            const TSchema& schema,
            const TScope&,
            std::wstring_view header,
            Location location,
            int depth
        ) {
            const auto separator = header.find(L" in ");
            const auto alias = header.substr(0, separator);
            if (separator == header.npos || alias.empty() || alias.find_first_not_of(L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_") != alias.npos) {
                throw TemplateError(this->source, location, L"Expected #for item in collection");
            }
            const auto name = header.substr(separator + 4);

            // Тип элемента определяется опубликованной схемой коллекции.
            RenderFn_t<typename TSchema::Root_t, typename TScope::Root_t> loopFn;
            auto compileFn = [&]<class TField>(const TField& field) {
                if constexpr (TField::kind == bindings::core::enums::FieldKind::Collection) {
                    if (field.name != name) {
                        return;
                    }
                    using Item_t = typename decltype(field.schema)::Root_t;
                    const auto collection = std::get<0>(schema.template ResolveCollection<Item_t>(name));
                    auto bodyFn = this->Block(schema, field.schema, alias, L"#endfor", depth + 1);
                    if (!this->IsCurrentToken(L"#endfor")) {
                        throw TemplateError(this->source, location, L"Expected #endfor");
                    }
                    ++this->index;
                    loopFn = [collection, bodyFn](auto& text, const auto& root, const auto&) {
                        collection.ForEach(root, [&](const auto& item) { bodyFn(text, root, item); });
                    };
                }
            };
            std::apply([&](const auto&... field) { (compileFn(field), ...); }, schema.fields);
            if (!loopFn) {
                throw TemplateError(this->source, location, L"Unknown collection: " + std::wstring{ name });
            }
            return loopFn;
        }

        bool IsCurrentToken(std::wstring_view token) const;
    };
}