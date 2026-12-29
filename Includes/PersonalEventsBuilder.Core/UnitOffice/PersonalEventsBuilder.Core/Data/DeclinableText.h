#pragma once
#include <string>

namespace unitoffice::personaleventsbuilder::core::data {
    struct DeclinableText {
        std::wstring dative;
        std::wstring genitive;
        std::wstring locative;
        std::wstring vocative;
        std::wstring accusative;
        std::wstring nominative;
        std::wstring instrumental;

        const std::wstring& GetGenitive() const noexcept {
            return this->OrNominative(this->genitive);
        }

        const std::wstring& GetDative() const noexcept {
            return this->OrNominative(this->dative);
        }

        const std::wstring& GetAccusative() const noexcept {
            return this->OrNominative(this->accusative);
        }

        const std::wstring& GetInstrumental() const noexcept {
            return this->OrNominative(this->instrumental);
        }

        const std::wstring& GetLocative() const noexcept {
            return this->OrNominative(this->locative);
        }

        const std::wstring& GetVocative() const noexcept {
            return this->OrNominative(this->vocative);
        }

        bool operator==(const DeclinableText&) const = default;

    private:
        const std::wstring& OrNominative(const std::wstring& value) const noexcept {
            return value.empty() ? this->nominative : value;
        }
    };
}