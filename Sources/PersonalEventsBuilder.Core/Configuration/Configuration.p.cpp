#include "Configuration.p.h"

#include <UnitOffice/Xml.Core/Deserializer.h>

#include "ConfigurationSchema.p.h"

#include <stdexcept>
#include <set>

namespace unitoffice::personaleventsbuilder::core::configuration {
    namespace details {
        constexpr std::string_view defaultXml = R"xml(
            <Configuration>
                <Excel>
                    <Workbook id="main" path="C:\WORK\Windows\Projects\ExcelPrototype\PROJECTS_EXCEL\workbook\Dependencies\ШПО.xlsx">
                        <Sheet id="personnel" name="ОС$">
                            <Column alias="fullName" name="Прізвище, ім’я, по батькові"/>
                            <Column alias="rank" name="Військове звання фактично"/>
                            <Column alias="taxId" name="ІПН"/>
                        </Sheet>
                        <Sheet id="names" name="АЛФ$">
                            <Column alias="taxId" name="ІПН"/>
                            <Column alias="genitive" name="Родовий"/>
                            <Column alias="dative" name="Давальний"/>
                            <Column alias="accusative" name="Знахідний"/>
                        </Sheet>
                        <Sheet id="ranks" name="Звання$">
                            <Column alias="rank" name="Звання"/>
                            <Column alias="genitive" name="Родовий"/>
                            <Column alias="dative" name="Давальний"/>
                            <Column alias="accusative" name="Знахідний"/>
                        </Sheet>
                        <Sheet id="positions" name="Посади$">
                            <Column alias="code" name="Код"/>
                            <Column alias="title" name="Назва"/>
                            <Column alias="genitive" name="Родовий"/>
                            <Column alias="dative" name="Давальний"/>
                            <Column alias="accusative" name="Знахідний"/>
                        </Sheet>
                    </Workbook>
                    <Workbook id="institutions" path="C:\WORK\Windows\Projects\ExcelPrototype\PROJECTS_EXCEL\workbook\Dependencies\Установи.xlsx">
                        <Sheet id="hospitals" name="Лікувальні Заклади$B5:F1048576">
                            <Column alias="name" name="Назва"/>
                            <Column alias="group" name="Група установи"/>
                            <Column alias="genitive" name="Родовий"/>
                            <Column alias="accusative" name="Знахідний"/>
                        </Sheet>
                    </Workbook>
                </Excel>
            </Configuration>
        )xml";

        void RequireValue(std::wstring_view value) {
            if (value.find_first_not_of(L" \t\r\n") == value.npos) {
                throw std::invalid_argument("Empty configuration attribute");
            }
        }

        void Validate(const ExcelConfig& excelConfig) {
            std::set<std::wstring_view> books;
            for (const auto& book : excelConfig.workbooks) {
                details::RequireValue(book.id);
                details::RequireValue(book.path);
                if (!books.insert(book.id).second) {
                    throw std::invalid_argument("Duplicate workbook id");
                }
                std::set<std::wstring_view> sheets;
                for (const auto& sheet : book.sheets) {
                    details::RequireValue(sheet.id);
                    details::RequireValue(sheet.name);
                    if (!sheets.insert(sheet.id).second) {
                        throw std::invalid_argument("Duplicate sheet id");
                    }
                    std::set<std::wstring_view> aliases;
                    for (const auto& column : sheet.columns) {
                        details::RequireValue(column.alias);
                        details::RequireValue(column.name);
                        if (!aliases.insert(column.alias).second) {
                            throw std::invalid_argument("Duplicate column alias");
                        }
                    }
                }
            }
        }
    } // namespace details

    const SheetConfig& WorkbookConfig::GetSheet(std::wstring_view id) const & {
        for (const auto& sheet : this->sheets) {
            if (sheet.id == id) {
                return sheet;
            }
        }
        throw std::out_of_range("Unknown sheet id");
    }

    const WorkbookConfig& Configuration::GetWorkbook(std::wstring_view id) const & {
        for (const auto& book : this->excel.workbooks) {
            if (book.id == id) {
                return book;
            }
        }
        throw std::out_of_range("Unknown workbook id");
    }

    Configuration Configuration::Parse(std::string_view xmlText) {
        auto config = xml::core::Deserialize(xmlText, L"Configuration", ConfigurationSchema::root);
        details::Validate(config.excel);
        return config;
    }

    Configuration Configuration::LoadDefault() {
        return Configuration::Parse(details::defaultXml);
    }
}