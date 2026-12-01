#pragma once
#include <string>
#include <windows.h>

namespace game
{
inline std::wstring ExecutableDirectory()
{
    wchar_t path[32768] = {};
    const DWORD count = GetModuleFileNameW(nullptr, path, 32768);
    if (!count || count >= 32768)
    {
        return L".";
    }

    const std::wstring full(path, count);
    return full.substr(0, full.find_last_of(L"\\/"));
}

inline bool EnsureDirectory(const std::wstring &path)
{
    if (CreateDirectoryW(path.c_str(), nullptr))
    {
        return true;
    }

    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
}

inline std::string Utf8Path(const std::wstring &path)
{
    const int size =
        WideCharToMultiByte(CP_UTF8, 0, path.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (size <= 0)
    {
        return {};
    }
    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, path.c_str(), -1, &result[0], size, nullptr, nullptr);
    result.pop_back();
    return result;
}
} // namespace game
