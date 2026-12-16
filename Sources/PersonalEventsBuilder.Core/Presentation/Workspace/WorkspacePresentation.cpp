#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include <UnitOffice/Bindings.Core/Path.h>

#include "FormDescription.p.h"

#include <string_view>
#include <algorithm>
#include <stdexcept>
#include <utility>
#include <limits>
#include <array>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace bind = unitoffice::bindings::core;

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
        constexpr auto rank = form::field(
            enums::RegionId::FieldRank,
            L"Tr_Field_person_rank",
            form::map<
                bind::root<model::EventDraft>() / &model::EventDraft::person / &model::Person::rank,
                bind::root<CandidateRecord>() / &CandidateRecord::rank
            >(enums::CandidateGroup::Person)
        );
        constexpr auto name = form::field(
            enums::RegionId::FieldName,
            L"Tr_Field_person_fullName",
            form::search(
                form::map<
                    bind::root<model::EventDraft>() / &model::EventDraft::person / &model::Person::fullName,
                    bind::root<CandidateRecord>() / &CandidateRecord::name
                >(
                    enums::CandidateGroup::Person,
                    L"Tr_CandidateColumnName"
                )
            )
        );
        constexpr auto taxId = form::field(
            enums::RegionId::FieldTaxId,
            L"Tr_Field_person_taxId",
            form::map<
                bind::root<model::EventDraft>() / &model::EventDraft::person / &model::Person::taxId,
                bind::root<CandidateRecord>() / &CandidateRecord::taxId
            >(enums::CandidateGroup::Person)
        );
        constexpr auto positionCode = form::field(
            enums::RegionId::FieldPositionCode,
            L"Tr_Field_position_code",
            form::map<
                bind::root<model::EventDraft>() / &model::EventDraft::person / &model::Person::positionCode,
                bind::root<CandidateRecord>() / &CandidateRecord::positionCode
            >(enums::CandidateGroup::Person)
        );
        constexpr auto positionTitle = form::field(
            enums::RegionId::FieldPositionTitle,
            L"Tr_Field_position_title",
            form::map<
                bind::root<model::EventDraft>() / &model::EventDraft::person / &model::Person::positionTitle,
                bind::root<CandidateRecord>() / &CandidateRecord::positionTitle
            >(enums::CandidateGroup::Person)
        );
        constexpr auto reportRank = form::field(
            enums::RegionId::FieldReportRank,
            L"Tr_Field_report_rank",
            form::map<
                bind::root<model::EventDraft>() / &model::EventDraft::report / &model::Report::author / &model::Person::rank,
                bind::root<CandidateRecord>() / &CandidateRecord::rank
            >(enums::CandidateGroup::ReportAuthor)
        );
        constexpr auto reportName = form::field(
            enums::RegionId::FieldReportName,
            L"Tr_Field_report_fullName",
            form::search(
                form::map<
                    bind::root<model::EventDraft>() / &model::EventDraft::report / &model::Report::author / &model::Person::fullName,
                    bind::root<CandidateRecord>() / &CandidateRecord::name
                >(enums::CandidateGroup::ReportAuthor)
            )
        );
        constexpr auto reportPositionCode = form::field(
            enums::RegionId::FieldReportPositionCode,
            L"Tr_Field_report_positionCode",
            form::map<
                bind::root<model::EventDraft>() / &model::EventDraft::report / &model::Report::author / &model::Person::positionCode,
                bind::root<CandidateRecord>() / &CandidateRecord::positionCode
            >(enums::CandidateGroup::ReportAuthor)
        );
        constexpr auto incomingNumber = form::field(
            enums::RegionId::FieldIncomingNumber,
            L"Tr_Field_incoming_number",
            form::bind<bind::root<model::EventDraft>() / &model::EventDraft::report / &model::Report::incomingNumber>()
        );
        constexpr auto incomingDate = form::field(
            enums::RegionId::FieldIncomingDate,
            L"Tr_Field_incoming_date",
            form::bind<bind::root<model::EventDraft>() / &model::EventDraft::report / &model::Report::incomingDate>()
        );
        constexpr auto documentType = form::field(
            enums::RegionId::FieldDocumentType,
            L"Tr_Field_document_type",
            form::map<
                bind::root<model::Document>() / &model::Document::type,
                bind::root<CandidateRecord>() / &CandidateRecord::documentType
            >(
                enums::CandidateGroup::None,
                L"Tr_CandidateColumnDocumentType"
            )
        );
        constexpr auto documentNumber = form::field(
            enums::RegionId::FieldDocumentNumber,
            L"Tr_Field_number",
            form::bind<bind::root<model::Document>() / &model::Document::number>()
        );
        constexpr auto documentDate = form::field(
            enums::RegionId::FieldDocumentDate,
            L"Tr_Field_date",
            form::bind<bind::root<model::Document>() / &model::Document::date>()
        );
        constexpr auto hospital = form::field(
            enums::RegionId::FieldHospital,
            L"Tr_Field_hospital",
            form::search(
                form::map<
                    bind::root<model::EventDraft>() / &model::EventDraft::hospital / &model::Hospital::name,
                    bind::root<CandidateRecord>() / &CandidateRecord::sourcePlace
                >(enums::CandidateGroup::Hospital)
            )
        );
        constexpr auto hospitalShortName = form::field(
            enums::RegionId::FieldHospitalShortName,
            L"Tr_Field_hospital_shortName",
            form::map<
                bind::root<model::EventDraft>() / &model::EventDraft::hospital / &model::Hospital::shortName,
                bind::root<CandidateRecord>() / &CandidateRecord::sourcePlaceShortName
            >(enums::CandidateGroup::Hospital)
        );
        constexpr auto eventPlace = form::field(
            enums::RegionId::FieldEventPlace,
            L"Tr_Field_event_place",
            form::map<
                bind::root<model::EventDraft>() / &model::EventDraft::place,
                bind::root<CandidateRecord>() / &CandidateRecord::eventPlace
            >(
                enums::CandidateGroup::None,
                L"Tr_CandidateColumnEventPlace"
            )
        );
        constexpr auto arrivalDate = form::field(
            enums::RegionId::FieldArrivalDate,
            L"Tr_Field_arrival_date",
            form::map<
                bind::root<model::EventDraft>() / &model::EventDraft::eventDate,
                bind::root<CandidateRecord>() / &CandidateRecord::arrivalDate
            >(
                enums::CandidateGroup::None,
                L"Tr_CandidateColumnArrivalDate"
            )
        );
        constexpr auto departureDate = form::field(
            enums::RegionId::FieldDepartureDate,
            L"Tr_Field_departure_date",
            form::bind<bind::root<model::EventDraft>() / &model::EventDraft::eventDate>()
        );
        constexpr auto departureTerm = form::field(
            enums::RegionId::FieldDepartureTerm,
            L"Tr_Field_departure_term",
            form::map<
                bind::root<model::EventDraft>() / &model::EventDraft::duration,
                bind::root<CandidateRecord>() / &CandidateRecord::departureTerm
            >(
                enums::CandidateGroup::None,
                L"Tr_CandidateColumnDepartureTerm"
            )
        );
        constexpr auto statusChangeDate = form::field(
            enums::RegionId::FieldStatusChangeDate,
            L"Tr_Field_status_changeDate",
            form::map<
                bind::root<model::EventDraft>() / &model::EventDraft::eventDate,
                bind::root<CandidateRecord>() / &CandidateRecord::statusChangeDate
            >(enums::CandidateGroup::None)
        );

        constexpr auto primaryRow = form::row(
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
        );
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
                form::row(
                    hospital,
                    hospitalShortName
                )
            ),
            form::left(enums::GroupId::FormEventPlace, eventPlace),
            form::right(enums::GroupId::FormArrivalDate, arrivalDate),
            form::right(enums::GroupId::FormDepartureDate, departureDate),
            form::right(enums::GroupId::FormDepartureTerm, departureTerm),
            form::right(enums::GroupId::FormStatusChangeDate, statusChangeDate),
            form::below(
                enums::GroupId::FormExDocument,
                documentAnchor,
                form::row(
                    documentType,
                    documentNumber,
                    documentDate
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