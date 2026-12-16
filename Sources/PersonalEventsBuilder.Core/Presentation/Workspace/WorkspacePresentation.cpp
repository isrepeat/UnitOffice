#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include <UnitOffice/Reflaction.Core/Path.h>

#include "FormDescription.p.h"

#include <string_view>
#include <algorithm>
#include <stdexcept>
#include <utility>
#include <limits>
#include <array>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace refl = unitoffice::reflaction::core;

    namespace details {
        using Layout_t = grid::GridLayout<forms::FormRegionData_t>;
        using Group_t = grid::GridGroup<forms::FormRegionData_t>;

        static Group_t st_CreateFieldGroup(enums::GroupId groupId, std::span<const form::Field> fields, enums::Placement placement) {
            Group_t group{ groupId, {} };
            for (const auto& field : fields) {
                group.items.push_back({
                    .id = field.regionId,
                    .region = {
                        .bounds = { field.column, 0, field.width, field.height },
                        .data = forms::FormFieldDesc{
                            .caption = field.caption,
                            .placement = placement,
                            .fieldBinding = field.fieldBinding,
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
                forms::FormLayout_t data{};
                data.contentBounds = geometry::formBounds;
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

                // Размещаем кнопки относительно полей формы.
                for (const auto& button : this->buttons) {
                    layout.Add(button.CreateGroup(), button.gridPlacement);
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
        static constexpr refl::Path personPath{ &model::EventDraft::person };
        static constexpr refl::Path reportPath{ &model::EventDraft::report };
        static constexpr auto authorPath = reportPath / &model::Report::author;
        static constexpr refl::Path hospitalPath{ &model::EventDraft::hospital };

        static constexpr form::FieldSpec rank{
            .regionId = enums::RegionId::FieldRank,
            .caption = L"Tr_Field_person_rank",
            .value = personPath / &model::Person::rank,
            .candidate = {
                .value = &CandidateRecord::rank,
                .group = enums::CandidateGroup::Person,
            },
        };
        static constexpr form::FieldSpec name{
            .regionId = enums::RegionId::FieldName,
            .caption = L"Tr_Field_person_fullName",
            .value = personPath / &model::Person::fullName,
            .candidate = {
                .value = &CandidateRecord::name,
                .caption = L"Tr_CandidateColumnName",
                .group = enums::CandidateGroup::Person,
                .search = true,
            },
        };
        static constexpr form::FieldSpec taxId{
            .regionId = enums::RegionId::FieldTaxId,
            .caption = L"Tr_Field_person_taxId",
            .value = personPath / &model::Person::taxId,
            .candidate = {
                .value = &CandidateRecord::taxId,
                .group = enums::CandidateGroup::Person,
            },
        };
        static constexpr form::FieldSpec positionCode{
            .regionId = enums::RegionId::FieldPositionCode,
            .caption = L"Tr_Field_position_code",
            .value = personPath / &model::Person::positionCode,
            .candidate = {
                .value = &CandidateRecord::positionCode,
                .group = enums::CandidateGroup::Person,
            },
        };
        static constexpr form::FieldSpec positionTitle{
            .regionId = enums::RegionId::FieldPositionTitle,
            .caption = L"Tr_Field_position_title",
            .value = personPath / &model::Person::positionTitle,
            .candidate = {
                .value = &CandidateRecord::positionTitle,
                .group = enums::CandidateGroup::Person,
            },
        };
        static constexpr form::FieldSpec reportRank{
            .regionId = enums::RegionId::FieldReportRank,
            .caption = L"Tr_Field_report_rank",
            .value = authorPath / &model::Person::rank,
            .candidate = {
                .value = &CandidateRecord::rank,
                .group = enums::CandidateGroup::ReportAuthor,
            },
        };
        static constexpr form::FieldSpec reportName{
            .regionId = enums::RegionId::FieldReportName,
            .caption = L"Tr_Field_report_fullName",
            .value = authorPath / &model::Person::fullName,
            .candidate = {
                .value = &CandidateRecord::name,
                .group = enums::CandidateGroup::ReportAuthor,
                .search = true,
            },
        };
        static constexpr form::FieldSpec reportPositionCode{
            .regionId = enums::RegionId::FieldReportPositionCode,
            .caption = L"Tr_Field_report_positionCode",
            .value = authorPath / &model::Person::positionCode,
            .candidate = {
                .value = &CandidateRecord::positionCode,
                .group = enums::CandidateGroup::ReportAuthor,
            },
        };
        static constexpr form::FieldSpec incomingNumber{
            .regionId = enums::RegionId::FieldIncomingNumber,
            .caption = L"Tr_Field_incoming_number",
            .value = reportPath / &model::Report::incomingNumber,
        };
        static constexpr form::FieldSpec incomingDate{
            .regionId = enums::RegionId::FieldIncomingDate,
            .caption = L"Tr_Field_incoming_date",
            .value = reportPath / &model::Report::incomingDate,
        };
        static constexpr form::FieldSpec documentType{
            .regionId = enums::RegionId::FieldDocumentType,
            .caption = L"Tr_Field_document_type",
            .value = refl::Path{ &model::Document::type },
            .candidate = {
                .value = &CandidateRecord::documentType,
                .caption = L"Tr_CandidateColumnDocumentType",
            },
        };
        static constexpr form::FieldSpec documentNumber{
            .regionId = enums::RegionId::FieldDocumentNumber,
            .caption = L"Tr_Field_number",
            .value = refl::Path{ &model::Document::number },
        };
        static constexpr form::FieldSpec documentDate{
            .regionId = enums::RegionId::FieldDocumentDate,
            .caption = L"Tr_Field_date",
            .value = refl::Path{ &model::Document::date },
        };
        static constexpr form::FieldSpec hospital{
            .regionId = enums::RegionId::FieldHospital,
            .caption = L"Tr_Field_hospital",
            .value = hospitalPath / &model::Hospital::name,
            .candidate = {
                .value = &CandidateRecord::sourcePlace,
                .group = enums::CandidateGroup::Hospital,
                .search = true,
            },
        };
        static constexpr form::FieldSpec hospitalShortName{
            .regionId = enums::RegionId::FieldHospitalShortName,
            .caption = L"Tr_Field_hospital_shortName",
            .value = hospitalPath / &model::Hospital::shortName,
            .candidate = {
                .value = &CandidateRecord::sourcePlaceShortName,
                .group = enums::CandidateGroup::Hospital,
            },
        };
        static constexpr form::FieldSpec eventPlace{
            .regionId = enums::RegionId::FieldEventPlace,
            .caption = L"Tr_Field_event_place",
            .value = refl::Path{ &model::EventDraft::place },
            .candidate = {
                .value = &CandidateRecord::eventPlace,
                .caption = L"Tr_CandidateColumnEventPlace",
            },
        };
        static constexpr form::FieldSpec arrivalDate{
            .regionId = enums::RegionId::FieldArrivalDate,
            .caption = L"Tr_Field_arrival_date",
            .value = refl::Path{ &model::EventDraft::eventDate },
            .candidate = {
                .value = &CandidateRecord::arrivalDate,
                .caption = L"Tr_CandidateColumnArrivalDate",
            },
        };
        static constexpr form::FieldSpec departureDate{
            .regionId = enums::RegionId::FieldDepartureDate,
            .caption = L"Tr_Field_departure_date",
            .value = refl::Path{ &model::EventDraft::eventDate },
        };
        static constexpr form::FieldSpec departureTerm{
            .regionId = enums::RegionId::FieldDepartureTerm,
            .caption = L"Tr_Field_departure_term",
            .value = refl::Path{ &model::EventDraft::duration },
            .candidate = {
                .value = &CandidateRecord::departureTerm,
                .caption = L"Tr_CandidateColumnDepartureTerm",
            },
        };
        static constexpr form::FieldSpec statusChangeDate{
            .regionId = enums::RegionId::FieldStatusChangeDate,
            .caption = L"Tr_Field_status_changeDate",
            .value = refl::Path{ &model::EventDraft::eventDate },
            .candidate = {
                .value = &CandidateRecord::statusChangeDate,
            },
        };

        constexpr auto primaryRow = form::row<
            rank,
            name,
            taxId,
            positionCode,
            positionTitle,
            reportRank,
            reportName,
            reportPositionCode,
            incomingNumber,
            incomingDate,
            documentType,
            documentNumber,
            documentDate
        >();
        static constexpr auto primary = form::resolve(enums::GroupId::Form, primaryRow);
        constexpr auto documentAnchor = form::anchor({ enums::GroupId::Form }, enums::RegionId::FieldDocumentType);
        static constexpr std::array buttons{
            form::Button{
                enums::GroupId::FormBtnDocument,
                enums::RegionId::FieldBtnAddDocument,
                { documentAnchor, enums::GridDirection::Above },
            },
        };
        static constexpr auto extensions = form::extensions(
            form::left(
                enums::GroupId::FormHospital,
                form::row<hospital, hospitalShortName>()
            ),
            form::left(enums::GroupId::FormEventPlace, form::row<eventPlace>()),
            form::right(enums::GroupId::FormArrivalDate, form::row<arrivalDate>()),
            form::right(enums::GroupId::FormDepartureDate, form::row<departureDate>()),
            form::right(enums::GroupId::FormDepartureTerm, form::row<departureTerm>()),
            form::right(enums::GroupId::FormStatusChangeDate, form::row<statusChangeDate>()),
            form::below(
                enums::GroupId::FormExDocument,
                documentAnchor,
                form::row<documentType, documentNumber, documentDate>()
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
        std::span<const CandidateRecord> candidates,
        enums::CandidateGroup candidateGroup
    ) {
        // Повторяем порядок, ширины и промежутки полей верхнего ряда формы.
        std::vector<const forms::FormLayout_t::Region_t*> fields;
        for (const auto& [region, key] : formLayout.entries) {
            const auto* field = std::get_if<forms::FormFieldDesc>(&region.data);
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
        std::vector<forms::CandidateReader_t> members;
        int right = fields.front()->bounds.x;
        auto appendColumn = [&](int width, std::wstring_view title, forms::CandidateReader_t member) {
            tablePresentation.columns.push_back({ .index = static_cast<int>(titles.size()), .units = width });
            titles.emplace_back(title);
            members.push_back(member);
        };
        for (const auto* field : fields) {
            const auto& bounds = field->bounds;
            if (bounds.x > right) {
                appendColumn(bounds.x - right, L"", nullptr);
            }
            const auto& data = std::get<forms::FormFieldDesc>(field->data);
            const auto& binding = data.fieldBinding;
            const auto reader = binding.ColumnFor(candidateGroup);
            appendColumn(bounds.width, binding.candidateTitle ? binding.candidateTitle : data.caption, reader);
            right = bounds.x + bounds.width;
        }
        tablePresentation.rows.push_back({ .index = 0, .units = geometry::headerHeight });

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
                .units = candidate.extensions.empty() ? geometry::rowHeight : geometry::expandedRowHeight,
            });
            rowExtensions.push_back(candidate.extensions);
            for (const auto member : members) {
                row.push_back(member ? member(candidate).text : std::wstring{});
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