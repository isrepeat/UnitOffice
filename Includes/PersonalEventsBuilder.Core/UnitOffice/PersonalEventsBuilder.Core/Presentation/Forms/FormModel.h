#pragma once
#include "../../Model/EventDraft.h"
#include "../../Enums/CandidateGroup.h"
#include "../../Enums/Placement.h"
#include "../../Enums/RegionId.h"
#include "../Grid/GridLayoutData.h"
#include "../Grid/RegionKey.h"

#include <string_view>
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
    template<class TObject>
    using Reader_t = CandidateText_t (*)(const TObject&);

    using CandidateReader_t = std::variant<std::monostate, Reader_t<model::Person>, Reader_t<model::Hospital>>;

    struct FieldBinding {
        FieldText_t (*resolve)(model::EventDraft&, model::Document&);
        CandidateReader_t candidate{};
        const wchar_t* candidateTitle{};
        enums::CandidateGroup candidateGroup{};
        std::wstring_view sourceId;
        std::wstring_view searchColumn;

        template<class TObject>
        Reader_t<TObject> CandidateFor(enums::CandidateGroup group) const noexcept {
            if (group == enums::CandidateGroup::None || this->candidateGroup != group) {
                return nullptr;
            }
            const auto* reader = std::get_if<Reader_t<TObject>>(&this->candidate);
            return reader ? *reader : nullptr;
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