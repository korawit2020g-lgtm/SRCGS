#pragma once
#include "afxwin.h"
#include "../../RanLogic/Crow/GLMobSchedule.h"

namespace CrowClipboardName
{
    inline CString Candidate(const char* source, unsigned int index)
    {
        if (!source || !*source) source = "Copy";
        CString suffix;
        suffix.Format("[%u]", index);
        const int budget = GLMobSchedule::EM_MAXSZNAME - 1 - suffix.GetLength();
        const char* end = source;
        while (*end)
        {
            const char* next = ::CharNextExA(static_cast<WORD>(::GetACP()), end, 0);
            if (next - source > budget) break;
            end = next;
        }
        return CString(source, static_cast<int>(end-source)) + suffix;
    }
}
