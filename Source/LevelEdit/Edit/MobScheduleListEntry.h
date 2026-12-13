#pragma once

#include "afxwin.h"
#include "../../RanLogic/Crow/GLMobSchedule.h"

// Display text is not an identifier: translated names may contain " - ".
namespace MobScheduleListEntry
{
    inline bool IsAutomaticName(const char* name)
    {
        if (!name || !*name) return true;
        const bool crowPrefix = strncmp(name, "CROW[", 5) == 0;
        const char* p = crowPrefix ? name + 4 : name;
        if (*p != '[') return false;
        do
        {
            ++p;
            if (*p < '0' || *p > '9') return false;
            while (*p >= '0' && *p <= '9') ++p;
            if (*p != ']') return false;
            ++p;
        } while (*p == '[');
        if (!crowPrefix && *p == '.') ++p;
        return !*p;
    }

    inline CString Label(const GLMobSchedule& schedule, const char* crowName = NULL)
    {
        // Keep user-authored Name values. Automatic spawn IDs are not names.
        const char* name = schedule.m_szName[0] ? schedule.m_szName : "Unnamed Crow";
        const bool useCrowName = IsAutomaticName(schedule.m_szName) && crowName &&
            *crowName && _stricmp(crowName, "skip") != 0 && _stricmp(crowName, "null") != 0;
        if (useCrowName) name = crowName;

        CString label;
        label.Format("%s [%u/%u]", name,
            (unsigned)schedule.m_CrowID.wMainID,
            (unsigned)schedule.m_CrowID.wSubID);
        if (useCrowName && schedule.m_szName[0])
        {
            label += " - ";
            label += schedule.m_szName;
        }
        if (!schedule.m_strGroupName.empty())
        {
            label += " (Group: ";
            label += schedule.m_strGroupName.c_str();
            if (schedule.m_bLeaderMonster) label += "*";
            label += ")";
        }
        return label;
    }

    // Non-owning item data; schedules remain owned by the active map manager.
    inline GLMobSchedule* Schedule(const CListBox& list, int index)
    {
        if (index < 0 || index >= list.GetCount()) return NULL;
        void* data = list.GetItemDataPtr(index);
        if (!data || data == reinterpret_cast<void*>(static_cast<INT_PTR>(LB_ERR)))
            return NULL;
        return static_cast<GLMobSchedule*>(data);
    }

    inline CString Name(const CListBox& list, int index)
    {
        GLMobSchedule* schedule = Schedule(list, index);
        return schedule ? CString(schedule->m_szName) : CString();
    }

    inline int Add(CListBox& list, const CString& label, GLMobSchedule* schedule)
    {
        const int index = list.AddString(label);
        if (index != LB_ERR && index != LB_ERRSPACE)
            list.SetItemDataPtr(index, schedule); // AddString may sort the row.
        return index;
    }

    inline void UpdateExtent(CListBox& list)
    {
        list.ModifyStyle(0, WS_HSCROLL);
        CClientDC dc(&list);
        CFont* font = list.GetFont();
        CFont* oldFont = font ? dc.SelectObject(font) : NULL;
        int width = 0;
        for (int i = 0; i < list.GetCount(); ++i)
        {
            CString label;
            list.GetText(i, label);
            const int measured = dc.GetTextExtent(label).cx + 12;
            if (measured > width) width = measured;
        }
        if (oldFont) dc.SelectObject(oldFont);
        list.SetHorizontalExtent(width);
    }
}
