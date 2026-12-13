// DlgLevelEdit.cpp : 구현 파일입니다.
//

#include "stdafx.h"

#include "../LevelEdit.h"
#include "../Edit/LevelSheetWithTab.h"

#include "./DlgLevelEdit.h"
#include "./LevelUfLayout.h"


// CDlgLevelEdit 대화 상자입니다.

IMPLEMENT_DYNAMIC(CDlgLevelEdit, CDialog)
CDlgLevelEdit::CDlgLevelEdit(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgLevelEdit::IDD, pParent),
	m_pSheetTab(NULL),
    m_pUfLayout(NULL),
    m_bUfLayout(true),
	m_bINIT(FALSE),
    m_bUpdatingScrollLayout(false),
	m_nSheetLeft(0),
	m_nSheetTop(0),
	m_nSheetWidth(0),
	m_nSheetHeight(0),
	m_nScrollPos(0)
{
}

CDlgLevelEdit::~CDlgLevelEdit()
{
}

void CDlgLevelEdit::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_COMBO_PAGE, m_comboPage);
}


BEGIN_MESSAGE_MAP(CDlgLevelEdit, CDialog)
ON_CBN_SELCHANGE(IDC_COMBO_PAGE, OnCbnSelchangeComboPage)
    ON_CBN_SELCHANGE(IDC_LEVEL_LAYOUT_GROUP, OnCbnSelchangeLayoutGroup)
    ON_BN_CLICKED(IDC_LEVEL_OPEN_PAGE, OnBnClickedOpenPage)
    ON_BN_CLICKED(IDC_LEVEL_SAVE_DOCUMENT, OnBnClickedSaveDocument)
    ON_BN_CLICKED(IDC_LEVEL_CLOSE_PAGE, OnBnClickedClosePage)
    ON_MESSAGE(WM_APP + 117, OnUfLayoutRefresh)
	ON_WM_SIZE()
	ON_WM_VSCROLL()
END_MESSAGE_MAP()


// CDlgLevelEdit 메시지 처리기입니다.

BOOL CDlgLevelEdit::OnInitDialog()
{
	CDialog::OnInitDialog();
    m_pUfLayout = new CLevelUfLayout;
    m_pUfLayout->Init(GetSafeHwnd());


	CRect SheetRect;
	CWnd *pWnd;

	//	Note : Sheet 1 를 만든다.
	//
	pWnd = GetDlgItem ( IDC_STATIC_SHEETTAP );
	pWnd->GetWindowRect ( SheetRect );
	ScreenToClient ( &SheetRect );

	// The original resource leaves 131 dialog units above the property sheet.
	// On a 720p desktop that pushes all edit fields below the visible dock bar.
	// Keep the page's designed height, but start it immediately below the page
	// selector and allow the docked dialog to scroll to the remaining fields.
	CRect ComboRect;
	m_comboPage.GetWindowRect ( ComboRect );
	ScreenToClient ( &ComboRect );
	m_nSheetLeft = SheetRect.left;
	m_nSheetTop = SheetRect.top;
	m_nSheetWidth = SheetRect.Width();
	m_nSheetHeight = SheetRect.Height();
	m_nScrollPos = 0;
	SheetRect.SetRect ( m_nSheetLeft, m_nSheetTop,
		m_nSheetLeft + m_nSheetWidth, m_nSheetTop + m_nSheetHeight );
	ModifyStyle ( 0, WS_VSCROLL );

	m_pSheetTab = new CsheetWithTab ( SheetRect, this );
	m_pSheetTab->Create( this, WS_CHILD|WS_VISIBLE|WS_TABSTOP, 0 );
	m_pSheetTab->SetActivePage ( MAINPAGEINDEX );

    CComboBox* group = static_cast<CComboBox*>(GetDlgItem(IDC_LEVEL_LAYOUT_GROUP));
    group->AddString("UF");
    group->AddString("GS Extra");
    group->SetCurSel(0);
    FillPageChoices();

	m_bINIT = TRUE;
    OpenSelectedPage();
	return TRUE;  // return TRUE unless you set the focus to a control
	// 예외: OCX 속성 페이지는 FALSE를 반환해야 합니다.
}

void CDlgLevelEdit::PostNcDestroy()
{
	SAFE_DELETE(m_pSheetTab);
    SAFE_DELETE(m_pUfLayout);

	CDialog::PostNcDestroy();
}

void CDlgLevelEdit::FillPageChoices()
{
    m_comboPage.ResetContent();
    CComboBox* group = static_cast<CComboBox*>(GetDlgItem(IDC_LEVEL_LAYOUT_GROUP));
    const bool uf = group->GetCurSel() == 0;
    struct Choice { const char* text; int page; };
    static const Choice ufPages[] = {
        {"BasicInfo Page", MAINPAGEINDEX}, {"Condition Page", REQUIREINDEX},
        {"CrowList Page", MOBSETPAGEINDEX}, {"GateList Page", LANDGATEINDEX},
        {"EffectList Page", SINGLEFFECTINDEX}, {"LandMarkList Page", LANDMARKINDEX},
        {"Etc Functions", ETCFUNCINDEX}
    };
    static const Choice gsPages[] = {
        {"Basic / Navi / Render", MAINPAGEINDEX}, {"Conditions (all GS options)", REQUIREINDEX},
        {"Crow (all GS options)", MOBSETPAGEINDEX}, {"Gate (all GS options)", LANDGATEINDEX},
        {"Effect (all GS options)", SINGLEFFECTINDEX}, {"Landmark (all GS options)", LANDMARKINDEX},
        {"Etc (all GS options)", ETCFUNCINDEX}, {"Material Setting", MATERIALSETPAGEINDEX},
        {"Effect Manager - Layer", SINGLEFFECTLAYERINDEX},
        {"Collision Manager - Base", COLLISIONINDEX}, {"Collision Manager - Layer", COLLISIONLAYERINDEX}
    };
    const Choice* choices = uf ? ufPages : gsPages;
    const size_t count = uf ? sizeof(ufPages)/sizeof(ufPages[0]) : sizeof(gsPages)/sizeof(gsPages[0]);
    for (size_t i = 0; i < count; ++i)
    {
        const int row = m_comboPage.AddString(choices[i].text);
        m_comboPage.SetItemData(row, choices[i].page);
    }
    m_comboPage.SetCurSel(0);
}

void CDlgLevelEdit::OnCbnSelchangeComboPage()
{
    // UF workflow: choose a page first, then press Open. No implicit data write.
}

void CDlgLevelEdit::OnCbnSelchangeLayoutGroup()
{
    FillPageChoices();
}

void CDlgLevelEdit::OnBnClickedOpenPage()
{
    OpenSelectedPage();
}

void CDlgLevelEdit::OnBnClickedSaveDocument()
{
    // Preserve GS's explicit Apply/Register -> Save workflow and validation.
    // This is the existing File/Save command, not a second file writer.
    AfxGetMainWnd()->SendMessage(WM_COMMAND, ID_FILE_SAVE);
}

void CDlgLevelEdit::OnBnClickedClosePage()
{
    if (!m_pSheetTab || !m_pUfLayout) return;
    m_pUfLayout->Restore(m_pSheetTab->GetActivePage());
    switch (m_pSheetTab->GetActiveIndex())
    {
    case MOBSETPAGEINDEX: m_pSheetTab->m_MobSetPage.OnBnClickedButtonCancel(); break;
    case LANDGATEINDEX: m_pSheetTab->m_LandGatePage.UpdateContrl(); break;
    case SINGLEFFECTINDEX: m_pSheetTab->m_SingleEffect.UpdateContrl(); break;
    case LANDMARKINDEX: m_pSheetTab->m_LandMarkPage.UpdateContrl(); break;
    default:
        static_cast<CComboBox*>(GetDlgItem(IDC_LEVEL_LAYOUT_GROUP))->SetCurSel(0);
        FillPageChoices();
        OpenSelectedPage();
        return;
    }
    m_nScrollPos = 0;
    RefreshUfLayout();
}

void CDlgLevelEdit::OpenSelectedPage()
{
    if (!m_bINIT || !m_pSheetTab || !m_pUfLayout) return;
    const int row = m_comboPage.GetCurSel();
    if (row == CB_ERR) return;
    const int choice = static_cast<int>(m_comboPage.GetItemData(row));
    const int page = choice == MATERIALSETPAGEINDEX ? MOBSETPAGEINDEX : choice;
    if (page < 0 || page >= m_pSheetTab->GetPageCount()) return;
    const bool samePage = m_pSheetTab->GetActiveIndex() == page &&
        (page != MOBSETPAGEINDEX || !!CMobSetPage::m_bMaterial == (choice == MATERIALSETPAGEINDEX));
    m_pUfLayout->Restore(m_pSheetTab->GetActivePage());
    m_bUfLayout = static_cast<CComboBox*>(GetDlgItem(IDC_LEVEL_LAYOUT_GROUP))->GetCurSel() == 0;
    m_pUfLayout->SetUf(m_bUfLayout);
    if (!m_pSheetTab->SetActivePage(page)) return;
    m_pUfLayout->Restore(m_pSheetTab->GetActivePage());
    if (!samePage) switch (choice)
    {
    case MOBSETPAGEINDEX:
    case MATERIALSETPAGEINDEX:
        CMobSetPage::m_bMaterial = choice == MATERIALSETPAGEINDEX;
        m_pSheetTab->m_MobSetPage.ActiveMobSetEdit(); break;
    case LANDGATEINDEX: m_pSheetTab->m_LandGatePage.ActiveLandGateEdit(); break;
    case SINGLEFFECTINDEX: m_pSheetTab->m_SingleEffect.ActiveSingleEffectIndex(); break;
    case SINGLEFFECTLAYERINDEX: m_pSheetTab->m_SingleEffectLayer.ActiveSingleEffectLayerIndex(); break;
    case COLLISIONINDEX: m_pSheetTab->m_Collision.ActiveCollisionIndex(); break;
    case COLLISIONLAYERINDEX: m_pSheetTab->m_CollisionLayer.ActiveCollisionLayerIndex(); break;
    }
    m_nScrollPos = 0;
    RefreshUfLayout();
}

void CDlgLevelEdit::RefreshUfLayout()
{
    if (!m_bINIT || !m_pSheetTab || !m_pUfLayout) return;
    const int height = m_pUfLayout->Apply(m_pSheetTab->GetActiveIndex(), m_pSheetTab->GetActivePage());
    CRect units(0,0,286,height + 4);
    MapDialogRect(&units);
    m_nSheetHeight = units.Height();
    UpdateScrollLayout();
}

LRESULT CDlgLevelEdit::OnUfLayoutRefresh(WPARAM, LPARAM)
{
    RefreshUfLayout();
    return 0;
}

void CDlgLevelEdit::UpdateScrollLayout()
{
	if ( m_bUpdatingScrollLayout || !m_bINIT || !m_pSheetTab || !::IsWindow(m_pSheetTab->GetSafeHwnd()) )
		return;

    m_bUpdatingScrollLayout = true;
	CRect ClientRect;
	GetClientRect ( &ClientRect );
	const int nPageHeight = max ( 1, ClientRect.Height() - m_nSheetTop );
	const int nMaxScroll = max ( 0, m_nSheetHeight - nPageHeight );

	m_nScrollPos = max ( 0, min ( m_nScrollPos, nMaxScroll ) );

	SCROLLINFO ScrollInfo = { sizeof(SCROLLINFO) };
	ScrollInfo.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
	ScrollInfo.nMin = 0;
	ScrollInfo.nMax = max ( 0, m_nSheetHeight - 1 );
	ScrollInfo.nPage = nPageHeight;
	ScrollInfo.nPos = m_nScrollPos;
	SetScrollInfo ( SB_VERT, &ScrollInfo, TRUE );
	ShowScrollBar ( SB_VERT, nMaxScroll > 0 );

    // ClientRect already excludes a visible native scrollbar. Do not subtract twice.
    GetClientRect(&ClientRect);
    const int nSheetWidth = max(1, ClientRect.Width() - m_nSheetLeft);
    CRect current;
    m_pSheetTab->GetWindowRect(&current);
    ScreenToClient(&current);
    CRect target(m_nSheetLeft, m_nSheetTop - m_nScrollPos,
        m_nSheetLeft + nSheetWidth, m_nSheetTop - m_nScrollPos + m_nSheetHeight);
    if (current != target) m_pSheetTab->MoveWindow(target, TRUE);
    m_bUpdatingScrollLayout = false;
}

void CDlgLevelEdit::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize ( nType, cx, cy );
	UpdateScrollLayout();
}

void CDlgLevelEdit::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	SCROLLINFO ScrollInfo = { sizeof(SCROLLINFO) };
	ScrollInfo.fMask = SIF_ALL;
	GetScrollInfo ( SB_VERT, &ScrollInfo );

	int nNewPos = m_nScrollPos;
	switch ( nSBCode )
	{
	case SB_LINEUP:		nNewPos -= 24;	break;
	case SB_LINEDOWN:	nNewPos += 24;	break;
	case SB_PAGEUP:		nNewPos -= (int)ScrollInfo.nPage;	break;
	case SB_PAGEDOWN:	nNewPos += (int)ScrollInfo.nPage;	break;
	case SB_THUMBPOSITION:
	case SB_THUMBTRACK:	nNewPos = ScrollInfo.nTrackPos;	break;
	case SB_TOP:			nNewPos = 0;	break;
	case SB_BOTTOM:		nNewPos = m_nSheetHeight;	break;
	default:
		CDialog::OnVScroll ( nSBCode, nPos, pScrollBar );
		return;
	}

	m_nScrollPos = nNewPos;
	UpdateScrollLayout();
}

void CDlgLevelEdit::UpdatePage ( BOOL bMainPage )
{
	if ( m_bINIT )
	{
		m_pSheetTab->UpdatePage ();
        if (bMainPage)
        {
            static_cast<CComboBox*>(GetDlgItem(IDC_LEVEL_LAYOUT_GROUP))->SetCurSel(0);
            FillPageChoices();
            OpenSelectedPage();
        }
        else RefreshUfLayout();
	}
}

void CDlgLevelEdit::UpdateKeyBoardMouse()
{
	if ( !m_pSheetTab )
		return;

	m_pSheetTab->UpdateKeyBoardMouse();
}
