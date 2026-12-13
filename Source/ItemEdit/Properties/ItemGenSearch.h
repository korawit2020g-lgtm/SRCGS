#pragma once

namespace ItemSearch
{
    // Gen Type ID is the DWORD sGenerateOp.dwSpecID, not the item MID/SID
    // or the generation-source enum. Reject partial/negative/overflow input.
    inline bool ParseGenTypeId(const char* text, unsigned long& result)
    {
        if (!text) return false;
        while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') ++text;
        if (*text < '0' || *text > '9') return false;
        unsigned long value = 0;
        while (*text >= '0' && *text <= '9')
        {
            const unsigned long digit = static_cast<unsigned long>(*text - '0');
            if (value > (0xffffffffUL - digit) / 10UL) return false;
            value = value * 10UL + digit;
            ++text;
        }
        while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') ++text;
        if (*text != '\0') return false;
        result = value;
        return true;
    }

    inline bool MatchesGenTypeId(unsigned long stored, unsigned long query)
    {
        return stored == query;
    }
}
