#include "UnitOffice/Templates.Core/TemplateCompiler.h"

namespace unitoffice::templates::core {
    namespace details {
        bool IsIdentifier(std::wstring_view name) {
            constexpr std::wstring_view letters = L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_";
            return !name.empty() && letters.find(name.front()) != letters.npos
                && name.find_first_not_of(L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789") == name.npos;
        }

        std::wstring FormatDate(const localization::core::Localization& localization, std::wstring_view key, std::wstring_view value) {
            if (value.size() != 10 || value[2] != L'.' || value[5] != L'.') {
                return std::wstring{ value };
            }
            const auto numberFn = [](std::wstring_view digits) {
                unsigned result = 0;
                for (const auto digit : digits) {
                    if (digit < L'0' || digit > L'9') {
                        return 0u;
                    }
                    result = result * 10 + (digit - L'0');
                }
                return result;
            };
            const auto day = numberFn(value.substr(0, 2));
            const auto month = numberFn(value.substr(3, 2));
            const auto year = numberFn(value.substr(6));
            const auto date = std::chrono::year{ static_cast<int>(year) } / month / day;
            if (year < 1601 || !date.ok()) {
                return std::wstring{ value };
            }
            return localization.FormatDate(key, date);
        }
    } // namespace details

    std::size_t TemplateCompiler::FindVariable(std::wstring_view name, Location location) const {
        const auto& names = this->variables.names;
        for (std::size_t slot = 0; slot < names.size(); ++slot) {
            if (names[slot] == name) {
                return slot;
            }
        }
        throw TemplateError(this->source, location, L"Unknown variable: " + std::wstring{ name });
    }

    std::pair<std::wstring, std::wstring_view> TemplateCompiler::Declaration(std::wstring_view header, Location location) const {
        const auto equals = header.find(L'=');
        const auto left = header.substr(0, equals);
        const auto name = left.substr(0, left.find_last_not_of(L" \t") + 1);
        const auto start = equals == header.npos ? header.npos : header.find_first_not_of(L" \t", equals + 1);
        if (!details::IsIdentifier(name) || start == header.npos) {
            throw TemplateError(this->source, location, L"Expected #let name = expression");
        }
        for (const auto& active : this->variables.names) {
            if (active == name) {
                throw TemplateError(this->source, location, L"Duplicate variable: " + active);
            }
        }
        return { std::wstring{ name }, header.substr(start) };
    }

    std::pair<const Template&, std::wstring_view> TemplateCompiler::Include(std::wstring_view header, Location location) const {
        // Parse the optional object argument independently from the template id.
        const auto open = header.find(L'(');
        const auto id = header.substr(0, open);
        std::wstring_view path;
        if (open != header.npos && header.substr(open) != L"()") {
            const auto argument = header.substr(open);
            if (!argument.starts_with(L"([") || !argument.ends_with(L"])") || argument.size() <= 4) {
                throw TemplateError(this->source, location, L"Expected #include Id([object])");
            }
            path = argument.substr(2, argument.size() - 4);
            if (path.ends_with(L'.') || path.find_first_of(L"()[]") != path.npos) {
                throw TemplateError(this->source, location, L"Invalid include argument");
            }
        }

        // Never forward file paths or empty namespace segments to a loader.
        auto remaining = id;
        while (true) {
            const auto separator = remaining.find(L"::");
            if (!details::IsIdentifier(remaining.substr(0, separator))) {
                throw TemplateError(this->source, location, L"Invalid template id: " + std::wstring{ id });
            }
            if (separator == remaining.npos) {
                break;
            }
            remaining.remove_prefix(separator + 2);
        }
        for (const auto active : this->compilation.active) {
            if (active == id) {
                throw TemplateError(this->source, location, L"Cyclic include: " + std::wstring{ id });
            }
        }

        // Cache parsed documents only for this compilation and rebind each call to its own schema.
        auto& documents = this->compilation.documents;
        if (const auto found = documents.find(id); found != documents.end()) {
            return { found->second, path };
        }
        if (!this->compilation.loadFn) {
            throw TemplateError(this->source, location, L"No loader for template: " + std::wstring{ id });
        }
        auto document = this->compilation.loadFn(id);
        if (document.id != id) {
            throw TemplateError(document.source, {}, L"Expected template id: " + std::wstring{ id });
        }
        const auto entry = documents.emplace(std::wstring{ id }, std::move(document));
        return { entry.first->second, path };
    }

    std::wstring TemplateCompiler::Resource(std::wstring_view key, Location location) const {
        if (!localization::core::Localization::st_IsValidKey(key)) {
            throw TemplateError(this->source, location, L"Expected resource key with :: between variants");
        }
        if (this->compilation.localization) {
            if (const auto value = this->compilation.localization->Find(key)) {
                return *value;
            }
        }
        throw TemplateError(this->source, location, L"Unknown resource: " + std::wstring{ key });
    }

    FormatterFn_t TemplateCompiler::Formatter(std::wstring_view name, Location location) const {
        // Для форматтеров без аргументов допустимы обе записи: initials и initials().
        if (name.ends_with(L"()") && name.find(L'(') == name.size() - 2) {
            name.remove_suffix(2);
        }
        const auto found = this->compilation.formatters.find(name);
        if (found != this->compilation.formatters.end()) {
            return found->second;
        }
        if (name == L"lowerFirstLetter" && this->compilation.localization) {
            return [context = *this->compilation.localization](std::wstring_view value) {
                return context.LowerFirstLetter(value);
            };
        }

        // Ресурс проверяется один раз при компиляции, включая неактивные ветви.
        const auto separator = name.find(L'(');
        if (separator != name.npos) {
            const auto operation = name.substr(0, separator);
            const auto arguments = name.substr(separator);
            if (!arguments.starts_with(L"(@") || !arguments.ends_with(L')') || arguments.size() <= 3) {
                throw TemplateError(this->source, location, L"Expected formatter(@resource)");
            }
            const auto key = arguments.substr(2, arguments.size() - 3);
            if (key.find_first_of(L"(),@ \t") != key.npos || !localization::core::Localization::st_IsValidKey(key)) {
                throw TemplateError(this->source, location, L"Expected one resource argument");
            }
            if (operation == L"lookup" && !key.empty() && this->compilation.localization) {
                return [context = *this->compilation.localization, key = std::wstring{ key }, source = std::wstring{ this->source }, location](std::wstring_view value) {
                    if (value.empty()) {
                        return std::wstring{};
                    }
                    const auto translation = context.Find(key, value);
                    if (!translation) {
                        throw TemplateError(source, location, L"Unknown resource variant: " + key + L"::" + std::wstring{ value });
                    }
                    return *translation;
                };
            }
            const auto argument = this->Resource(key, location);
            if (operation == L"format") {
                return [context = *this->compilation.localization, key = std::wstring{ key }](std::wstring_view value) {
                    return details::FormatDate(context, key, value);
                };
            }
            if (operation == L"isEqualIgnoreCase") {
                return [context = *this->compilation.localization, argument](std::wstring_view value) {
                    const auto start = value.find_first_not_of(L" \t\r\n");
                    if (start != value.npos) {
                        value = value.substr(start, value.find_last_not_of(L" \t\r\n") - start + 1);
                    }
                    return context.IsEqualIgnoreCase(value, argument) ? L"1" : L"";
                };
            }
        }
        if (name == L"format" || name == L"lookup" || name == L"isEqualIgnoreCase") {
            throw TemplateError(this->source, location, L"Expected formatter(@resource)");
        }
        throw TemplateError(this->source, location, L"Unknown formatter: " + std::wstring{ name });
    }

    bool TemplateCompiler::IsCurrentToken(std::wstring_view token) const {
        if (this->index == this->paragraph.size()) {
            return false;
        }
        const auto* placeholder = std::get_if<Placeholder>(&this->paragraph[this->index]);
        return placeholder && placeholder->path == token;
    }

    std::vector<FormatterFn_t> TemplateCompiler::ParseFormatters(std::wstring_view expression, Location location) const {
        std::vector<FormatterFn_t> chain;
        for (auto separator = expression.find(L'|'); separator != expression.npos; separator = expression.find(L'|')) {
            expression.remove_prefix(separator + 1);
            const auto name = expression.substr(0, expression.find(L'|'));
            chain.push_back(this->Formatter(name, location));
        }
        return chain;
    }

    std::wstring TemplateCompiler::st_Describe(const reflaction::core::BindingError& bindingError) {
        using Code_t = reflaction::core::BindingErrorCode;
        std::wstring message = L"{" + bindingError.path + L"}: ";
        switch (bindingError.code) {
        case Code_t::InvalidPath:
            message += L"invalid path";
            break;
        case Code_t::UnknownField:
            message += L"unknown field";
            break;
        case Code_t::NotObject:
            message += L"expected object";
            break;
        case Code_t::CollectionScopeRequired:
            message += L"collection requires iteration";
            break;
        case Code_t::OptionalRequired:
            message += L"optional value requires a fallback";
            break;
        default:
            message += L"expected text";
            break;
        }
        message += L" at '" + std::wstring{ bindingError.SegmentName() } + L"'";
        if (!bindingError.availableNames.empty()) {
            message += L". Available:";
            for (const auto& name : bindingError.availableNames) {
                message += L" " + name;
            }
        }
        return message;
    }
}