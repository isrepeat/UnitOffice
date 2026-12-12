#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include "FormDescription.p.h"

#include <string_view>
#include <algorithm>
#include <stdexcept>
#include <utility>
#include <limits>
#include <array>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        struct CandidateColumn {
            enums::RegionId field;
            const wchar_t* title;
            std::wstring CandidateRecord::*member;
        };

        constexpr CandidateColumn candidateColumns[] = {
            { enums::RegionId::FieldName, L"Tr_CandidateColumnName", &CandidateRecord::name },
            { enums::RegionId::FieldRank, L"Tr_Field_person_rank", &CandidateRecord::rank },
            { enums::RegionId::FieldDocumentType, L"Tr_CandidateColumnDocumentType", &CandidateRecord::documentType },
            { enums::RegionId::FieldHospital, L"Tr_Field_hospital", &CandidateRecord::sourcePlace },
            { enums::RegionId::FieldDestinationPlace, L"Tr_Field_destinationPlace_name", nullptr },
            { enums::RegionId::FieldEventPlace, L"Tr_CandidateColumnEventPlace", &CandidateRecord::eventPlace },
            { enums::RegionId::FieldArrivalDate, L"Tr_CandidateColumnArrivalDate", &CandidateRecord::arrivalDate },
            { enums::RegionId::FieldDepartureTerm, L"Tr_CandidateColumnDepartureTerm", &CandidateRecord::departureTerm },
            { enums::RegionId::FieldStatusChangeDate, L"Tr_Field_status_changeDate", &CandidateRecord::statusChangeDate },
        };

        constexpr int fieldHeight = 3;
        using Layout_t = grid::GridLayout<forms::FormRegionData_t>;
        using Group_t = grid::GridGroup<forms::FormRegionData_t>;

        static Group_t st_CreateFieldGroup(enums::GroupId groupId, std::span<const form::Field> fields, enums::Placement placement) {
            Group_t group{ groupId, {} };
            for (const auto& field : fields) {
                group.items.push_back({
                    .id = field.regionId,
                    .region = {
                        .bounds = { field.column, 0, field.width, fieldHeight },
                        .data = forms::FormFieldData{
                            .id = field.regionId,
                            .caption = forms::GetCaption(field.regionId),
                            .placement = placement,
                        },
                        .presentation = { .showBackgroundGridLines = false },
                    },
                });
            }
            return group;
        }

        struct FormComposition {
            std::span<const form::Field> primary;
            std::span<const form::Extension> extensions;
            std::span<const form::Button> buttons;

            forms::FormLayout_t CreateLayout(std::span<const enums::GroupId> groups) const {
                // Keep the same horizontal extent in every mode.
                forms::FormLayout_t data{};
                data.contentBounds = { -3, 0, 18, fieldHeight };
                Layout_t layout{ data };
                const auto root = layout.Add(st_CreateFieldGroup(enums::GroupId::Form, this->primary, enums::Placement::Primary), grid::GridPoint{ 0, 0 });

                // Place the nearest group first on each side of the main row.
                auto left = root;
                for (auto it = groups.rbegin(); it != groups.rend(); ++it) {
                    const auto& extension = this->FindExtension(*it);
                    if (extension.placement == enums::Placement::Left) {
                        left = layout.Add(
                            st_CreateFieldGroup(extension.groupId, extension.fields, extension.placement),
                            grid::GridPlacement{ left, enums::GridDirection::Left }
                        );
                    }
                }
                auto right = root;
                for (const auto id : groups) {
                    const auto& extension = this->FindExtension(id);
                    if (extension.placement == enums::Placement::Right) {
                        right = layout.Add(
                            st_CreateFieldGroup(extension.groupId, extension.fields, extension.placement),
                            grid::GridPlacement{ right, enums::GridDirection::Right }
                        );
                    }
                }

                // Attach the action and the initial document instances.
                for (const auto& button : this->buttons) {
                    layout.Add(button.CreateGroup(), button.gridPlacement);
                }
                for (const auto id : groups) {
                    const auto& extension = this->FindExtension(id);
                    if (extension.placement == enums::Placement::Below) {
                        this->AppendBelow(data, id);
                    }
                }
                return data;
            }

            void AppendBelow(forms::FormLayout_t& data, enums::GroupId groupId) const {
                const auto& extension = this->FindExtension(groupId);
                Layout_t{ data }.Add(
                    st_CreateFieldGroup(groupId, extension.fields, extension.placement),
                    grid::GridPlacement{
                        .anchor = extension.anchor.value(),
                        .direction = enums::GridDirection::Below,
                        .collisionPolicy = enums::CollisionPolicy::FindFree,
                    }
                );
            }

        private:
            const form::Extension& FindExtension(enums::GroupId id) const {
                const auto found = std::ranges::find(this->extensions, id, &form::Extension::groupId);
                if (found == this->extensions.end()) {
                    throw std::invalid_argument("Unknown form group");
                }
                return *found;
            }
        };
    } // namespace details

    static const details::FormComposition& st_GetFormComposition() {
        static constexpr auto primary = form::row(
            form::field(enums::RegionId::FieldRank, 1),
            form::field(enums::RegionId::FieldName, 1),
            form::field(enums::RegionId::FieldTaxId, 1),
            form::field(enums::RegionId::FieldPositionCode, 1),
            form::field(enums::RegionId::FieldPositionTitle, 1),
            form::field(enums::RegionId::FieldReportRank, 1),
            form::field(enums::RegionId::FieldReportName, 1),
            form::field(enums::RegionId::FieldReportPositionCode, 1),
            form::field(enums::RegionId::FieldIncomingNumber, 1),
            form::field(enums::RegionId::FieldIncomingDate, 1),
            form::field(enums::RegionId::FieldDocumentType, 1),
            form::field(enums::RegionId::FieldDocumentNumber, 1),
            form::field(enums::RegionId::FieldDocumentDate, 1)
        );
        constexpr auto documentAnchor = form::anchor({ enums::GroupId::Form }, enums::RegionId::FieldDocumentType);
        static constexpr std::array buttons{
            form::Button{
                .groupId = enums::GroupId::FormBtnDocument,
                .regionId = enums::RegionId::FieldBtnAddDocument,
                .gridPlacement = { documentAnchor, enums::GridDirection::Above },
            },
        };
        static constexpr auto extensions = form::extensions(
            form::left(
                enums::GroupId::FormHospital,
                form::row(
                    form::field(enums::RegionId::FieldHospital, 1),
                    form::field(enums::RegionId::FieldHospitalShortName, 1)
                )
            ),
            form::left(enums::GroupId::FormEventPlace, form::field(enums::RegionId::FieldEventPlace, 1)),
            form::right(enums::GroupId::FormArrivalDate, form::field(enums::RegionId::FieldArrivalDate, 1)),
            form::right(enums::GroupId::FormDepartureDate, form::field(enums::RegionId::FieldDepartureDate, 1)),
            form::right(enums::GroupId::FormDepartureTerm, form::field(enums::RegionId::FieldDepartureTerm, 1)),
            form::right(enums::GroupId::FormStatusChangeDate, form::field(enums::RegionId::FieldStatusChangeDate, 1)),
            form::below(
                enums::GroupId::FormExDocument,
                documentAnchor,
                form::row(
                    form::field(enums::RegionId::FieldDocumentType, 1),
                    form::field(enums::RegionId::FieldDocumentNumber, 1),
                    form::field(enums::RegionId::FieldDocumentDate, 1)
                )
            )
        );
        static constexpr auto extensionViews = extensions.Views();
        static constexpr details::FormComposition formComposition{
            .primary = primary,
            .extensions = extensionViews,
            .buttons = buttons,
        };
        return formComposition;
    }

    //
    // Api
    //
    forms::FormLayout_t WorkspacePresentation::st_CreateFormLayout(std::span<const enums::GroupId> groups) {
        return st_GetFormComposition().CreateLayout(groups);
    }

    void WorkspacePresentation::st_AppendDocument(forms::FormLayout_t& layout) {
        st_GetFormComposition().AppendBelow(layout, enums::GroupId::FormExDocument);
    }

    grid::GridLayoutData<std::variant<std::monostate, tables::PresentedTable>, grid::RegionKey> WorkspacePresentation::st_CreateCandidateLayout(
        const forms::FormLayout_t& formLayout,
        std::span<const CandidateRecord> candidates
    ) {
        // Повторяем порядок, ширины и промежутки полей верхнего ряда формы.
        std::vector<const forms::FormLayout_t::Region_t*> fields;
        for (const auto& [region, key] : formLayout.entries) {
            const auto* field = std::get_if<forms::FormFieldData>(&region.data);
            if (field && field->placement != enums::Placement::Below) {
                fields.push_back(&region);
            }
        }
        if (fields.empty()) {
            return {};
        }
        std::ranges::sort(fields, {}, [](const auto* field) {
            return field->bounds.x;
        });
        tables::TablePresentation tablePresentation{};
        std::vector<std::wstring> titles;
        std::vector<std::wstring CandidateRecord::*> members;
        int right = fields.front()->bounds.x;
        auto appendColumn = [&](int width, std::wstring_view title, std::wstring CandidateRecord::*member) {
            tablePresentation.columns.push_back({ .index = static_cast<int>(titles.size()), .units = width });
            titles.emplace_back(title);
            members.push_back(member);
        };
        for (const auto* field : fields) {
            const auto& bounds = field->bounds;
            if (bounds.x > right) {
                appendColumn(bounds.x - right, L"", nullptr);
            }
            const auto& data = std::get<forms::FormFieldData>(field->data);
            const auto column = std::ranges::find(details::candidateColumns, data.id, &details::CandidateColumn::field);
            if (column == std::end(details::candidateColumns)) {
                appendColumn(bounds.width, data.caption, nullptr);
            } else {
                appendColumn(bounds.width, column->title, column->member);
            }
            right = bounds.x + bounds.width;
        }
        // Основная строка занимает два деления оси кандидатов, шапка — три.
        constexpr int rowUnits = 2;
        tablePresentation.rows.push_back({ .index = 0, .units = 3 });

        // Для каждого кандидата сохраняем строку и её метаданные в одном порядке.
        using Table_t = unitoffice::excel::core::Table<std::wstring>;
        std::vector<Table_t::Row_t> rows;
        std::vector<std::vector<CandidateExtension_t>> rowExtensions;
        for (const auto& candidate : candidates) {
            auto& row = rows.emplace_back();
            if (rows.size() >= std::numeric_limits<int>::max()) {
                throw std::out_of_range("Candidate row exceeds the supported grid dimensions");
            }
            tablePresentation.rows.push_back({
                .index = static_cast<int>(rows.size()),
                .units = candidate.extensions.empty() ? rowUnits : 2 * rowUnits,
                });
            rowExtensions.push_back(candidate.extensions);
            for (const auto member : members) {
                row.push_back(member ? candidate.*member : std::wstring{});
            }
        }
        tables::CandidateTable table(
            Table_t::st_FromRows(std::move(titles), std::move(rows)),
            std::move(rowExtensions)
        );
        tables::PresentedTable presentedTable(std::move(table), tablePresentation);
        const grid::GridArea tableBounds{
            .x = fields.front()->bounds.x,
            .width = presentedTable.width,
            .height = presentedTable.height,
        };
        grid::GridLayoutData<std::variant<std::monostate, tables::PresentedTable>, grid::RegionKey> gridLayoutData{};
        gridLayoutData.gridBounds = tableBounds;
        gridLayoutData.contentBounds = tableBounds;
        gridLayoutData.entries.push_back({
            .region = {
                .bounds = tableBounds,
                .data = std::move(presentedTable),
                .presentation = { .showBackgroundGridLines = false },
            },
            .key = grid::RegionKey{ { enums::GroupId::Candidates }, enums::RegionId::CandidatesTable },
        });
        return gridLayoutData;
    }
}