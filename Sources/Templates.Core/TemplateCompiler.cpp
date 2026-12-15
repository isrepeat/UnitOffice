#include "UnitOffice/Templates.Core/TemplateCompiler.h"

namespace unitoffice::templates::core {
    namespace details {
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

    std::wstring TemplateCompiler::Resource(std::wstring_view key, Location location) const {
        if (!localization::core::Localization::st_IsValidKey(key)) {
            throw TemplateError(this->source, location, L"Expected resource key with :: between variants");
        }
        if (this->localization) {
            if (const auto value = this->localization->Find(key)) {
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
        const auto found = this->formatters.find(name);
        if (found != this->formatters.end()) {
            return found->second;
        }
        if (name == L"lowerFirstLetter" && this->localization) {
            return [context = *this->localization](std::wstring_view value) {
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
            if (operation == L"lookup" && !key.empty() && this->localization) {
                return [context = *this->localization, key = std::wstring{ key }, source = std::wstring{ this->source }, location](std::wstring_view value) {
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
                return [context = *this->localization, key = std::wstring{ key }](std::wstring_view value) {
                    return details::FormatDate(context, key, value);
                };
            }
            if (operation == L"isEqualIgnoreCase") {
                return [context = *this->localization, argument](std::wstring_view value) {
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

    std::wstring TemplateCompiler::st_Describe(const bindings::core::BindingError& bindingError) {
        using Code_t = bindings::core::enums::BindingErrorCode;
        std::wstring message = L"{" + bindingError.path + L"}: ";
        switch (bindingError.bindingErrorCode) {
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
        message += L" at '" + bindingError.segmentName + L"'";
        if (!bindingError.availableNames.empty()) {
            message += L". Available:";
            for (const auto& name : bindingError.availableNames) {
                message += L" " + name;
            }
        }
        return message;
    }
}