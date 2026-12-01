#pragma once
#include "Model/FormFeature.h"

#include <initializer_list>
#include <memory>
#include <string>
#include <map>

namespace unitoffice::personaleventsbuilder::core {
    class EventForm {
    public:
        EventForm() {
            this->DefineFields(model::FormFeature::None, {L"person.fullName", L"person.rank", L"document.number", L"document.date"});
            this->DefineFields(model::FormFeature::Document, {L"L1", L"L2", L"B1", L"B2"});
            this->DefineFields(model::FormFeature::Treatment, {L"R1", L"R2", L"C1", L"C2"});
            this->DefineFields(model::FormFeature::Document | model::FormFeature::Treatment, {L"D1", L"D2", L"D3"});
        }

        const std::shared_ptr<std::wstring>& GetField(const std::wstring& key, int features) const;

        static int st_GetFeaturesForProfile(const std::wstring& profile) noexcept {
            if (profile == L"DocumentAndTreatment") {
                return model::FormFeature::Document | model::FormFeature::Treatment;
            }
            if (profile == L"Document") {
                return model::FormFeature::Document;
            }
            return profile == L"Treatment" ? model::FormFeature::Treatment : model::FormFeature::None;
        }

    private:
        struct Field {
            int requiredFeatures;
            std::shared_ptr<std::wstring> value;
        };

        void DefineFields(int requiredFeatures, std::initializer_list<const wchar_t*> keys) {
            for (const auto* key : keys) {
                this->values.emplace(key, Field{requiredFeatures, std::make_shared<std::wstring>()});
            }
        }

        std::map<std::wstring, Field> values;
    };
}