#pragma once
#include <string>

namespace CrowSearch
{
    inline std::string FoldAscii(std::string text)
    {
        for (size_t i = 0; i < text.size(); ++i)
            if (text[i] >= 'A' && text[i] <= 'Z') text[i] += 'a' - 'A';
        return text;
    }

    inline bool Matches(const std::string& display, const std::string& key,
        const std::string& query)
    {
        if (query.empty()) return true;
        const std::string needle = FoldAscii(query);
        return FoldAscii(display).find(needle) != std::string::npos ||
            FoldAscii(key).find(needle) != std::string::npos;
    }
}
