param(
    [string]$SourceRoot = (Split-Path -Parent $PSScriptRoot)
)

$ErrorActionPreference = 'Stop'
$legacyEncoding = [System.Text.Encoding]::GetEncoding(949)

function Update-LegacyFile {
    param(
        [Parameter(Mandatory = $true)][string]$RelativePath,
        [Parameter(Mandatory = $true)][scriptblock]$Transform
    )

    $path = Join-Path $SourceRoot $RelativePath
    $original = [System.IO.File]::ReadAllText($path, $legacyEncoding)
    $updated = & $Transform $original
    if ($updated -eq $original) {
        Write-Host "Unchanged $path"
        return
    }

    [System.IO.File]::WriteAllText($path, $updated, $legacyEncoding)
    Write-Host "Updated $path"
}

Update-LegacyFile 'ItemEdit\resource.h' {
    param($text)
    if ($text.Contains('IDC_ITEM_LIST_ICON_IMAGE')) { return $text }
    $anchor = '#define IDC_COMBO_PARTS_TYPE            2134'
    if (-not $text.Contains($anchor)) { throw 'Could not find the resource ID insertion point.' }
    return $text.Replace($anchor, "$anchor`r`n#define IDC_ITEM_LIST_ICON_IMAGE        2200")
}

Update-LegacyFile 'ItemEdit\ItemEditDlg.h' {
    param($text)
    if (-not $text.Contains('class CIconPreview;')) {
        $text = $text.Replace('class EngineDeviceMan;', "class EngineDeviceMan;`r`nclass CIconPreview;")
    }
    if (-not $text.Contains('m_pListIconPreview')) {
        $text = $text.Replace("    EngineDeviceMan* m_pEngineDevice;`r`n", "    EngineDeviceMan* m_pEngineDevice;`r`n`tCIconPreview* m_pListIconPreview;`r`n")
    }
    if (-not $text.Contains('SetSelectedItemIcon')) {
        $text = $text.Replace("`tvoid`tSetReadMode();`r`n", "`tvoid`tSetReadMode();`r`n`tvoid`tSetSelectedItemIcon(const char* fileName);`r`n")
    }
    return $text
}

Update-LegacyFile 'ItemEdit\ItemEditDlg.cpp' {
    param($text)
    if (-not $text.Contains('#include "./IconPreview.h"')) {
        $text = $text.Replace('#include "./CommonPreview.h"', "#include `"./CommonPreview.h`"`r`n#include `"./IconPreview.h`"")
    }
    if (-not $text.Contains('m_pListIconPreview(new CIconPreview)')) {
        $text = $text.Replace(": CDialog(CItemEditDlg::IDD, pParent)`r`n{", ": CDialog(CItemEditDlg::IDD, pParent)`r`n`t, m_pListIconPreview(new CIconPreview)`r`n{")
    }
    if (-not $text.Contains('SAFE_DELETE(m_pListIconPreview)')) {
        $text = $text.Replace("CItemEditDlg::~CItemEditDlg()`r`n{`r`n}", "CItemEditDlg::~CItemEditDlg()`r`n{`r`n`tSAFE_DELETE(m_pListIconPreview);`r`n}")
    }

    if (-not $text.Contains('pListIconWnd')) {
        $pattern = '(?m)^(\s*m_pSheetTab->SetActivePage \( ITEMSUITTREEPAGE \);\r?\n)'
        if ([regex]::Matches($text, $pattern).Count -ne 1) { throw 'Could not find the ItemEdit sheet initialization point.' }
        $code = "`r`n`tCWnd* pListIconWnd = GetDlgItem(IDC_ITEM_LIST_ICON_IMAGE);`r`n`tif (pListIconWnd && m_pListIconPreview)`r`n`t{`r`n`t`tpListIconWnd->SetWindowPos(NULL, 0, 0, CIconPreview::EIconSize, CIconPreview::EIconSize, SWP_NOMOVE);`r`n`t`tm_pListIconPreview->AttachWnd(pListIconWnd->GetSafeHwnd());`r`n`t}`r`n"
        $text = [regex]::Replace($text, $pattern, ('$1' + $code), 1)
    }

    if (-not $text.Contains('m_pListIconPreview->DetachWnd')) {
        $pattern = '(?m)^(\s*SAFE_DELETE \( m_pSheetTab \);\r?\n)'
        if ([regex]::Matches($text, $pattern).Count -ne 1) { throw 'Could not find the ItemEdit shutdown point.' }
        $code = "`r`n`tif (m_pListIconPreview)`r`n`t`tm_pListIconPreview->DetachWnd();`r`n"
        $text = [regex]::Replace($text, $pattern, ('$1' + $code), 1)
    }

    if (-not $text.Contains('void CItemEditDlg::SetSelectedItemIcon')) {
        $anchor = 'void CItemEditDlg::SetReadMode()'
        if (-not $text.Contains($anchor)) { throw 'Could not find the ItemEdit method insertion point.' }
        $method = "void CItemEditDlg::SetSelectedItemIcon(const char* fileName)`r`n{`r`n`tif (m_pListIconPreview == NULL)`r`n`t`treturn;`r`n`r`n`tm_pListIconPreview->SetFileName(fileName ? CString(fileName) : CString());`r`n}`r`n`r`n"
        $text = $text.Replace($anchor, $method + $anchor)
    }
    return $text
}

Update-LegacyFile 'ItemEdit\Properties\SheetWithTab.h' {
    param($text)
    if (-not $text.Contains('SetSelectedItemIcon')) {
        $text = $text.Replace("`tvoid SearchItemSelect( BYTE dwType, char *szItemName );`r`n", "`tvoid SearchItemSelect( BYTE dwType, char *szItemName );`r`n`tvoid SetSelectedItemIcon(const char* fileName);`r`n")
    }
    return $text
}

Update-LegacyFile 'ItemEdit\Properties\SheetWithTab.cpp' {
    param($text)
    if (-not $text.Contains('void CsheetWithTab::SetSelectedItemIcon')) {
        $anchor = 'void CsheetWithTab::UpdateSuitTreePage()'
        if (-not $text.Contains($anchor)) { throw 'Could not find the SheetWithTab insertion point.' }
        $method = "void CsheetWithTab::SetSelectedItemIcon(const char* fileName)`r`n{`r`n`tCItemEditDlg* pDlg = static_cast<CItemEditDlg*>(m_pWndParent);`r`n`tif (pDlg)`r`n`t`tpDlg->SetSelectedItemIcon(fileName);`r`n}`r`n`r`n"
        $text = $text.Replace($anchor, $method + $anchor)
    }
    return $text
}

Update-LegacyFile 'ItemEdit\Properties\ItemSuitTree.h' {
    param($text)
    if (-not $text.Contains('OnTvnSelchangedTreeItem')) {
        $text = $text.Replace("`tafx_msg void OnNMDblclkTreeItem(NMHDR *pNMHDR, LRESULT *pResult);`r`n", "`tafx_msg void OnNMDblclkTreeItem(NMHDR *pNMHDR, LRESULT *pResult);`r`n`tafx_msg void OnTvnSelchangedTreeItem(NMHDR *pNMHDR, LRESULT *pResult);`r`n")
    }
    return $text
}

Update-LegacyFile 'ItemEdit\Properties\ItemSuitTree.cpp' {
    param($text)
    if (-not $text.Contains('ON_NOTIFY(TVN_SELCHANGED')) {
        $text = $text.Replace("`tON_NOTIFY(NM_DBLCLK, IDC_TREE_ITEM, OnNMDblclkTreeItem)`r`n", "`tON_NOTIFY(NM_DBLCLK, IDC_TREE_ITEM, OnNMDblclkTreeItem)`r`n`tON_NOTIFY(TVN_SELCHANGED, IDC_TREE_ITEM, OnTvnSelchangedTreeItem)`r`n")
    }
    if (-not $text.Contains('void CItemSuitTree::OnTvnSelchangedTreeItem')) {
        $anchor = 'void CItemSuitTree::OnNMDblclkTreeItem(NMHDR *pNMHDR, LRESULT *pResult)'
        if (-not $text.Contains($anchor)) { throw 'Could not find the ItemSuitTree selection handler insertion point.' }
        $method = "void CItemSuitTree::OnTvnSelchangedTreeItem(NMHDR *pNMHDR, LRESULT *pResult)`r`n{`r`n`tNMTREEVIEW* pTreeView = reinterpret_cast<NMTREEVIEW*>(pNMHDR);`r`n`tHTREEITEM hItem = pTreeView ? pTreeView->itemNew.hItem : m_ctrlItemTree.GetSelectedItem();`r`n`tPITEMNODE pItemNode = hItem ? reinterpret_cast<PITEMNODE>(m_ctrlItemTree.GetItemData(hItem)) : NULL;`r`n`r`n`tSetSelectItem(pItemNode);`r`n`tif (pItemNode)`r`n`t`tm_pSheetTab->SetSelectedItemIcon(pItemNode->m_sItem.GetInventoryFile());`r`n`telse`r`n`t`tm_pSheetTab->SetSelectedItemIcon(NULL);`r`n`r`n`t*pResult = 0;`r`n}`r`n`r`n"
        $text = $text.Replace($anchor, $method + $anchor)
    }
    return $text
}
