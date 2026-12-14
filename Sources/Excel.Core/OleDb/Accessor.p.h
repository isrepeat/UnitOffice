#pragma once
#include <wrl/client.h>
#include <Windows.h>
#include <oledberr.h>
#include <oledb.h>

#include <UniversalDevKit/Helpers/System/HResult.h>

#include <stdexcept>
#include <span>

namespace unitoffice::excel::core::oledb {
    struct Accessor {
        HACCESSOR handle{};
        Microsoft::WRL::ComPtr<IAccessor> accessorImpl;

        Accessor(IUnknown* unknownImpl, DBACCESSORFLAGS flags, std::span<const DBBINDING> bindings, DBLENGTH size) {
            universaldevkit::helpers::system::HResult::st_Check(unknownImpl->QueryInterface(IID_PPV_ARGS(&this->accessorImpl)), "OLE DB IAccessor");
            const auto result = this->accessorImpl->CreateAccessor(flags, bindings.size(), bindings.data(), size, &this->handle, nullptr);
            universaldevkit::helpers::system::HResult::st_Check(result, "OLE DB CreateAccessor");
            if (result == DB_S_ERRORSOCCURRED) {
                this->accessorImpl->ReleaseAccessor(this->handle, nullptr);
                throw std::runtime_error("OLE DB rejected one or more bindings");
            }
        }

        Accessor(const Accessor&) = delete;
        Accessor& operator=(const Accessor&) = delete;

        ~Accessor() {
            this->accessorImpl->ReleaseAccessor(this->handle, nullptr);
        }
    };
}