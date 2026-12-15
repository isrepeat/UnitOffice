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

    using IncludeLoaderFn_t = std::function<Template(std::wstring_view)>;

    namespace details {
        struct RenderState {
            std::wstring text;
            std::vector<std::wstring> values;
        };
    }

    template<class TRoot>
    class CompiledTemplate {
    public:
        using RenderFn_t = std::function<void(details::RenderState&, const TRoot&, const TRoot&)>;

        explicit CompiledTemplate(std::vector<RenderFn_t> parts, std::size_t slots)
            : parts{ std::move(parts) }, slots{ slots } {
        }

        std::wstring Render(const TRoot& root) const {
            details::RenderState state;
            state.values.resize(this->slots);
            for (const auto& renderFn : this->parts) {
                renderFn(state, root, root);
            }
            return std::move(state.text);
        }

    private:
        std::vector<RenderFn_t> parts;
        std::size_t slots;
    };

    class TemplateCompiler {
    public:
        template<class TSchema>
        static CompiledTemplate<typename TSchema::Root_t> st_Compile(
            const Template& document,
            const TSchema& schema,
            const Formatters_t& formatters = {},
            const localization::core::Localization* localization = nullptr,
            const IncludeLoaderFn_t& loadFn = {}
        ) {
            Compilation compilation{ formatters, localization, loadFn };
            return st_CompileDocument(document, schema, compilation, 0);
        }

    private:
        struct Compilation {
            const Formatters_t& formatters;
            const localization::core::Localization* localization;
            const IncludeLoaderFn_t& loadFn;
            std::map<std::wstring, Template, std::less<>> documents;
            std::vector<std::wstring_view> active;
            std::size_t expandedParts{};
        };

        struct Variables {
            std::vector<std::wstring> names;
            std::size_t slots{};
        };

        template<class TSchema>
        static CompiledTemplate<typename TSchema::Root_t> st_CompileDocument(
            const Template& document,
            const TSchema& schema,
            Compilation& compilation,
            int depth
        ) {
            if (!document.culture.empty() && (!compilation.localization || compilation.localization->Culture() != document.culture)) {
                throw TemplateError(document.source, {}, L"Expected localization for " + document.culture);
            }
            compilation.active.push_back(document.id);
            Variables variables;
            using Compiled_t = CompiledTemplate<typename TSchema::Root_t>;
            std::vector<typename Compiled_t::RenderFn_t> parts;
            for (const auto& paragraph : document.paragraphs) {
                if (&paragraph != &document.paragraphs.front()) {
                    parts.emplace_back([](auto& state, const auto&, const auto&) {
                        state.text += L'\n';
                    });
                }
                TemplateCompiler compiler{ document.source, paragraph, compilation, variables };
                parts.emplace_back(compiler.Block(schema, schema, {}, {}, depth));
            }
            compilation.active.pop_back();
            return Compiled_t{ std::move(parts), variables.slots };
        }

        template<class TRoot, class TItem>
        using RenderFn_t = std::function<void(details::RenderState&, const TRoot&, const TItem&)>;

        template<class TRoot, class TItem>
        using ReadFn_t = std::function<std::wstring(const details::RenderState&, const TRoot&, const TItem&)>;

        std::wstring_view source;
        const Paragraph_t& paragraph;
        Compilation& compilation;
        Variables& variables;
        std::size_t index{};

        TemplateCompiler(std::wstring_view source, const Paragraph_t& paragraph, Compilation& compilation, Variables& variables)
            : source{ source }, paragraph{ paragraph }, compilation{ compilation }, variables{ variables } {
        }

        std::size_t FindVariable(std::wstring_view name, Location location) const;
        std::pair<std::wstring, std::wstring_view> Declaration(std::wstring_view header, Location location) const;
        std::pair<const Template&, std::wstring_view> Include(std::wstring_view header, Location location) const;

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
            if (path.starts_with(L"[$") && path.ends_with(L']')) {
                const auto slot = this->FindVariable(path.substr(2, path.size() - 3), location);
                readFn = [slot](const auto& state, const auto&, const auto&) {
                    return state.values[slot];
                };
            } else if (path.starts_with(L'@')) {
                readFn = [value = this->Resource(path.substr(1), location)](const auto&, const auto&, const auto&) { return value; };
            } else if (!alias.empty() && path.starts_with(alias) && path.substr(alias.size()).starts_with(L'.')) {
                const auto binding = this->Resolve(scope, path.substr(alias.size() + 1), location);
                readFn = [binding](const auto&, const auto&, const auto& item) { return std::wstring{ binding.Read(item) }; };
            } else {
                const auto binding = this->Resolve(schema, path, location);
                readFn = [binding](const auto&, const auto& root, const auto&) { return std::wstring{ binding.Read(root) }; };
            }
            return [readFn, chain = this->ParseFormatters(expression, location)](const auto& state, const auto& root, const auto& item) {
                auto value = readFn(state, root, item);
                for (const auto& formatFn : chain) {
                    value = formatFn(value);
                }
                return value;
            };
        }

        template<class TSchema, class TScope>
        auto Condition(const TSchema& schema, const TScope& scope, std::wstring_view alias, std::wstring_view expression, Location location) const {
            using TestFn_t = std::function<bool(const details::RenderState&, const typename TSchema::Root_t&, const typename TScope::Root_t&)>;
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
                groups.back().emplace_back([readFn, negate](const auto& state, const auto& root, const auto& item) {
                    return (readFn(state, root, item).find_first_not_of(L" \t\r\n") != std::wstring::npos) != negate;
                });
                if (end == expression.npos) {
                    break;
                }
                if (end == orAt) {
                    groups.emplace_back();
                }
                expression.remove_prefix(end + (end == orAt ? 5 : 6));
            }
            return [groups = std::move(groups)](const auto& state, const auto& root, const auto& item) {
                for (const auto& group : groups) {
                    bool matches = true;
                    for (const auto& testFn : group) {
                        if (!testFn(state, root, item)) {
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
            const auto outerSize = this->variables.names.size();
            std::vector<PartFn_t> parts;
            while (this->index < this->paragraph.size()) {
                if (++this->compilation.expandedParts > 65536) {
                    throw TemplateError(this->source, {}, L"Template expansion limit exceeded");
                }
                const auto& part = this->paragraph[this->index];
                if (const auto* literal = std::get_if<std::wstring>(&part)) {
                    parts.emplace_back([value = *literal](auto& state, const auto&, const auto&) { state.text += value; });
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
                if (token.starts_with(L"#let ")) {
                    auto [name, expression] = this->Declaration(token.substr(5), location);
                    auto readFn = this->Expression(schema, scope, alias, expression, location);
                    const auto slot = this->variables.names.size();
                    this->variables.names.push_back(std::move(name));
                    if (this->variables.slots <= slot) {
                        this->variables.slots = slot + 1;
                    }
                    parts.emplace_back([slot, readFn = std::move(readFn)](auto& state, const auto& root, const auto& item) {
                        state.values[slot] = readFn(state, root, item);
                    });
                } else if (token.starts_with(L"#include ")) {
                    const auto [document, path] = this->Include(token.substr(9), location);
                    if (!alias.empty() && (path.empty() || path == alias || (path.starts_with(alias) && path.substr(alias.size()).starts_with(L'.')))) {
                        const auto tail = path.size() > alias.size() ? path.substr(alias.size() + 1) : std::wstring_view{};
                        auto renderFn = this->CompileInclude(document, scope, tail, location, depth + 1);
                        parts.emplace_back([renderFn = std::move(renderFn)](auto& state, const auto&, const auto& item) {
                            state.text += renderFn(item);
                        });
                    } else {
                        auto renderFn = this->CompileInclude(document, schema, path, location, depth + 1);
                        parts.emplace_back([renderFn = std::move(renderFn)](auto& state, const auto& root, const auto&) {
                            state.text += renderFn(root);
                        });
                    }
                } else if (token.starts_with(L"#if ")) {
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
                    parts.emplace_back([conditionFn = std::move(conditionFn), thenFn = std::move(thenFn), elseFn = std::move(elseFn)](auto& state, const auto& root, const auto& item) {
                        if (conditionFn(state, root, item)) {
                            thenFn(state, root, item);
                        } else if (elseFn) {
                            elseFn(state, root, item);
                        }
                    });
                } else if (token.starts_with(L"#for ") && alias.empty()) {
                    parts.emplace_back(this->Loop(schema, scope, token.substr(5), location, depth));
                } else if (token.starts_with(L'#')) {
                    throw TemplateError(this->source, location, L"Unexpected directive: " + placeholder.path);
                } else {
                    auto readFn = this->Expression(schema, scope, alias, token, location);
                    parts.emplace_back([readFn](auto& state, const auto& root, const auto& item) { state.text += readFn(state, root, item); });
                }
            }
            if (!closing.empty()) {
                this->variables.names.resize(outerSize);
            }
            return [parts = std::move(parts)](auto& state, const auto& root, const auto& item) {
                for (const auto& renderFn : parts) {
                    renderFn(state, root, item);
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
                    loopFn = [collection, bodyFn = std::move(bodyFn)](auto& state, const auto& root, const auto&) {
                        collection.ForEach(root, [&](const auto& item) { bodyFn(state, root, item); });
                    };
                }
            };
            std::apply([&](const auto&... field) { (compileFn(field), ...); }, schema.fields);
            if (!loopFn) {
                throw TemplateError(this->source, location, L"Unknown collection: " + std::wstring{ name });
            }
            return loopFn;
        }

        template<class TSchema>
        std::function<std::wstring(const typename TSchema::Root_t&)> CompileInclude(
            const Template& document,
            const TSchema& schema,
            std::wstring_view path,
            Location location,
            int depth
        ) {
            if (path.empty()) {
                return [compiled = st_CompileDocument(document, schema, this->compilation, depth)](const auto& root) {
                    return compiled.Render(root);
                };
            }

            // Only published object fields can become the root of a fragment.
            const auto separator = path.find(L'.');
            const auto name = path.substr(0, separator);
            std::function<std::wstring(const typename TSchema::Root_t&)> renderFn;
            auto visitFn = [&]<class TField>(const TField& field) {
                if constexpr (TField::kind == bindings::core::enums::FieldKind::Object) {
                    if (field.name != name) {
                        return;
                    }
                    const auto tail = separator == path.npos ? std::wstring_view{} : path.substr(separator + 1);
                    auto childFn = this->CompileInclude(document, field.schema, tail, location, depth);
                    renderFn = [childFn = std::move(childFn)](const auto& root) {
                        const auto& child = typename TField::Path_t{}.Get(root);
                        if constexpr (TField::Member_t::isOptional) {
                            return child ? childFn(*child) : std::wstring{};
                        } else {
                            return childFn(child);
                        }
                    };
                }
            };
            std::apply([&](const auto&... field) {
                (visitFn(field), ...);
            }, schema.fields);
            if (!renderFn) {
                throw TemplateError(this->source, location, L"Expected object: " + std::wstring{ path });
            }
            return renderFn;
        }

        bool IsCurrentToken(std::wstring_view token) const;
    };
}