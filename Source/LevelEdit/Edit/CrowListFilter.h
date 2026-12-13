#pragma once
#include "afxwin.h"
#include "../../RanLogic/Crow/GLCrowData.h"
#include "../../RanLogic/Crow/GLMobSchedule.h"

namespace CrowListFilter
{
    enum Mode { Name = 0, MID, SID, Pair };
    enum Category { All = 0, Boss, NonBoss };

    inline bool Number(CString text, WORD& result)
    {
        text.Trim();
        if (text.IsEmpty()) return false;
        unsigned int value = 0;
        for (int i = 0; i < text.GetLength(); ++i)
        {
            const char digit = text[i];
            if (digit < '0' || digit > '9') return false;
            value = value * 10 + digit - '0';
            if (value > 65535) return false;
        }
        result = static_cast<WORD>(value);
        return true;
    }

    inline bool Contains(CString haystack, CString needle)
    {
        haystack.MakeLower(); needle.MakeLower();
        return haystack.Find(needle) >= 0;
    }

    inline bool Matches(const GLMobSchedule& schedule, const SCROWDATA& crow,
                        const CString& crowName, int mode, CString query, int category)
    {
        const bool boss = crow.IsBoss() != FALSE;
        if ((category == Boss && !boss) || (category == NonBoss && boss)) return false;
        query.Trim();
        if (query.IsEmpty()) return true;
        if (mode == Name)
            return Contains(crowName, query) || Contains(schedule.m_szName, query) || Contains(crow.m_szName, query);

        WORD first = 0, second = 0;
        if (mode == MID || mode == SID)
            return Number(query, first) && first == (mode == MID ? schedule.m_CrowID.wMainID : schedule.m_CrowID.wSubID);
        if (mode != Pair) return false;
        query.Replace(',', '/');
        const int slash = query.Find('/');
        if (slash < 0) return Number(query, first) && first == schedule.m_CrowID.wMainID;
        return Number(query.Left(slash), first) && Number(query.Mid(slash + 1), second) &&
            first == schedule.m_CrowID.wMainID && second == schedule.m_CrowID.wSubID;
    }
}
