#pragma once
#include "EventForm.h"

#include <algorithm>
#include <stdexcept>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <map>
#include <set>

namespace unitoffice::personaleventsbuilder::core {
    enum class FormPlacement {
        Primary,
        Absolute,
        Left,
        Right,
        BelowField
    };

    struct FormFieldTemplate {
        std::wstring id;
        std::wstring field;
        int width;
        int height;
    };

    struct FormGroupTemplate {
        FormPlacement placement;
        unsigned requiredFeatures;
        std::wstring anchor;
        std::wstring labelKey;
        int row;
        int column;
        bool vertical;
        std::vector<FormFieldTemplate> fields;
    };

    struct FormArea {
        int column;
        int row;
        int right;
        int bottom;

        bool Intersects(const FormArea& area) const noexcept {
            return this->column < area.right && area.column < this->right && this->row < area.bottom && area.row < this->bottom;
        }
    };

    struct PlacedField {
        size_t groupIndex;
        size_t fieldIndex;
        FormArea area;
        std::shared_ptr<std::wstring> value;
    };

    struct ResolvedForm {
        std::vector<PlacedField> fields;
        std::map<int, size_t> mainColumns;
        int firstColumn = 0;
        int lastColumn = 0;
        double center = 0;
        int rowCount = 1;
    };

    class FormTemplate {
    public:
        explicit FormTemplate(std::vector<FormGroupTemplate> groups)
            : groups(std::move(groups)) {
        }

        const FormGroupTemplate& Group(size_t index) const {
            return this->groups.at(index);
        }

        ResolvedForm Resolve(const EventForm& eventForm, unsigned features) const {
            ResolvedForm result;
            if (this->groups.empty()) {
                return result;
            }

            // Сначала размещаем основную группу, затем боковые и в конце привязанные к полям.
            std::vector<size_t> order;
            size_t primary = this->groups.size();
            for (size_t index = 0; index < this->groups.size(); ++index) {
                const auto& group = this->groups[index];
                if (group.placement == FormPlacement::Primary) {
                    if (primary != this->groups.size()) {
                        throw std::invalid_argument("Multiple primary groups");
                    }
                    primary = index;
                } else if ((features & group.requiredFeatures) == group.requiredFeatures) {
                    order.push_back(index);
                }
            }
            if (primary == this->groups.size()) {
                throw std::invalid_argument("Missing primary group");
            }
            std::stable_partition(order.begin(), order.end(), [&](size_t index) {
                return this->groups[index].placement != FormPlacement::BelowField;
            });
            order.insert(order.begin(), primary);

            std::set<std::wstring> ids;
            std::map<std::wstring, FormArea> anchors;
            int left = this->groups[primary].column;
            int right = left;
            for (auto index : order) {
                const auto& group = this->groups[index];
                const auto [width, height] = FormTemplate::Measure(group);
                int column = group.column;
                int row = group.row;
                switch (group.placement) {
                case FormPlacement::Primary:
                    right = FormTemplate::End(column, width);
                    result.center = (static_cast<double>(column) + right) / 2;
                    break;
                case FormPlacement::Left:
                    left -= width;
                    column = left;
                    row = this->groups[primary].row;
                    break;
                case FormPlacement::Right:
                    column = right;
                    right = FormTemplate::End(column, width);
                    row = this->groups[primary].row;
                    break;
                case FormPlacement::BelowField: {
                    const auto anchor = anchors.find(group.anchor);
                    if (anchor == anchors.end()) {
                        throw std::invalid_argument("Unknown primary anchor");
                    }
                    column = anchor->second.column;
                    row = anchor->second.bottom;
                    for (;;) {
                        FormArea area{column, row, FormTemplate::End(column, width), FormTemplate::End(row, height)};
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
                case FormPlacement::Absolute:
                    break;
                }

                for (size_t i = 0; i < group.fields.size(); ++i) {
                    const auto& field = group.fields[i];
                    FormArea area{column, row, FormTemplate::End(column, field.width), FormTemplate::End(row, field.height)};
                    if (!field.id.empty() && !ids.insert(field.id).second) {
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
                    if (group.placement != FormPlacement::BelowField) {
                        auto [it, inserted] = result.mainColumns.emplace(column, result.fields.size());
                        if (!inserted && area.right > result.fields[it->second].area.right) {
                            it->second = result.fields.size();
                        }
                    }
                    result.firstColumn = result.fields.empty() ? column : std::min(result.firstColumn, column);
                    result.rowCount = std::max(result.rowCount, area.bottom);
                    result.lastColumn = std::max(result.lastColumn, area.right);
                    result.fields.push_back({index, i, area, eventForm.GetField(field.field, features)});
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
        static int End(int start, int size) {
            if (start < 0 || size <= 0 || start > std::numeric_limits<int>::max() - size) {
                throw std::invalid_argument("Invalid form dimensions");
            }
            return start + size;
        }

        static std::pair<int, int> Measure(const FormGroupTemplate& group) {
            if (group.fields.empty()) {
                throw std::invalid_argument("Empty form group");
            }
            int width = 0;
            int height = 0;
            for (const auto& field : group.fields) {
                width = group.vertical ? std::max(width, FormTemplate::End(0, field.width)) : FormTemplate::End(width, field.width);
                height = group.vertical ? FormTemplate::End(height, field.height) : std::max(height, FormTemplate::End(0, field.height));
            }
            return {width, height};
        }

        std::vector<FormGroupTemplate> groups;
    };
}