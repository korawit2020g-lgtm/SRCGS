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
        throw "No changes were produced for '$path'."
    }

    [System.IO.File]::WriteAllText($path, $updated, $legacyEncoding)
    Write-Host "Updated $path"
}

function Replace-RegexOnce {
    param(
        [string]$Text,
        [string]$Pattern,
        [string]$Replacement,
        [string]$Description
    )

    $matches = [regex]::Matches($Text, $Pattern)
    if ($matches.Count -ne 1) {
        throw "Expected one match for $Description, found $($matches.Count)."
    }

    return [regex]::Replace($Text, $Pattern, $Replacement, 1)
}

Update-LegacyFile 'ItemEdit\Dialog\SearchDialog.cpp' {
    param($text)

    $itemStorage = @'
void CSearchDialog::ClearItem()
{
	m_vecSearchItemList.clear();
	if (m_SearchReportList.GetSafeHwnd())
		m_SearchReportList.DeleteAllItems();
}

void CSearchDialog::InsertReportItem( const std::vector<SSearchItemList>& vecSearchItemList )
{
	m_vecSearchItemList = vecSearchItemList;
	if (m_SearchReportList.GetSafeHwnd())
		m_SearchReportList.DeleteAllItems();
}
'@
    $text = Replace-RegexOnce $text '(?ms)^void CSearchDialog::ClearItem\(\)\r?\n\{.*?^\}\r?\n\r?\nvoid CSearchDialog::InsertReportItem\(.*?^\}\r?$' $itemStorage 'search-result storage methods'

    $text = $text.Replace(
        "`tON_BN_CLICKED(IDCANCEL, OnBnClickedCancel)`r`n",
        "`tON_BN_CLICKED(IDCANCEL, OnBnClickedCancel)`r`n`tON_NOTIFY(NM_DBLCLK, IDC_ITEM_SEARCH_LIST, OnNMDblclkItemSearchList)`r`n")

    $initDialog = @'
BOOL CSearchDialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_iSelectCount = -1;
	m_SearchReportList.SetExtendedStyle(m_SearchReportList.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

	m_SearchReportList.InsertColumn(0, "MID", LVCFMT_LEFT, 45);
	m_SearchReportList.InsertColumn(1, "SID", LVCFMT_LEFT, 45);
	m_SearchReportList.InsertColumn(2, "Item Name", LVCFMT_LEFT, 150);
	m_SearchReportList.InsertColumn(3, "Matched Value", LVCFMT_LEFT, 150);

	m_SearchReportList.SetRedraw(FALSE);
	char szTempChar[32];
	for (UINT i = 0; i < m_vecSearchItemList.size(); ++i)
	{
		sprintf_s(szTempChar, "%d", m_vecSearchItemList[i].MID);
		m_SearchReportList.InsertItem(i, szTempChar);
		sprintf_s(szTempChar, "%d", m_vecSearchItemList[i].SID);
		m_SearchReportList.SetItemText(i, 1, szTempChar);
		m_SearchReportList.SetItemText(i, 2, m_vecSearchItemList[i].szItemName);
		m_SearchReportList.SetItemText(i, 3, m_vecSearchItemList[i].szItemValue);
	}
	m_SearchReportList.SetRedraw(TRUE);
	m_SearchReportList.Invalidate(FALSE);

	if (!m_vecSearchItemList.empty())
	{
		m_SearchReportList.SetItemState(0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
		m_SearchReportList.EnsureVisible(0, FALSE);
		m_SearchReportList.SetFocus();
		return FALSE;
	}

	return TRUE;
}
'@
    $text = Replace-RegexOnce $text '(?ms)^BOOL CSearchDialog::OnInitDialog\(\)\r?\n\{.*?^\}\r?\n\r?\nvoid CSearchDialog::OnClose' ($initDialog + "`r`n`r`nvoid CSearchDialog::OnClose") 'search dialog initialization'

    $goTo = @'
void CSearchDialog::OnBnClickedOk()
{
	POSITION pos = m_SearchReportList.GetFirstSelectedItemPosition();
	if (pos == NULL)
	{
		MessageBox("Select an item first.", "Search Results", MB_OK | MB_ICONINFORMATION);
		return;
	}

	m_iSelectCount = m_SearchReportList.GetNextSelectedItem(pos);
	if (m_iSelectCount < 0 || m_iSelectCount >= static_cast<int>(m_vecSearchItemList.size()))
	{
		MessageBox("The selected search result is no longer available.", "Search Results", MB_OK | MB_ICONWARNING);
		return;
	}

	OnOK();
}

void CSearchDialog::OnNMDblclkItemSearchList(NMHDR* pNMHDR, LRESULT* pResult)
{
	UNREFERENCED_PARAMETER(pNMHDR);
	*pResult = 0;
	OnBnClickedOk();
}
'@
    $text = Replace-RegexOnce $text '(?ms)^void CSearchDialog::OnBnClickedOk\(\)\r?\n\{.*?^\}\r?\n\r?\nvoid CSearchDialog::OnBnClickedCancel' ($goTo + "`r`n`r`nvoid CSearchDialog::OnBnClickedCancel") 'Go To selection handler'
    return $text
}

Update-LegacyFile 'ItemEdit\Dialog\SearchDialog.h' {
    param($text)
    $text = $text.Replace(
        'void InsertReportItem( std::vector<SSearchItemList> vecSearchItemList );',
        'void InsertReportItem( const std::vector<SSearchItemList>& vecSearchItemList );')
    $text = $text.Replace(
        "`tafx_msg void OnBnClickedCancel();`r`n",
        "`tafx_msg void OnBnClickedCancel();`r`n`tafx_msg void OnNMDblclkItemSearchList(NMHDR* pNMHDR, LRESULT* pResult);`r`n")
    return $text
}

Update-LegacyFile 'ItemEdit\Properties\ItemSuitTreeEx.cpp' {
    param($text)

    $searchFunction = @'
void CItemSuitTree::SearchItemSelect( BYTE dwType, char *szItemName )
{
	// Clear only marks created by the previous search. The old implementation
	// updated every tree checkbox for every search and blocked the UI thread.
	for (size_t i = 0; i < m_vecSearchItemList.size(); ++i)
	{
		const int oldMID = m_vecSearchItemList[i].MID;
		const int oldSID = m_vecSearchItemList[i].SID;
		if (oldMID >= 0 && oldMID < GLItemMan::MAX_MID && oldSID >= 0 && oldSID < GLItemMan::MAX_SID)
		{
			HTREEITEM hOldItem = m_TreeItemList[oldMID][oldSID];
			if (hOldItem)
				m_ctrlItemTree.SetCheck(hOldItem, FALSE);
		}
	}
	m_vecSearchItemList.clear();

	if (szItemName == NULL || szItemName[0] == '\0')
		return;

	std::string query(szItemName);
	CString queryText(query.c_str());
	queryText.Trim();
	queryText.MakeLower();
	if (queryText.IsEmpty())
		return;

	int searchMID = -1;
	int searchSID = -1;
	int itemType = -1;
	int beginMID = 0;
	int endMID = GLItemMan::MAX_MID;
	int beginSID = 0;
	int endSID = GLItemMan::MAX_SID;

	if (dwType == 0)
	{
		const char* separator = strpbrk(szItemName, ",/: -");
		if (separator == NULL)
			return;

		searchMID = atoi(szItemName);
		searchSID = atoi(separator + 1);
		if (searchMID < 0 || searchMID >= GLItemMan::MAX_MID || searchSID < 0 || searchSID >= GLItemMan::MAX_SID)
			return;

		beginMID = searchMID;
		endMID = searchMID + 1;
		beginSID = searchSID;
		endSID = searchSID + 1;
	}
	else if (dwType == 4)
	{
		itemType = atoi(szItemName);
	}

	for (int MID = beginMID; MID < endMID; ++MID)
	{
		for (int SID = beginSID; SID < endSID; ++SID)
		{
			const SITEM* pItem = GLogicData::GetInstance().GetItem(MID, SID);
			if (pItem == NULL)
				continue;

			bool matched = false;
			CString candidate;
			switch (dwType)
			{
			case 0:
				matched = (searchMID == MID && searchSID == SID);
				break;

			case 1:
				candidate = pItem->GetName();
				candidate.MakeLower();
				matched = candidate.Find(queryText) >= 0;
				break;

			case 2:
				candidate = pItem->sBasicOp.strInventoryFile.c_str();
				candidate.MakeLower();
				matched = candidate.Find(queryText) >= 0;
				break;

			case 3:
				for (int actor = 0; actor < GLCI_NUM_ACTOR; ++actor)
				{
					candidate = pItem->sBasicOp.strWearingFile[actor].c_str();
					candidate.MakeLower();
					if (candidate.Find(queryText) >= 0)
					{
						matched = true;
						break;
					}
				}
				break;

			case 4:
				matched = (pItem->sBasicOp.emItemType == itemType);
				break;
			}

			if (!matched)
				continue;

			HTREEITEM hItem = m_TreeItemList[MID][SID];
			if (hItem)
				m_ctrlItemTree.SetCheck(hItem, TRUE);

			SSearchItemList result;
			result.MID = MID;
			result.SID = SID;
			strncpy_s(result.szItemName, MAX_PATH, pItem->GetName(), _TRUNCATE);
			strncpy_s(result.szItemValue, MAX_PATH, query.c_str(), _TRUNCATE);
			m_vecSearchItemList.push_back(result);
		}
	}
}
'@
    $text = Replace-RegexOnce $text '(?ms)^void CItemSuitTree::SearchItemSelect\( BYTE dwType, char \*szItemName \)\r?\n\{.*?^\}\r?\n\r?\nvoid CItemSuitTree::SetSelectIndex' ($searchFunction + "`r`n`r`nvoid CItemSuitTree::SetSelectIndex") 'item search implementation'

    $selectFunction = @'
void CItemSuitTree::SetSelectIndex( int iSelectIndex )
{
	if (iSelectIndex < 0 || iSelectIndex >= static_cast<int>(m_vecSearchItemList.size()))
	{
		MessageBox("Select an item first.", "Search Results", MB_OK | MB_ICONINFORMATION);
		return;
	}

	const int MID = m_vecSearchItemList[iSelectIndex].MID;
	const int SID = m_vecSearchItemList[iSelectIndex].SID;
	if (MID < 0 || MID >= GLItemMan::MAX_MID || SID < 0 || SID >= GLItemMan::MAX_SID)
		return;

	HTREEITEM hItem = m_TreeItemList[MID][SID];
	if (hItem == NULL)
	{
		MessageBox("The selected item is not present in the item tree.", "Search Results", MB_OK | MB_ICONWARNING);
		return;
	}

	SetSelectItem(NULL);
	m_ctrlItemTree.SelectItem(hItem);
	m_ctrlItemTree.EnsureVisible(hItem);
	SetSelectItem((PITEMNODE)m_ctrlItemTree.GetItemData(hItem));
	m_ctrlItemTree.SetFocus();
}
'@
    $text = Replace-RegexOnce $text '(?ms)^void CItemSuitTree::SetSelectIndex\( int iSelectIndex \)\r?\n\{.*?^\}\s*$' $selectFunction 'Go To tree selection'
    return $text
}

Update-LegacyFile 'ItemEdit\Properties\SheetWithTab.h' {
    param($text)
    $text = $text.Replace(
        'void SetSelectIndex( int iSelectIndex ) { m_ItemSuitTreePage.SetSelectIndex( iSelectIndex ); };',
        'void SetSelectIndex( int iSelectIndex ) { SetActivePage( ITEMSUITTREEPAGE ); m_ItemSuitTreePage.SetSelectIndex( iSelectIndex ); };')
    $text = $text.Replace(
        'std::vector<SSearchItemList> GetSearchItemList() { return m_ItemSuitTreePage.m_vecSearchItemList; }',
        'const std::vector<SSearchItemList>& GetSearchItemList() const { return m_ItemSuitTreePage.m_vecSearchItemList; }')
    return $text
}

Update-LegacyFile 'ItemEdit\ItemEditDlg.cpp' {
    param($text)

    $searchHandler = @'
void CItemEditDlg::OnBnClickedItemSearchButton()
{
	char szTempChar[256] = {0};
	GetDlgItem(IDC_ITEM_SEARCH_EDIT)->GetWindowText(szTempChar, 256);
	if (strlen(szTempChar) == 0)
	{
		MessageBox("Enter a search value.", "Item Search", MB_OK | MB_ICONINFORMATION);
		return;
	}

	CWnd* pSearchButton = GetDlgItem(IDC_ITEM_SEARCH_BUTTON);
	pSearchButton->EnableWindow(FALSE);
	pSearchButton->SetWindowText("Searching...");
	CWaitCursor waitCursor;

	const int nSearchType = static_cast<int>(GetDlgItem(IDC_ITEM_SEARCH_COMBO)->SendMessage(CB_GETCURSEL, 0, 0));
	m_pSheetTab->SearchItemSelect(nSearchType, szTempChar);
	const std::vector<SSearchItemList>& results = m_pSheetTab->GetSearchItemList();
	m_wndSearchDlg.InsertReportItem(results);

	pSearchButton->SetWindowText("Search");
	pSearchButton->EnableWindow(TRUE);

	if (results.empty())
	{
		MessageBox("No matching items were found.", "Item Search", MB_OK | MB_ICONINFORMATION);
		return;
	}

	if (m_wndSearchDlg.DoModal() == IDOK)
		m_pSheetTab->SetSelectIndex(m_wndSearchDlg.GetSelectItem());
}
'@
    $text = Replace-RegexOnce $text '(?ms)^void CItemEditDlg::OnBnClickedItemSearchButton\(\)\r?\n\{.*?^\}\r?\n\r?\nvoid CItemEditDlg::OnBnClickedSearchReportButton' ($searchHandler + "`r`n`r`nvoid CItemEditDlg::OnBnClickedSearchReportButton") 'main search handler'

    $resultsHandler = @'
void CItemEditDlg::OnBnClickedSearchReportButton()
{
	if (m_pSheetTab->GetSearchItemList().empty())
	{
		MessageBox("Search for an item first.", "Item Search", MB_OK | MB_ICONINFORMATION);
		return;
	}

	if (m_wndSearchDlg.DoModal() == IDOK)
		m_pSheetTab->SetSelectIndex(m_wndSearchDlg.GetSelectItem());
}
'@
    $text = Replace-RegexOnce $text '(?ms)^void CItemEditDlg::OnBnClickedSearchReportButton\(\)\r?\n\{.*?^\}\r?$' $resultsHandler 'results button handler'
    return $text
}

Update-LegacyFile 'ItemEdit\ItemEdit.rc' {
    param($text)

    $dialog = @'
IDD_ITEM_SEARCH_DIALOG DIALOGEX 0, 0, 420, 220
STYLE DS_SETFONT | DS_MODALFRAME | DS_FIXEDSYS | WS_POPUP | WS_CAPTION | WS_SYSMENU
CAPTION "Search Results"
FONT 8, "MS Shell Dlg", 400, 0, 0x1
BEGIN
    CONTROL         "",IDC_ITEM_SEARCH_LIST,"SysListView32",LVS_REPORT | LVS_SINGLESEL | LVS_ALIGNLEFT | WS_BORDER | WS_TABSTOP,7,7,406,187
    DEFPUSHBUTTON   "Go To Item",IDOK,274,199,65,14
    PUSHBUTTON      "Close",IDCANCEL,343,199,70,14
END
'@
    $pattern = '(?ms)^IDD_ITEM_SEARCH_DIALOG\s+DIALOGEX\b.*?^END\r?$'
    $matches = [regex]::Matches($text, $pattern)
    if ($matches.Count -ne 2) {
        throw "Expected two IDD_ITEM_SEARCH_DIALOG blocks, found $($matches.Count)."
    }

    for ($i = $matches.Count - 1; $i -ge 0; --$i) {
        $match = $matches[$i]
        $text = $text.Remove($match.Index, $match.Length).Insert($match.Index, $dialog.TrimEnd("`r", "`n"))
    }
    return $text
}
