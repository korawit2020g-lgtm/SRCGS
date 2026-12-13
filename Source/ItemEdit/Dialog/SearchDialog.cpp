// SearchDialog.cpp : 구현 파일입니다.
//

#include "stdafx.h"
#include <vector>
#include "../ItemEdit.h"
#include "SearchDialog.h"
#include ".\searchdialog.h"


// CSearchDialog 대화 상자입니다.

IMPLEMENT_DYNAMIC(CSearchDialog, CDialog)
CSearchDialog::CSearchDialog(CWnd* pParent /*=NULL*/)
	: CDialog(CSearchDialog::IDD, pParent)
{
	m_iSelectCount = 0;
}

CSearchDialog::~CSearchDialog()
{
}

void CSearchDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_ITEM_SEARCH_LIST, m_SearchReportList);
}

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
BEGIN_MESSAGE_MAP(CSearchDialog, CDialog)
	ON_WM_CREATE()
	ON_WM_CLOSE()
	ON_WM_DESTROY()
	ON_BN_CLICKED(IDOK, OnBnClickedOk)
	ON_BN_CLICKED(IDCANCEL, OnBnClickedCancel)
	ON_NOTIFY(NM_DBLCLK, IDC_ITEM_SEARCH_LIST, OnNMDblclkItemSearchList)
END_MESSAGE_MAP()


// CSearchDialog 메시지 처리기입니다.
int CSearchDialog::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CDialog::OnCreate(lpCreateStruct) == -1)
		return -1;

	// TODO:  여기에 특수화된 작성 코드를 추가합니다.

	return 0;
}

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

void CSearchDialog::OnClose()
{
	// TODO: 여기에 메시지 처리기 코드를 추가 및/또는 기본값을 호출합니다.

	CDialog::OnClose();
}

void CSearchDialog::OnDestroy()
{
	CDialog::OnDestroy();

	// TODO: 여기에 메시지 처리기 코드를 추가합니다.
}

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

void CSearchDialog::OnBnClickedCancel()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
//	m_iSelectCount = m_SearchReportList.GetSelectedCount();
	OnCancel();
}
