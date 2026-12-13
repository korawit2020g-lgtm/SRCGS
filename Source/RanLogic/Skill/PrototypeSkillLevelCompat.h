#pragma once
#include <cstddef>
#include <cstring>
namespace gscompat {
// SAPPLY 0x0201 inserts a WORD at offset 10 and consumes padding at 18.
// The size remains 52, so a native raw read silently shifts four fields.
// Call only for Prototype 0x0201; never for native SAPPLY 0x0113.
template<class Level> inline void NormalizePrototypeSkillLevel(Level& level)
{
    static_assert(sizeof(Level) == 52, "Unexpected skill-level wire size");
    static_assert(offsetof(Level, wAPPLYRANGE) == 8, "Unexpected range offset");
    static_assert(offsetof(Level, wAPPLYNUM) == 10, "Unexpected apply-count offset");
    static_assert(offsetof(Level, wAPPLYANGLE) == 12, "Unexpected angle offset");
    static_assert(offsetof(Level, wPIERCENUM) == 14, "Unexpected pierce-count offset");
    static_assert(offsetof(Level, wTARNUM) == 16, "Unexpected target-count offset");
    static_assert(offsetof(Level, fBASIC_VAR) == 20, "Unexpected damage offset");
    unsigned short words[5];
    static_assert(sizeof(words[0]) == 2, "Expected 16-bit WORD");
    std::memcpy(words, reinterpret_cast<const unsigned char*>(&level) + 10, sizeof(words));
    level.wAPPLYNUM = words[1];
    level.wAPPLYANGLE = words[2];
    level.wPIERCENUM = words[3];
    level.wTARNUM = words[4];
}
}
