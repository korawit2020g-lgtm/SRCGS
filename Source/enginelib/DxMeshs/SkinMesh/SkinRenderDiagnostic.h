#pragma once
#include <windows.h>
#include <cstring>
#include <string>
#include "../../DxTools/DebugSet.h"

// A bounded trace for the Shadow Crow investigation. Do not bypass render gates.
namespace SkinRenderDiagnostic
{
    inline bool Matches(const char* file)
    {
        if (!file) return false;
        const char* name = file;
        for (const char* p = file; *p; ++p)
            if (*p == '/' || *p == '\\') name = p + 1;
        return _stricmp(name, "mob_cw_01.chf") == 0 ||
            _stricmp(name, "mob_cw_01.cps") == 0 ||
            _stricmp(name, "crow256.dds") == 0;
    }

    inline volatile LONG* Reported()
    {
        static volatile LONG reported[64] = {};
        return reported;
    }

    inline bool Needed(const char* file, unsigned stage)
    {
        return stage < 64 && Matches(file) &&
            InterlockedCompareExchange(&Reported()[stage], 0, 0) == 0;
    }

    inline void Once(const char* file, unsigned stage, const std::string& message)
    {
        if (!Matches(file) || stage >= 64) return;
        if (InterlockedCompareExchange(&Reported()[stage], 1, 0) != 0) return;
        CDebugSet::ToLogFile(std::string("[ShadowCrowRender] ") + file + " " + message);
    }
}
