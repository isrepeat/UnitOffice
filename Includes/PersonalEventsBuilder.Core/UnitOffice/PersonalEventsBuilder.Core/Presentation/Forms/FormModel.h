#pragma once
#include "../../Model/EventDraft.h"
#include "../../Enums/CandidateGroup.h"
#include "../../Enums/Placement.h"
#include "../../Enums/RegionId.h"
#include "../../CandidateRecord.h"
#include "../Grid/GridLayoutData.h"
#include "../Grid/RegionKey.h"

#include <functional>
#include <algorithm>
#include <stdexcept>
#include <utility>
#include <variant>
#include <memory>
#include <vector>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::forms {
    template<class TString, class TForms>
    struct TextRef {
        TString& text;
        TForms* forms{};

        TextRef(TString& text) : text{ text } {
        }

        TextRef(TForms& forms) : text{ forms.nominative }, forms{ &forms } {
        }
    };

    using FieldText_t = TextRef<std::wstring, model::DeclinableText>;
    using CandidateText_t = TextRef<const std::wstring, const model::DeclinableText>;
    using CandidateReader_t = CandidateText_t (*)(const CandidateRecord&);

    struct FieldBinding {
        FieldText_t (*resolve)(model::EventDraft&, model::Document&);
        CandidateReader_t candidate{};
        const wchar_t* candidateTitle{};
        enums::CandidateGroup candidateGroup{};
        bool search{};

        CandidateReader_t CandidateFor(enums::CandidateGroup group) const noexcept {
            return group != enums::CandidateGroup::None && this->candidateGroup == group ? this->candidate : nullptr;
        }

        CandidateReader_t ColumnFor(enums::CandidateGroup group) const noexcept {
            // Колонки без группы участвуют только в показе данных.
            return this->candidateGroup == enums::CandidateGroup::None ? this->candidate : this->CandidateFor(group);
        }
    };

    class FieldValue {
    public:
        using ChangedFn_t = std::function<void()>;

        FieldValue(const std::shared_ptr<model::EventDraft>& eventDraft, FieldText_t fieldText)
            : value{ eventDraft, &fieldText.text }
            , forms{ fieldText.forms } {
        }

        const std::wstring& Get() const noexcept {
            return *this->value;
        }

        bool Set(std::wstring value) {
            if (this->forms) {
                return this->forms->SetText(std::move(value));
            }
            if (*this->value == value) {
                return false;
            }
            *this->value = std::move(value);
            return true;
        }

        bool Set(CandidateText_t candidateText) {
            if (!this->forms || !candidateText.forms) {
                return this->Set(candidateText.text);
            }
            if (*this->forms == *candidateText.forms) {
                return false;
            }
            *this->forms = *candidateText.forms;
            return true;
        }

        std::shared_ptr<ChangedFn_t> Subscribe(ChangedFn_t changedFn) {
            auto subscription = std::make_shared<ChangedFn_t>(std::move(changedFn));
            std::erase_if(this->subscriptions, [](const auto& item) { return item.expired(); });
            this->subscriptions.push_back(subscription);
            return subscription;
        }

        void Notify() const {
            const auto snapshot = this->subscriptions;
            for (const auto& item : snapshot) {
                if (auto subscription = item.lock()) {
                    (*subscription)();
                }
            }
        }

    private:
        std::shared_ptr<std::wstring> value;
        model::DeclinableText* forms;
        std::vector<std::weak_ptr<ChangedFn_t>> subscriptions;
    };

    struct FormFieldDesc {
        std::wstring caption;
        enums::Placement placement;
        FieldBinding fieldBinding;
        bool isReadOnly{};
        bool triggersCandidateSearch{};
        std::shared_ptr<FieldValue> fieldValue{};
        std::weak_ptr<FieldValue::ChangedFn_t> onValueChanged;

        void SetValue(std::wstring value) const {
            if (this->isReadOnly) {
                throw std::invalid_argument("Read-only field");
            }
            if (this->fieldValue->Set(std::move(value))) {
                this->fieldValue->Notify();
                if (auto changedFn = this->onValueChanged.lock()) {
                    (*changedFn)();
                }
            }
        }
    };

    struct FormButtonData {
        enums::RegionId id;
    };

    using FormRegionData_t = std::variant<FormFieldDesc, FormButtonData>;
    using FormLayout_t = grid::GridLayoutData<FormRegionData_t, grid::RegionKey>;
}