#include <UnitOffice/Xml.Core/Deserializer.h>

#include "../../Sources/PersonalEventsBuilder.Core/Configuration/Configuration.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Personnel.p.h"

#include <stdexcept>
#include <optional>
#include <cassert>

namespace peb = unitoffice::personaleventsbuilder::core;
namespace xml = unitoffice::xml::core;
namespace refl = unitoffice::reflaction::core;

namespace tests {
    using Configuration_t = peb::configuration::Configuration;
    using Source_t = peb::definitions::Personnel::Source;

    void CheckMapping() {
        struct Settings {
            std::wstring title;
            int count;
            bool enabled;
            std::optional<std::wstring> description;
        };
        constexpr auto title = xml::attribute(L"title", &Settings::title);
        constexpr auto schema = refl::object<Settings>(
            title,
            xml::attribute(L"count", &Settings::count),
            xml::attribute(L"enabled", &Settings::enabled),
            xml::attribute(L"description", &Settings::description)
        );
        auto settings = xml::Deserialize(R"(<Settings title="A &amp; B" count="42" enabled="true"/>)", L"Settings", schema);
        assert(settings.title == L"A & B" && !settings.description);
        assert(settings.count == 42 && settings.enabled);
        try {
            xml::Deserialize(R"(<Settings title="test" count="42x" enabled="true"/>)", L"Settings", schema);
            assert(false);
        } catch (const std::invalid_argument& error) {
            assert(std::string_view{ error.what() }.find("count") != std::string_view::npos);
        }
        assert(refl::Bind(settings, title).Set(L"new"));
        assert(std::get<0>(schema.Resolve<std::wstring>(L"title")).Get(settings) == L"new");
    }

    void CheckSources() {
        const auto config = Configuration_t::LoadDefault();
        const auto source = Source_t::Resolve(config, Source_t::Queries::load);
        assert(source.path.ends_with(L"ШПО.xlsx") && source.id == L"personnel");
        assert(source.sql.find(L"FROM [ОС$]") != std::wstring::npos);
        assert(source.sql.find(L"[Прізвище, ім’я, по батькові] AS [fullName]") != std::wstring::npos);
        assert(source.sql.find(L"[Код посади] AS [positionCode]") != std::wstring::npos);
        assert(config.GetWorkbook(L"main").GetSheet(L"positions").columns.size() == 2);

        constexpr auto text = R"xml(
            <Configuration>
                <Excel>
                    <Workbook id="archive" path="old.xlsx"/>
                    <Workbook path="current.xlsx" id="main">
                        <Sheet name="Особи$" id="personnel">
                            <Column name="ІПН" alias="taxId"/>
                        </Sheet>
                    </Workbook>
                </Excel>
            </Configuration>
        )xml";
        const auto custom = Configuration_t::Parse(text);
        const auto filtered = Source_t::Resolve(custom, Source_t::Queries::findByTaxId);
        assert(filtered.path == L"current.xlsx");
        assert(filtered.sql.find(L"FROM [Особи$]") != std::wstring::npos);
        assert(filtered.sql.find(L"[ІПН] AS [taxId]") != std::wstring::npos);
        assert(filtered.sql.find(L"WHERE [ІПН] = ?") != std::wstring::npos);
        assert(filtered.sql.find(L"[ПІБ] AS [fullName]") != std::wstring::npos);
    }

    void Reject(std::string_view text) {
        try {
            Configuration_t::Parse(text);
            assert(false);
        } catch (const std::invalid_argument&) {
        }
    }
}

int main() {
    tests::CheckMapping();
    tests::CheckSources();
    tests::Reject("<Other/>");
    tests::Reject("<Configuration/>");
    tests::Reject("<Configuration><Excel></Configuration>");
    tests::Reject("<Configuration><Excel/><Excel/></Configuration>");
    tests::Reject("<Configuration><Excel><Unknown/></Excel></Configuration>");
    tests::Reject("<!DOCTYPE Configuration><Configuration><Excel/></Configuration>");
    tests::Reject(R"(<Configuration><Excel><Workbook id="main"/></Excel></Configuration>)");
    tests::Reject(R"(<Configuration><Excel><Workbook id="a" path="a"/><Workbook id="a" path="b"/></Excel></Configuration>)");
    tests::Reject(R"(<Configuration><Excel><Workbook id="a" path="a"><Sheet id="b" name="s">
        <Column name="x" alias="x"/><Column name="y" alias="x"/>
    </Sheet></Workbook></Excel></Configuration>)");
}