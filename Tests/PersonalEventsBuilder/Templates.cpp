#include <UnitOffice/Templates.Core/TemplateCompiler.h>
#include <UnitOffice/Templates.Core/TemplateParser.h>

#include <stdexcept>
#include <iostream>
#include <string>

namespace bind = unitoffice::bindings::core;
namespace templates = unitoffice::templates::core;

namespace tests {
    struct Sample {
        std::wstring name;
    };

    constexpr auto schema = bind::object<Sample>(
        bind::field<bind::root<Sample>() / &Sample::name>(L"name")
    );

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
    // После компиляции исходная разметка больше не нужна.
    const auto compiled = templates::TemplateCompiler::st_Compile(
        templates::TemplateParser::st_Parse(
            "<template id='test'>\n"
            "  <paragraph>Ім’я: {name} &amp; {{name}}</paragraph>\n"
            "  <paragraph>\n    Рядок\n    {name}\n  </paragraph>\n"
            "</template>"
        ),
        tests::schema
    );
    if (compiled.Render({ L"A" }) != L"Ім’я: A & {name}\nРядок A"
        || compiled.Render({ L"{B}" }) != L"Ім’я: {B} & {name}\nРядок {B}") {
        return 1;
    }

    // Проверяем путь, позицию, структуру XML и запрет внешних сущностей.
    tests::CheckError("<template id='t'>\n  <paragraph>X {bad}</paragraph></template>", L"Available: name", 2, 16);
    tests::CheckError("<template id='t'><paragraph>{name</paragraph></template>", L"Expected {field.path}");
    tests::CheckError("<template id='t'><paragraph>}</paragraph></template>", L"Unexpected");
    tests::CheckError("<template id='t'><other/></template>", L"Expected");
    tests::CheckError("<template id='t'><paragraph></template>", L"XML error");
    tests::CheckError("<!DOCTYPE t SYSTEM 'file:///test'><template id='t'><paragraph/></template>", L"XML error");
}