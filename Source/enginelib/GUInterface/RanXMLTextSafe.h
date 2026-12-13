#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <cstring>
#include <cstdlib>
#include <cerrno>

namespace GSRanText
{
    // Attributes are small identifiers; reject oversized/missing attributes.
    template<size_t N> bool CopyAttribute(char (&dest)[N], const char* source)
    {
        dest[0] = '\0';
        if (!source || std::strlen(source) >= N) return false;
        std::memcpy(dest, source, std::strlen(source) + 1);
        return true;
    }

    // Text values must not pass through the old 1024-byte stack buffer.
    inline bool ConvertBytes(const char* source, UINT sourcePage, UINT codePage, std::string& result)
    {
        result.clear();
        if (!source) return false;
        const DWORD flags = sourcePage == CP_UTF8 ? MB_ERR_INVALID_CHARS : 0;
        const int wideSize = MultiByteToWideChar(sourcePage, flags, source, -1, NULL, 0);
        if (!wideSize) return false;
        std::vector<WCHAR> wide(wideSize);
        if (!MultiByteToWideChar(sourcePage, flags, source, -1, &wide[0], wideSize)) return false;
        const int byteSize = WideCharToMultiByte(codePage, 0, &wide[0], -1, NULL, 0, NULL, NULL);
        if (!byteSize) return false;
        std::vector<char> bytes(byteSize);
        if (!WideCharToMultiByte(codePage, 0, &wide[0], -1, &bytes[0], byteSize, NULL, NULL)) return false;
        result.assign(&bytes[0], byteSize - 1);
        return true;
    }

    inline bool ConvertUTF8(const char* source, UINT codePage, std::string& result)
    {
        return ConvertBytes(source, CP_UTF8, codePage, result);
    }

    inline bool ReadIndex(const char* source, int& index)
    {
        if (!source || !*source) return false;
        for (const char* p = source; *p; ++p) if (*p < '0' || *p > '9') return false;
        errno = 0;
        char* end = NULL;
        const long value = std::strtol(source, &end, 10);
        if (errno || *end || value < 0 || value > 65535) return false;
        index = static_cast<int>(value);
        return true;
    }
}
