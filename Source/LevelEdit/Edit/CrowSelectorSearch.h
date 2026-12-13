#pragma once
#include "afxcmn.h"
#include "CrowListFilter.h"
#include <vector>

namespace CrowSelectorSearch
{
    struct Entry
    {
        PCROWDATA crow;
        CString name;
        Entry(PCROWDATA value, const CString& text) : crow(value), name(text) {}
    };

    // Entries are in native MID/SID order. Only matching variants are shown;
    // each tree item retains its own original Crow pointer, never its label ID.
    inline void Populate(CTreeCtrl& tree, const std::vector<Entry>& entries,
                         CString query, PCROWDATA selection)
    {
        query.Trim();
        tree.DeleteAllItems();
        HTREEITEM root = NULL, selected = NULL;
        int currentMID = -1;
        for (size_t i = 0; i < entries.size(); ++i)
        {
            const Entry& entry = entries[i];
            if (!entry.crow || (!query.IsEmpty() && !CrowListFilter::Contains(entry.name, query))) continue;
            const int mid = entry.crow->sNativeID.wMainID;
            HTREEITEM item;
            if (mid != currentMID)
            {
                currentMID = mid;
                root = tree.InsertItem(entry.name);
                item = root;
            }
            else item = tree.InsertItem(entry.name, root);
            tree.SetItemData(item, reinterpret_cast<DWORD_PTR>(entry.crow));
            if (entry.crow == selection) selected = item;
            if (!query.IsEmpty()) tree.Expand(root, TVE_EXPAND);
        }
        tree.SelectItem(selected);
        if (selected) tree.EnsureVisible(selected);
    }

    inline PCROWDATA Selected(CTreeCtrl& tree)
    {
        HTREEITEM item = tree.GetSelectedItem();
        return item ? reinterpret_cast<PCROWDATA>(tree.GetItemData(item)) : NULL;
    }
}
