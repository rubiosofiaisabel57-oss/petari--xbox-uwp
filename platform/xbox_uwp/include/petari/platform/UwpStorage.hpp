#pragma once

#include <string>
#include <string_view>

#include <winrt/Windows.Storage.h>

namespace petari::platform {

// Uses the app's private persistent LocalFolder (internal app storage).
// Call from a worker/background thread: these methods wait for WinRT async I/O.
class UwpStorage final {
public:
    [[nodiscard]] bool WriteText(std::wstring_view fileName, std::wstring_view contents) const;
    [[nodiscard]] bool ReadText(std::wstring_view fileName, std::wstring& contents) const;
    [[nodiscard]] std::wstring LocalFolderPath() const;
};

} // namespace petari::platform
