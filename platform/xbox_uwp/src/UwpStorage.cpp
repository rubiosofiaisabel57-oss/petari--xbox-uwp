#include "petari/platform/UwpStorage.hpp"

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Streams.h>

namespace petari::platform {

using namespace winrt;
using namespace Windows::Storage;

bool UwpStorage::WriteText(std::wstring_view fileName, std::wstring_view contents) const {
    try {
        const auto folder = ApplicationData::Current().LocalFolder();

        const auto file = folder.CreateFileAsync(
            hstring(fileName),
            CreationCollisionOption::ReplaceExisting
        ).get();

        FileIO::WriteTextAsync(file, hstring(contents)).get();

        return true;
    } catch (hresult_error const&) {
        return false;
    }
}

bool UwpStorage::ReadText(std::wstring_view fileName, std::wstring& contents) const {
    try {
        const auto folder = ApplicationData::Current().LocalFolder();

        const auto file = folder.GetFileAsync(hstring(fileName)).get();
        const auto text = FileIO::ReadTextAsync(file).get();

        contents.assign(text.c_str(), text.size());

        return true;
    } catch (hresult_error const&) {
        contents.clear();
        return false;
    }
}

std::wstring UwpStorage::LocalFolderPath() const {
    try {
        return ApplicationData::Current().LocalFolder().Path().c_str();
    } catch (hresult_error const&) {
        return {};
    }
}

} // namespace petari::platform
