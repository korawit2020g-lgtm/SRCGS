// AllItemView.cpp : 구현 파일입니다.
//

#include "stdafx.h"

#include "../LevelEdit.h"
#include "./LevelSheetWithTab.h"
#include "./CrowTree.h"
#include "../../RanLogic/Crow/GLCrowDataMan.h"
#include "CrowListNames.h"

namespace { const UINT_PTR CrowNameSearchTimer = 6332; }

// CCrowTree 대화 상자입니다.

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNAMIC(CCrowTree, CPropertyPage)
CCrowTree::CCrowTree()
	: CPropertyPage(CCrowTree::IDD)
{
	m_CalledPage = -1;
	m_bDlgInit = FALSE;	
	m_bNativeIDInit = FALSE;
}

CCrowTree::~CCrowTree()
{	
}

void CCrowTree::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_TREE_ITEM, m_ctrlItemTree);
}


BEGIN_MESSAGE_MAP(CCrowTree, CPropertyPage)
	ON_WM_SHOWWINDOW()
	ON_WM_TIMER()
	ON_WM_DESTROY()
	ON_EN_CHANGE(IDC_EDIT_CROW_SELECTOR_SEARCH, OnNameSearchChanged)
	ON_BN_CLICKED(IDC_BUTTON_CROW_SELECTOR_RESET, OnNameSearchReset)
	ON_NOTIFY(TVN_SELCHANGED, IDC_TREE_ITEM, OnTreeSelectionChanged)
	ON_BN_CLICKED(IDC_BUTTON_OK, OnBnClickedButtonOk)
	ON_BN_CLICKED(IDC_BUTTON_CANCEL, OnBnClickedButtonCancel)
END_MESSAGE_MAP()


// CCrowTree 메시지 처리기입니다.

BOOL CCrowTree::OnInitDialog()
{
	CPropertyPage::OnInitDialog();

	CreateNameSearch();
	m_bDlgInit = TRUE;
	// OnShowWindow populates this selector when it is actually opened.

	return TRUE;  // return TRUE unless you set the focus to a control
	// 예외: OCX 속성 페이지는 FALSE를 반환해야 합니다.
}

BOOL CCrowTree::UpdateTreeItem ()
{
	if ( !m_bDlgInit )
	{
		return FALSE;
	}

	KillTimer(CrowNameSearchTimer);
	m_searchEntries.clear();
	CrowListNames::EnsureText();
	for ( int MID = 0; MID < GLCrowDataMan::MAX_CROW_MID; MID++ )
	{
		for ( int SID = 0; SID < GLCrowDataMan::MAX_CROW_SID; SID++ )
		{        		
			PCROWDATA pItem = GLCrowDataMan::GetInstance().GetCrowData ( MID, SID );

			if ( pItem )
			{
				m_searchEntries.push_back(CrowSelectorSearch::Entry(pItem,
					CrowListNames::Name(*pItem, pItem->sNativeID)));
			}
		}
	}

	// Drop old tree pointers before consulting newly loaded native data.
	m_ctrlItemTree.DeleteAllItems();
	ApplyNameSearch();

	return TRUE;
}

void CCrowTree::OnShowWindow(BOOL bShow, UINT nStatus)
{
	CPropertyPage::OnShowWindow(bShow, nStatus);

	if ( bShow )
	{
		UpdateTreeItem ();
	}
	else KillTimer(CrowNameSearchTimer);
}

void CCrowTree::CleanAllItem ()
{
	if ( !m_bDlgInit )	return;

	m_ctrlItemTree.DeleteAllItems ();
	m_searchEntries.clear();
	KillTimer(CrowNameSearchTimer);
}

void CCrowTree::OnBnClickedButtonOk()
{
	ApplyNameSearch(); // Commit a pending keystroke before using the selection.
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	SNATIVEID	NativeID;

	PCROWDATA pItem = CrowSelectorSearch::Selected(m_ctrlItemTree);
	if (!pItem || !m_pSheetTab || m_CalledPage < 0) return;

	if ( m_CalledPage == MOBSETPAGEINDEX )
	{
		SNATIVEID NativeID = pItem->sNativeID;
		m_pSheetTab->m_MobSetPage.SetNewID ( NativeID.wMainID, NativeID.wSubID );
	}

	m_pSheetTab->SetActivePage ( m_CalledPage );
	m_bNativeIDInit = FALSE;
}

void CCrowTree::OnBnClickedButtonCancel()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	m_pSheetTab->SetActivePage ( m_CalledPage );
	m_bNativeIDInit = FALSE;
}

void CCrowTree::SetPropertyData ( int CalledPage, SNATIVEID NativeID )
{
	m_CalledPage = CalledPage;
	m_NativeID = NativeID;

	m_bNativeIDInit = TRUE;
}

void CCrowTree::CreateNameSearch()
{
	CRect treeRect;
	m_ctrlItemTree.GetWindowRect(&treeRect);
	ScreenToClient(&treeRect);
	CRect row(0,0,0,18);
	MapDialogRect(&row);
	const int height = row.Height();
	CRect resetSize(0,0,16,13);
	MapDialogRect(&resetSize);
	CRect editRect(treeRect.left,treeRect.top,treeRect.right-resetSize.Width()-4,treeRect.top+resetSize.Height());
	m_nameSearch.Create(WS_CHILD|WS_VISIBLE|WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL, editRect, this, IDC_EDIT_CROW_SELECTOR_SEARCH);
	m_nameSearch.SetFont(GetFont());
	m_nameSearch.SetLimitText(128);
	m_nameSearch.SendMessage(EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"Search Crow name"));
	CRect resetRect(editRect.right+4,editRect.top,treeRect.right,editRect.bottom);
	m_searchReset.Create("X",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_PUSHBUTTON, resetRect,this,IDC_BUTTON_CROW_SELECTOR_RESET);
	m_searchReset.SetFont(GetFont());
	treeRect.top += height;
	m_ctrlItemTree.MoveWindow(treeRect);
}

void CCrowTree::ApplyNameSearch()
{
	if (!m_bDlgInit) return;
	KillTimer(CrowNameSearchTimer);
	CString query;
	m_nameSearch.GetWindowText(query);
	PCROWDATA selected = CrowSelectorSearch::Selected(m_ctrlItemTree);
	if (!selected && m_bNativeIDInit)
		selected = GLCrowDataMan::GetInstance().GetCrowData(m_NativeID.wMainID,m_NativeID.wSubID);
	m_ctrlItemTree.SetRedraw(FALSE);
	CrowSelectorSearch::Populate(m_ctrlItemTree,m_searchEntries,query,selected);
	GetDlgItem(IDC_BUTTON_OK)->EnableWindow(CrowSelectorSearch::Selected(m_ctrlItemTree) != NULL);
	m_ctrlItemTree.SetRedraw(TRUE);
	m_ctrlItemTree.Invalidate();
}

void CCrowTree::OnNameSearchChanged()
{
	if (m_bDlgInit) SetTimer(CrowNameSearchTimer,250,NULL);
}

void CCrowTree::OnNameSearchReset()
{
	m_nameSearch.SetWindowText("");
	ApplyNameSearch();
	m_nameSearch.SetFocus();
}

void CCrowTree::OnTimer(UINT_PTR timer)
{
	if (timer == CrowNameSearchTimer) ApplyNameSearch();
	else CPropertyPage::OnTimer(timer);
}

void CCrowTree::OnDestroy()
{
	KillTimer(CrowNameSearchTimer);
	m_bDlgInit = FALSE;
	m_searchEntries.clear();
	CPropertyPage::OnDestroy();
}

void CCrowTree::OnTreeSelectionChanged(NMHDR*, LRESULT* pResult)
{
	if (m_bDlgInit)
		GetDlgItem(IDC_BUTTON_OK)->EnableWindow(CrowSelectorSearch::Selected(m_ctrlItemTree) != NULL);
	*pResult = 0;
}

BOOL CCrowTree::PreTranslateMessage(MSG* pMsg)
{
	if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_RETURN &&
		pMsg->hwnd == m_nameSearch.GetSafeHwnd())
	{
		ApplyNameSearch();
		return TRUE;
	}
	return CPropertyPage::PreTranslateMessage(pMsg);
}
