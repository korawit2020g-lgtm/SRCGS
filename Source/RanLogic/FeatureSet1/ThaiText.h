#pragma once
#include <string>
#include <windows.h>

namespace gsfeature {
// Existing Thai GUI/catalog data uses Windows-874. Source remains ASCII.
inline std::string Thai(const wchar_t* value) {
    int size = WideCharToMultiByte(874, 0, value, -1, NULL, 0, NULL, NULL);
    if (size <= 1) return std::string();
    std::string text(size, '\0');
    WideCharToMultiByte(874, 0, value, -1, &text[0], size, NULL, NULL);
    text.resize(size - 1);
    return text;
}
}
