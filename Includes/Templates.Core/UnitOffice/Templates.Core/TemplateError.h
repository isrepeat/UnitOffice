#pragma once
#include "Location.h"

#include <string_view>
#include <stdexcept>
#include <string>

namespace unitoffice::templates::core {
    class TemplateError : public std::runtime_error {
    public:
        TemplateError(std::wstring_view source, Location location, std::wstring_view reason);

        Location location;
        std::wstring message;
    };
}