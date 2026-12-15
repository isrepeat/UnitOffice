#include <UnitOffice/Templates.Core/TemplateCompiler.h>
#include <UnitOffice/Templates.Core/TemplateParser.h>

#include "TestResources.h"

#include <stdexcept>
#include <iostream>
#include <cstdlib>
#include <string>

namespace bind = unitoffice::bindings::core;
namespace loc = unitoffice::localization::core;
namespace templates = unitoffice::templates::core;

namespace tests {
    struct Sample {
        std::wstring name;
    };

    constexpr auto schema = bind::object<Sample>(
        bind::field<bind::root<Sample>() / &Sample::name>(L"name")
    );

    void CheckComposition() {
        struct Batch {
            Sample primary;
            std::vector<Sample> items;
        };
        constexpr auto batch = bind::root<Batch>();
        constexpr auto batchSchema = bind::object<Batch>(
            bind::field<batch / &Batch::primary>(L"primary", tests::schema),
            bind::collection<batch / &Batch::items>(L"items", tests::schema)
        );
        int calls = 0;
        int loads = 0;
        const templates::Formatters_t formatters{
            { L"count", [&calls](std::wstring_view value) {
                ++calls;
                return std::wstring{ value };
            } },
        };
        const auto document = templates::TemplateParser::st_Parse(
            "<template id='Main'><paragraph>{#let label = [primary.name]|count}"
            "{#if [$label]}{[$label]}{[$label]}{#endif}</paragraph>"
            "<paragraph>{#include Common::Row([primary])}"
            "{#for entry in items}{#let current = entry.[name]}"
            "{#if [$current]}{#include Common::Row}{[$label]}{#endif}{#endfor}</paragraph></template>"
        );
        const auto compiled = templates::TemplateCompiler::st_Compile(
            document,
            batchSchema,
            formatters,
            nullptr,
            [&loads](std::wstring_view id) {
                ++loads;
                if (id == L"Common::Row") {
                    return templates::TemplateParser::st_Parse(
                        "<template id='Common::Row'><paragraph>{#include Name()}</paragraph></template>"
                    );
                }
                return templates::TemplateParser::st_Parse(
                    "<template id='Name'><paragraph>{#let label=[name]}({[$label]})</paragraph></template>"
                );
            }
        );
        if (compiled.Render({ { L"A" }, { { L"B" }, { L"" }, { L"C" } } }) != L"AA\n(A)(B)A(C)A"
            || compiled.Render({ { L"D" }, {} }) != L"DD\n(D)" || calls != 2 || loads != 2) {
            throw std::logic_error("Unexpected variable scope or include cache");
        }

        // Reject indirect cycles while compiling, even in an inactive branch.
        try {
            templates::TemplateCompiler::st_Compile(
                templates::TemplateParser::st_Parse("<template id='A'><paragraph>{#include B}</paragraph></template>"),
                tests::schema,
                {},
                nullptr,
                [](std::wstring_view) {
                    return templates::TemplateParser::st_Parse(
                        "<template id='B'><paragraph>{#if [name]}{#include A}{#endif}</paragraph></template>",
                        L"B.xml"
                    );
                }
            );
            throw std::logic_error("Expected an include cycle");
        } catch (const templates::TemplateError& error) {
            if (!error.message.starts_with(L"B.xml(") || error.message.find(L"Cyclic include") == std::wstring::npos) {
                throw;
            }
        }
    }

    void CheckLocalization() {
        constexpr loc::ResourceKey book{ L"Tr_TestBook" };
        constexpr loc::ResourceKey genitive{ L"Genitive" };
        constexpr loc::ResourceKey plural{ L"Plural" };
        constexpr auto key = book / genitive / plural;
        static_assert(std::wstring_view{ key } == L"Tr_TestBook_Genitive_Plural");
        const loc::Localization ukrainian{ L"uk-UA", tests::LookupResource };
        const loc::Localization russian{ L"ru-RU", tests::LookupResource };
        if (ukrainian.Find(L"Tr_TestBook::Genitive::Plural") != ukrainian.Get(key)
            || ukrainian.Find(L"Tr_TestBook:Genitive") || ukrainian.Find(L"Tr_TestBook::")) {
            throw std::logic_error("Invalid resource key composition");
        }
        const auto calls = templates::TemplateCompiler::st_Compile(
            templates::TemplateParser::st_Parse(
                "<template id='test'><paragraph>{@Tr_TestTitle|lowerFirstLetter}: "
                "{@Tr_TestTitle|lowerFirstLetter()} {name|lookup(@Tr_TestBook)|lowerFirstLetter()}</paragraph></template>"
            ),
            tests::schema,
            {},
            &ukrainian
        );
        if (calls.Render({ L"Genitive" }) != L"назва: назва книги") {
            throw std::logic_error("Optional formatter parentheses mismatch");
        }

        // Обе формы вызова оставляют выбор значения по умолчанию за форматтером.
        const templates::Formatters_t formatters{
            { L"prefix", [](std::wstring_view value, std::wstring_view prefix = L"#") {
                return std::wstring{ prefix }.append(value);
            } }
        };
        const auto defaults = templates::TemplateCompiler::st_Compile(
            templates::TemplateParser::st_Parse("<template id='test'><paragraph>{name|prefix} {name|prefix()}</paragraph></template>"),
            tests::schema,
            formatters
        );
        if (defaults.Render({ L"42" }) != L"#42 #42") {
            throw std::logic_error("Default formatter argument mismatch");
        }
        const auto document = templates::TemplateParser::st_Parse(
            "<template id='test'><paragraph>{@Tr_TestTitle}: {@Tr_TestBook::Genitive::Plural} "
            "{[name]|format(@Tr_Date::Official)}</paragraph></template>"
        );
        const auto date = Sample{ L"15.12.2026" };
        const auto lookup = templates::TemplateCompiler::st_Compile(
            templates::TemplateParser::st_Parse("<template id='test'><paragraph>{name|lookup(@Tr_TestBook)}</paragraph></template>"),
            tests::schema,
            {},
            &ukrainian
        );
        if (lookup.Render({ L"Genitive" }) != L"книги" || !lookup.Render({}).empty()) {
            throw std::logic_error("Resource lookup mismatch");
        }
        try {
            lookup.Render({ L"Missing" });
            throw std::logic_error("Expected missing resource variant");
        } catch (const templates::TemplateError& templateError) {
            if (templateError.message.find(L"Tr_TestBook::Missing") == std::wstring::npos) {
                throw;
            }
        }
        if (ukrainian.Get(key) != L"книг" || russian.Get(key) != L"книг"
            || templates::TemplateCompiler::st_Compile(document, tests::schema, {}, &ukrainian).Render(date) != L"Назва: книг 15 грудня 2026 року"
            || templates::TemplateCompiler::st_Compile(document, tests::schema, {}, &russian).Render(date) != L"Название: книг 15 декабря 2026 года") {
            throw std::logic_error("Localized template mismatch");
        }

        // Скомпилированный шаблон не зависит от срока жизни каталога.
        const auto compiled = [&] {
            const loc::Localization localization{ L"en-US", { { L"Tr_Date_Official", L"MMMM d, yyyy" }, { L"Tr_Self", L"self" } } };
            return templates::TemplateCompiler::st_Compile(
                templates::TemplateParser::st_Parse(
                    "<template culture='en-US' id='test'><paragraph>"
                    "{#if [name]|isEqualIgnoreCase(@Tr_Self)}yes{#else}{[name]|format(@Tr_Date::Official)}{#endif}</paragraph></template>"
                ),
                tests::schema,
                {},
                &localization
            );
        }();
        if (compiled.Render(date) != L"December 15, 2026" || compiled.Render({ L" Self " }) != L"yes"
            || compiled.Render({ L"31.02.2026" }) != L"31.02.2026" || ukrainian.LowerFirstLetter(L"Їжак") != L"їжак") {
            throw std::logic_error("Localized formatter mismatch");
        }
    }

    void CheckError(std::string_view xml, std::wstring_view expected, int line = 0, int column = 0) {
        try {
            const auto document = templates::TemplateParser::st_Parse(xml, L"sample.xml");
            templates::TemplateCompiler::st_Compile(document, tests::schema);
        } catch (const templates::TemplateError& error) {
            if (!error.message.starts_with(L"sample.xml(") || error.message.find(expected) == std::wstring::npos
                || (line && error.location.line != line) || (column && error.location.column != column)) {
                std::wcerr << error.message << std::endl;
                throw;
            }
            return;
        }
        throw std::logic_error("Expected a template error");
    }
}

int main() {
    ::_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    tests::CheckLocalization();
    tests::CheckComposition();
    tests::CheckError("<template id='t'><paragraph>{[$x]}{#let x=[name]}</paragraph></template>", L"Unknown variable");
    tests::CheckError("<template id='t'><paragraph>{#let x=[name]}{#let x=[name]}</paragraph></template>", L"Duplicate variable");
    tests::CheckError("<template id='t'><paragraph>{#if name}{#let x=name}{#endif}{[$x]}</paragraph></template>", L"Unknown variable");
    tests::CheckError("<template id='t'><paragraph>{#let 2x=name}</paragraph></template>", L"Expected #let");
    tests::CheckError("<template id='t'><paragraph>{#include ../test}</paragraph></template>", L"Invalid template id");
    tests::CheckError("<template id='t'><paragraph>{#include t}</paragraph></template>", L"Cyclic include");
    tests::CheckError("<template id='t'><paragraph>{#include Foo(name)}</paragraph></template>", L"Expected #include");
    tests::CheckError("<template id='t'><paragraph>{#include Missing}</paragraph></template>", L"No loader");
    // После компиляции исходная разметка больше не нужна.
    const auto compiled = templates::TemplateCompiler::st_Compile(
        templates::TemplateParser::st_Parse(
            "<template id='test'>\n"
            "  <paragraph>Ім’я: {name} &amp; {{name}}</paragraph>\n"
            "  <paragraph>\n    Рядок{#space}\n    {name}\n  </paragraph>\n"
            "</template>"
        ),
        tests::schema
    );
    if (compiled.Render({ L"A" }) != L"Ім’я: A & {name}\nРядок A"
        || compiled.Render({ L"{B}" }) != L"Ім’я: {B} & {name}\nРядок {B}") {
        return 1;
    }

    // Разметка склеивает строки, значения полей остаются буквальными.
    const auto layout = templates::TemplateCompiler::st_Compile(
        templates::TemplateParser::st_Parse(
            "<template id='t'><paragraph><![CDATA[\n  A \n  B{#newline}\n"
            "  {#if [name] #and #not [name] #or [name]}{[name]}{#else}empty{#endif}\n"
            "]]></paragraph></template>"
        ),
        tests::schema
    );
    if (layout.Render({ L"{#newline}#_#^" }) != L"AB\n{#newline}#_#^" || layout.Render({ L" " }) != L"AB\nempty") {
        return 2;
    }

    // Проверяем путь, позицию, структуру XML и запрет внешних сущностей.
    tests::CheckError("<template id='t'><paragraph>{@Tr_Missing}</paragraph></template>", L"Unknown resource: Tr_Missing");
    tests::CheckError("<template id='t' culture='uk-UA'><paragraph/></template>", L"Expected localization");
    tests::CheckError("<template id='t'><paragraph>{name|format(@Tr_Missing)}</paragraph></template>", L"Unknown resource");
    tests::CheckError("<template id='t'><paragraph>{name|format:@Tr_Date:Official}</paragraph></template>", L"Unknown formatter");
    tests::CheckError("<template id='t'><paragraph>{@Tr_TestBook:Genitive}</paragraph></template>", L"Expected resource key");
    tests::CheckError("<template id='t'><paragraph>{@Tr_TestBook::::Plural}</paragraph></template>", L"Expected resource key");
    tests::CheckError("<template id='t'><paragraph>{name|format()}</paragraph></template>", L"Expected formatter");
    tests::CheckError("<template id='t'><paragraph>{name|lookup}</paragraph></template>", L"Expected formatter");
    tests::CheckError("<template id='t'><paragraph>{name|format(@Tr_Date}</paragraph></template>", L"Expected formatter");
    tests::CheckError("<template id='t'><paragraph>{name|lookup(@Tr_A,@Tr_B)}</paragraph></template>", L"Expected one resource");
    tests::CheckError("<template id='t'><paragraph>{#if [name]}x</paragraph></template>", L"Expected #endif");
    tests::CheckError("<template id='t'><paragraph>{#else}</paragraph></template>", L"Unexpected directive");
    tests::CheckError("<template id='t'><paragraph>{#for x in missing}{#endfor}</paragraph></template>", L"Unknown collection");
    tests::CheckError("<template id='t'><paragraph>{[name]|bad}</paragraph></template>", L"Unknown formatter");
    tests::CheckError("<template id='t'><paragraph>{#if [name]}x{#else}{[bad]}{#endif}</paragraph></template>", L"unknown field");
    tests::CheckError("<template id='t'>\n  <paragraph>X {bad}</paragraph></template>", L"Available: name", 2, 16);
    tests::CheckError("<template id='t'><paragraph>{name</paragraph></template>", L"Expected {field.path}");
    tests::CheckError("<template id='t'><paragraph>}</paragraph></template>", L"Unexpected");
    tests::CheckError("<template id='t'><other/></template>", L"Expected");
    tests::CheckError("<template id='t'><paragraph></template>", L"XML error");
    tests::CheckError("<!DOCTYPE t SYSTEM 'file:///test'><template id='t'><paragraph/></template>", L"XML error");
}