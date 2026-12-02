#pragma once
#include "Model/FormGroupTemplate.h"
#include "Model/ResolvedForm.h"
#include "EventModeCatalog.h"
#include "EventForm.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <limits>
#include <memory>
#include <string>
#include <vector>
#include <map>
#include <set>

namespace unitoffice::personaleventsbuilder::core {
    class FormTemplate {
    public:
        explicit FormTemplate(std::vector<model::FormGroupTemplate> groups)
            : groups{ std::move(groups) } {
            for (auto& group : this->groups) {
                if (!group.itemsSource.empty()) {
                    if (group.itemsSource != L"AdditionalDocumentsList") {
                        throw std::invalid_argument("Unknown document list");
                    }
                    continue;
                }
                const auto& keys = EventForm::st_GetGroupFields(group.group);
                auto overrides = std::move(group.fields);
                group.fields.clear();
                for (const auto& key : keys) {
                    auto field = std::ranges::find(overrides, key, &model::FormFieldTemplate::field);
                    if (field == overrides.end()) {
                        group.fields.push_back({ {}, key, 1, 2, });
                    } else {
                        group.fields.push_back(std::move(*field));
                        overrides.erase(field);
                    }
                }
                if (!overrides.empty()) {
                    throw std::invalid_argument("Unknown or duplicate field override");
                }
            }
        }

        //
        // Api
        //
        const model::FormGroupTemplate& Group(size_t index) const {
            return this->groups.at(index);
        }

        model::ResolvedForm Resolve(const EventForm& eventForm, const EventFormDefinition& form) const {
            model::ResolvedForm result;
            if (this->groups.empty()) {
                return result;
            }

            // Сначала размещаем основную группу, затем боковые и в конце привязанные к полям.
            struct GroupInstance {
                size_t groupIndex;
                const EventForm::DocumentFields* documentFields;
                int documentId;
            };
            std::vector<GroupInstance> order;
            size_t primary = this->groups.size();
            for (size_t index = 0; index < this->groups.size(); ++index) {
                const auto& group = this->groups[index];
                if (group.placement == model::FormPlacement::Primary) {
                    if (!group.itemsSource.empty() || primary != this->groups.size()) {
                        throw std::invalid_argument("Multiple primary groups");
                    }
                    primary = index;
                } else {
                    if (group.itemsSource.empty()) {
                        if (std::ranges::find(form.additionalGroups, group.group) != form.additionalGroups.end()) {
                            order.emplace_back(index, nullptr, 0);
                        }
                    } else {
                        if (group.placement != model::FormPlacement::BelowField) {
                            throw std::invalid_argument("Repeated form groups require BelowField placement");
                        }
                        const auto& documentList = eventForm.GetDocumentList(group.itemsSource);
                        if (!documentList) {
                            continue;
                        }
                        for (const auto& [documentId, documentFields] : *documentList) {
                            order.emplace_back(index, &documentFields, documentId);
                        }
                    }
                }
            }
            if (primary == this->groups.size()) {
                throw std::invalid_argument("Missing primary group");
            }
            std::stable_partition(order.begin(), order.end(), [&](const GroupInstance& instance) {
                return this->groups[instance.groupIndex].placement != model::FormPlacement::BelowField;
            });
            // Левые группы размещаются от основной влево, сохраняя на экране порядок XAML.
            const auto leftEnd = std::stable_partition(order.begin(), order.end(), [&](const GroupInstance& instance) {
                return this->groups[instance.groupIndex].placement == model::FormPlacement::Left;
            });
            std::reverse(order.begin(), leftEnd);
            order.insert(order.begin(), {primary, nullptr, 0});

            std::set<std::wstring> ids;
            std::map<std::wstring, model::FormArea> anchors;
            int left = this->groups[primary].column;
            int right = left;
            for (const auto& [index, documentFields, documentId] : order) {
                const auto& group = this->groups[index];
                const auto [width, height] = FormTemplate::st_Measure(group);
                int column = group.column;
                int row = group.row;
                switch (group.placement) {
                case model::FormPlacement::Primary:
                    right = FormTemplate::st_End(column, width);
                    result.center = (static_cast<double>(column) + right) / 2;
                    break;
                case model::FormPlacement::Left:
                    left -= width;
                    column = left;
                    row = this->groups[primary].row;
                    break;
                case model::FormPlacement::Right:
                    column = right;
                    right = FormTemplate::st_End(column, width);
                    row = this->groups[primary].row;
                    break;
                case model::FormPlacement::BelowField: {
                    const auto anchor = anchors.find(group.anchor);
                    if (anchor == anchors.end()) {
                        throw std::invalid_argument("Unknown primary anchor");
                    }
                    column = anchor->second.column;
                    row = anchor->second.bottom;
                    for (;;) {
                        model::FormArea area{column, row, FormTemplate::st_End(column, width), FormTemplate::st_End(row, height)};
                        int next = row;
                        for (const auto& placed : result.fields) {
                            if (placed.area.Intersects(area)) {
                                next = std::max(next, placed.area.bottom);
                            }
                        }
                        if (next == row) {
                            break;
                        }
                        row = next;
                    }
                    break;
                }
                case model::FormPlacement::Absolute:
                    break;
                }

                for (size_t i = 0; i < group.fields.size(); ++i) {
                    const auto& field = group.fields[i];
                    model::FormArea area{column, row, FormTemplate::st_End(column, field.width), FormTemplate::st_End(row, field.height)};
                    if (documentFields == nullptr && !field.id.empty() && !ids.insert(field.id).second) {
                        throw std::invalid_argument("Duplicate form element ID");
                    }
                    for (const auto& placed : result.fields) {
                        if (placed.area.Intersects(area)) {
                            throw std::invalid_argument("Form fields overlap");
                        }
                    }
                    if (index == primary && !field.id.empty()) {
                        anchors.emplace(field.id, area);
                    }
                    if (group.placement != model::FormPlacement::BelowField) {
                        auto& formColumn = result.mainColumns[column];
                        if (field.width > formColumn.span) {
                            formColumn = {field.field, field.CaptionResourceKey(), field.width};
                        }
                    }
                    result.firstColumn = result.fields.empty() ? column : std::min(result.firstColumn, column);
                    result.rowCount = std::max(result.rowCount, area.bottom);
                    result.lastColumn = std::max(result.lastColumn, area.right);
                    const auto& value = documentFields ? documentFields->at(field.field) : eventForm.GetField(field.field);
                    const int removableDocumentId = i + 1 == group.fields.size() ? documentId : 0;
                    result.fields.push_back({index, i, area, value, removableDocumentId});
                    if (group.vertical) {
                        row = area.bottom;
                    } else {
                        column = area.right;
                    }
                }
            }
            return result;
        }

    private:
        static int st_End(int start, int size) {
            if (start < 0 || size <= 0 || start > std::numeric_limits<int>::max() - size) {
                throw std::invalid_argument("Invalid form dimensions");
            }
            return start + size;
        }

        static std::pair<int, int> st_Measure(const model::FormGroupTemplate& group) {
            if (group.fields.empty()) {
                throw std::invalid_argument("Empty form group");
            }
            int width = 0;
            int height = 0;
            for (const auto& field : group.fields) {
                width = group.vertical ? std::max(width, FormTemplate::st_End(0, field.width)) : FormTemplate::st_End(width, field.width);
                height = group.vertical ? FormTemplate::st_End(height, field.height) : std::max(height, FormTemplate::st_End(0, field.height));
            }
            return {width, height};
        }

    private:
        std::vector<model::FormGroupTemplate> groups;
    };
}