#include <UnitOffice/Xml.Core/Deserializer.h>

#include "../../Sources/PersonalEventsBuilder.Core/Configuration/Configuration.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Nodes/Personnel.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Hospitals.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Positions.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Names.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Ranks.p.h"

#include <stdexcept>
#include <optional>
#include <cassert>

namespace peb = unitoffice::personaleventsbuilder::core;
namespace xml = unitoffice::xml::core;
namespace refl = unitoffice::reflaction::core;

namespace tests {
    using Configuration_t = peb::configuration::Configuration;
    using Source_t = peb::definitions::nodes::Personnel::Source;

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
        const auto positions = peb::definitions::Positions::source.Resolve(config);
        assert(positions.sql.find(L"FROM [Посади$]") != std::wstring::npos);
        assert(positions.sql.find(L"[Код] AS [code]") != std::wstring::npos);
        assert(peb::definitions::Names::source.Resolve(config).sql.find(L"FROM [АЛФ$]") != std::wstring::npos);
        assert(peb::definitions::Ranks::source.Resolve(config).sql.find(L"FROM [Звання$]") != std::wstring::npos);
        const auto hospitals = peb::definitions::Hospitals::source.Resolve(config);
        assert(hospitals.path.ends_with(L"Установи.xlsx"));
        assert(hospitals.sql.find(L"WHERE [Група установи] = 'Hospital'") != std::wstring::npos);
        assert(hospitals.sql.find(L"[dative]") == std::wstring::npos);

        constexpr auto text = R"xml(
            <Configuration>
                <Excel>
                    <Workbook id="archive" path="old.xlsx"/>
                    <Workbook path="current.xlsx" id="main">
                        <Sheet name="Names$" id="names">
                            <Column name="Number" alias="taxId"/>
                            <Column name="Gen" alias="genitive"/>
                            <Column name="Dat" alias="dative"/>
                            <Column name="Acc" alias="accusative"/>
                        </Sheet>
                        <Sheet name="Особи$" id="personnel">
                            <Column name="ІПН" alias="taxId"/>
                        </Sheet>
                    </Workbook>
                </Excel>
            </Configuration>
        )xml";
        const auto custom = Configuration_t::Parse(text);
        const auto names = peb::definitions::Names::source.Resolve(custom);
        assert(names.sql.find(L"[Gen] AS [genitive]") != std::wstring::npos);
        assert(names.sql.find(L"FROM [Names$]") != std::wstring::npos);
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