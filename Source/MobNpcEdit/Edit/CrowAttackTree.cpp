#include "stdafx.h"

#include "../MobNpcEdit.h"
#include "./SheetWithTab.h"
#include "../LogDialog.h"
#include "./CrowAttackTree.h"
#include "CrowSlotForm.h"

#include "../../RanLogic/GLStringTable.h"
#include "../../RanLogic/Crow/GLCrowDataMan.h"
#include "../../MfcExLib/ExLibs/EtcFunction.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNAMIC(CCrowAttackTree, CPropertyPage)
CCrowAttackTree::CCrowAttackTree( LOGFONT logfont )
: CPropertyPage( CCrowAttackTree::IDD )
, m_pCrowData( NULL )
, m_pSheetTab( NULL )
, m_sSelectPosition( SNATIVEID( false ) )
{
	m_bDlgInit = FALSE;

	m_pDummyCrowData = new SCROWDATA;
}

CCrowAttackTree::~CCrowAttackTree()
{
	SAFE_DELETE ( m_pDummyCrowData );
}

void CCrowAttackTree::DoDataExchange( CDataExchange* pDX )
{
	CPropertyPage::DoDataExchange( pDX );
	DDX_Control( pDX, IDC_CROWATTACK_TREE, m_ctrlItemTree );
    DDX_Control(pDX, IDC_CROW_SLOT_ATTACK_SELECT, m_attackSelect);
}


BEGIN_MESSAGE_MAP( CCrowAttackTree, CPropertyPage )
	ON_BN_CLICKED(IDC_BUTTON_CANCEL, OnBnClickedButtonCancel)
	ON_BN_CLICKED(IDC_BUTTON_OK, OnBnClickedButtonOk)
	ON_BN_CLICKED(IDC_BUTTON_PREV, OnBnClickedButtonPrev)
	ON_NOTIFY(NM_DBLCLK, IDC_CROWATTACK_TREE, OnNMDblclkTreeItem)
    ON_NOTIFY(TVN_SELCHANGED, IDC_CROWATTACK_TREE, OnTvnSelchangedSlot)
    ON_BN_CLICKED(IDC_CROW_SLOT_EDIT, OnBnClickedEditSlot)
    ON_CBN_SELCHANGE(IDC_CROW_SLOT_ATTACK_SELECT, OnCbnSelchangeAttack)
END_MESSAGE_MAP()

BOOL CCrowAttackTree::OnInitDialog()
{
	CPropertyPage::OnInitDialog();

	// 초기화;
	m_bDlgInit = TRUE;

	InitDefaultCtrls ();
	UpdateItems ();

	SetReadMode ( NULL );

	return TRUE;
}

void CCrowAttackTree::InitAllItem ()
{
	m_pCrowData = NULL;
}

BOOL CCrowAttackTree::SetCrowData ( SCROWDATA* pCrowData )
{
	if ( m_pCrowData )
	{
		return FALSE;
	}

	m_pCrowData = pCrowData;

	// 더미로 가져가기;
	m_pDummyCrowData->Assign( *m_pCrowData );

	if ( m_bDlgInit )
	{
		InitDefaultCtrls ();
		UpdateItems ();		
	}

	return TRUE;
}

void CCrowAttackTree::InitDefaultCtrls ()
{
	// UI Ctrl들의 초기화;
}

void CCrowAttackTree::UpdateItems ()
{
	if ( !m_bDlgInit )
	{
		return;
	}

	CleanAllItem();

	m_ctrlItemTree.SetItemData ( m_TreeRoot, (DWORD_PTR)SNATIVEID::ID_NULL );
    HTREEITEM firstSlot = NULL;
    HTREEITEM selectedSlot = NULL;

	// Basic Crow Attack Slot;
	HTREEITEM hBasic = NULL;
	hBasic = m_ctrlItemTree.InsertItem ( "Basic Skill Slot", m_TreeRoot );
	m_ctrlItemTree.SetItemData ( hBasic, (DWORD_PTR)SNATIVEID::ID_NULL );

	for ( unsigned int i=0; i<m_pDummyCrowData->m_vecCrowAttackPage.size(); ++i )
	{
		HTREEITEM hSub = NULL;
		SNATIVEID sPosition( 0, i );
		//CROWATTACK_VEC* pTempCrowAttack = &m_pCrowData->m_vecCrowAttackPage.at( i );
		hSub = m_ctrlItemTree.InsertItem ( sc::string::format( "Basic Slot %1% (%2% attacks)", i+1, m_pDummyCrowData->m_vecCrowAttackPage[i].size()).c_str(), hBasic );
		m_ctrlItemTree.SetItemData ( hSub, (DWORD_PTR)sPosition.dwID );
        if (!firstSlot) firstSlot = hSub;
        if (sPosition.dwID == m_sSelectPosition.dwID) selectedSlot = hSub;
	}

	// Event Crow Attack Slot;
	HTREEITEM hEvent = NULL;
	hEvent = m_ctrlItemTree.InsertItem ( "Event Skill Slot", m_TreeRoot );
	m_ctrlItemTree.SetItemData ( hEvent, (DWORD_PTR)SNATIVEID::ID_NULL );

	for ( unsigned int i=0; i<m_pDummyCrowData->m_vecCrowAttackEventPage.size(); ++i )
	{
		HTREEITEM hSub = NULL;
		SNATIVEID sPosition( 1, i );
		//CROWATTACK_VEC* pTempCrowAttack = &m_pCrowData->m_vecCrowAttackEventPage.at( i );
		hSub = m_ctrlItemTree.InsertItem ( sc::string::format( "Event Slot %1% (%2% attacks)", i+1, m_pDummyCrowData->m_vecCrowAttackEventPage[i].size()).c_str(), hEvent );
		m_ctrlItemTree.SetItemData ( hSub, (DWORD_PTR)sPosition.dwID );
        if (!firstSlot) firstSlot = hSub;
        if (sPosition.dwID == m_sSelectPosition.dwID) selectedSlot = hSub;
	}
    m_ctrlItemTree.Expand(m_TreeRoot, TVE_EXPAND);
    m_ctrlItemTree.Expand(hBasic, TVE_EXPAND);
    m_ctrlItemTree.Expand(hEvent, TVE_EXPAND);
    m_ctrlItemTree.SelectItem(selectedSlot ? selectedSlot : firstSlot);
    UpdateSlotSummary();
}

// Item들을 초기화한다;
void CCrowAttackTree::CleanAllItem ()
{
	if ( !m_bDlgInit )
	{
		return ;
	}

	m_ctrlItemTree.DeleteAllItems ();
	m_TreeRoot = m_ctrlItemTree.InsertItem ( "Root Node" );
}

void CCrowAttackTree::SetSelectItem ( const SNATIVEID& sSelectPosition )
{
	m_sSelectPosition = sSelectPosition;
}

const SNATIVEID& CCrowAttackTree::GetSelectItem ()
{
	return m_sSelectPosition;
}

// 읽기 전용 모드;
void CCrowAttackTree::SetReadMode( CMenu* pMenu )
{
#ifdef READTOOL_PARAM

	if ( pMenu ) 
	{
		pMenu->EnableMenuItem ( ID_MENUITEM_ADD, MF_BYCOMMAND | MF_DISABLED | MF_GRAYED );
		pMenu->EnableMenuItem ( ID_MENUITEM_DEL, MF_BYCOMMAND | MF_DISABLED | MF_GRAYED );
		pMenu->EnableMenuItem ( ID_MENUITEM_COPY, MF_BYCOMMAND | MF_DISABLED | MF_GRAYED );
		pMenu->EnableMenuItem ( ID_MENUITEM_PASTE_NEW, MF_BYCOMMAND | MF_DISABLED | MF_GRAYED );
		pMenu->EnableMenuItem ( ID_MENUITEM_PASTE_VALUE, MF_BYCOMMAND | MF_DISABLED | MF_GRAYED );
	}
	else 
	{
		SetWin_ShowWindow( this, IDC_BTN_CSV_LOAD, FALSE );
		SetWin_ShowWindow( this, IDC_BUTTON_UPDATE_SYNC, FALSE );
		SetWin_ShowWindow( this, IDC_BUTTON_RELOAD_STRTBL, FALSE );
		SetWin_ShowWindow( this, IDC_BUTTON_STRTBL_SYNC, FALSE );
	}

#endif
}

void CCrowAttackTree::OnBnClickedButtonCancel()
{
	m_pSheetTab->ActiveCrowDataPage ( m_CallPage, m_pCrowData );

	m_pCrowData = NULL;
}

void CCrowAttackTree::OnBnClickedButtonOk()
{
	GLCrowDataMan::GetInstance().InsertCrowData ( m_pDummyCrowData->sNativeID, m_pDummyCrowData );

	m_pSheetTab->ActiveCrowDataPage ( m_CallPage, m_pCrowData );

	m_pCrowData = NULL;
}

void CCrowAttackTree::OnBnClickedButtonPrev()
{
	GLCrowDataMan::GetInstance().InsertCrowData ( m_pDummyCrowData->sNativeID, m_pDummyCrowData );

	m_pSheetTab->ActiveCrowDataPage ( m_CallPage, m_pCrowData );

	m_pCrowData = NULL;
}

// Tree Item 더블클릭;
void CCrowAttackTree::OnNMDblclkTreeItem ( NMHDR *pNMHDR, LRESULT *pResult )
{
	*pResult = 0;
    OnBnClickedEditSlot();
}

void CCrowAttackTree::OnTvnSelchangedSlot(NMHDR* pNMHDR, LRESULT* pResult)
{
    *pResult = 0;
    if (m_bDlgInit) UpdateSlotSummary();
}

void CCrowAttackTree::UpdateSlotSummary()
{
    if (!m_bDlgInit || !m_attackSelect.GetSafeHwnd()) return;
    m_attackSelect.ResetContent();
    m_attackSelect.EnableWindow(FALSE);
    UpdateAttackFields();
    GetDlgItem(IDC_CROW_SLOT_EDIT)->EnableWindow(FALSE);
    CString title;
    const TCHAR* crowName = GLStringTable::GetInstance().GetString(
        m_pDummyCrowData->m_szName, GLStringTable::CROW);
    if (!crowName || !*crowName) crowName = m_pDummyCrowData->m_szName;
    title.Format("Crow %u / %u   -   %s", m_pDummyCrowData->sNativeID.wMainID,
        m_pDummyCrowData->sNativeID.wSubID,
        crowName);
    SetDlgItemText(IDC_CROW_SLOT_TITLE, title);
    CString counts;
    counts.Format("Basic slots: %u    Event slots: %u",
        static_cast<unsigned>(m_pDummyCrowData->m_vecCrowAttackPage.size()),
        static_cast<unsigned>(m_pDummyCrowData->m_vecCrowAttackEventPage.size()));
    SetDlgItemText(IDC_CROW_SLOT_COUNTS, counts);
    SetDlgItemText(IDC_CROW_SLOT_SUMMARY, "Select a Basic or Event slot on the left.");
    HTREEITEM item = m_ctrlItemTree.GetSelectedItem();
    if (!item) return;
    DWORD id = static_cast<DWORD>(m_ctrlItemTree.GetItemData(item));
    if (id == SNATIVEID::ID_NULL) return;
    SNATIVEID slot; slot.dwID = id;
    const CROWATTACK_VEC* selected = GetSelectedAttacks();
    if (!selected) return;
    SetSelectItem(slot);
    const CROWATTACK_VEC& attacks = *selected;
    CString summary;
    summary.Format("%s Slot %u   -   %u attacks. Choose an attack set to view its fields.",
        slot.Mid() == 0 ? "Basic" : "Event", slot.Sid() + 1,
        static_cast<unsigned>(attacks.size()));
    SetDlgItemText(IDC_CROW_SLOT_SUMMARY, summary);
    GetDlgItem(IDC_CROW_SLOT_EDIT)->EnableWindow(m_pCrowData != NULL);
    for (size_t i = 0; i < attacks.size(); ++i)
    {
        CString label; label.Format("Attack %u", static_cast<unsigned>(i + 1));
        m_attackSelect.AddString(label);
    }
    m_attackSelect.EnableWindow(!attacks.empty());
    m_attackSelect.SetCurSel(attacks.empty() ? -1 : 0);
    UpdateAttackFields();
}

const CROWATTACK_VEC* CCrowAttackTree::GetSelectedAttacks()
{
    HTREEITEM item = m_ctrlItemTree.GetSelectedItem();
    if (!item || !m_pDummyCrowData) return NULL;
    SNATIVEID slot; slot.dwID = static_cast<DWORD>(m_ctrlItemTree.GetItemData(item));
    if (slot.dwID == SNATIVEID::ID_NULL) return NULL;
    return CrowSlotForm::SelectSlot(m_pDummyCrowData->m_vecCrowAttackPage,
        m_pDummyCrowData->m_vecCrowAttackEventPage, slot.Mid(), slot.Sid());
}

void CCrowAttackTree::OnCbnSelchangeAttack()
{
    UpdateAttackFields();
}

void CCrowAttackTree::UpdateAttackFields()
{
    // This overview never writes data or loads model/animation files.
    const int fields[] = { IDC_CROW_SLOT_ATTACKS, IDC_EDIT_RANGE, IDC_EDIT_DAMAGE_MIN,
        IDC_EDIT_DAMAGE_MAX, IDC_EDIT_DELAY, IDC_EDIT_DEC_SP, IDC_COMBO_ATTACK_RANGE_TYPE,
        IDC_EDIT_SKILL_MID, IDC_EDIT_SKILL_SID, IDC_CROW_SLOT_SKILL_LEVEL,
        IDC_CROW_SLOT_SKILL_TARGET, IDC_EDIT_BLOW, IDC_EDIT_BLOW_RATE, IDC_EDIT_BLOW_LIFE,
        IDC_EDIT_BLOW_VALUE1, IDC_EDIT_BLOW_VALUE2, IDC_EDIT_SELFBODYEFFECT,
        IDC_EDIT_TARGETBODYEFFECT, IDC_EDIT_TARGETEFFECT, IDC_COMBO_ANI_ATTACKTYPE,
        IDC_COMBO_MAINTYPE, IDC_COMBO_SUBTYPE };
    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
        SetDlgItemText(fields[i], "");
    const CROWATTACK_VEC* attacks = GetSelectedAttacks();
    if (!attacks) return;
    const SCROWATTACK* attack = CrowSlotForm::SelectAttack(*attacks, m_attackSelect.GetCurSel());
    if (!attack) return;
    SetDlgItemText(IDC_CROW_SLOT_ATTACKS, attack->bUsed ? "Yes" : "No");
    SetWin_Num_int(this, IDC_EDIT_RANGE, attack->wRange);
    SetWin_Num_int(this, IDC_EDIT_DAMAGE_MIN, attack->sDamage.wLow);
    SetWin_Num_int(this, IDC_EDIT_DAMAGE_MAX, attack->sDamage.wHigh);
    SetWin_Num_float(this, IDC_EDIT_DELAY, attack->fDelay);
    SetWin_Num_int(this, IDC_EDIT_DEC_SP, attack->wUse_SP);
    SetWin_Num_int(this, IDC_COMBO_ATTACK_RANGE_TYPE, attack->emAttRgType);
    if (attack->skill_id.dwID == SNATIVEID::ID_NULL)
    {
        SetDlgItemText(IDC_EDIT_SKILL_MID, "-");
        SetDlgItemText(IDC_EDIT_SKILL_SID, "-");
        SetDlgItemText(IDC_CROW_SLOT_SKILL_LEVEL, "-");
        SetDlgItemText(IDC_CROW_SLOT_SKILL_TARGET, "-");
    }
    else
    {
        SetWin_Num_int(this, IDC_EDIT_SKILL_MID, attack->skill_id.wMainID);
        SetWin_Num_int(this, IDC_EDIT_SKILL_SID, attack->skill_id.wSubID);
        SetWin_Num_int(this, IDC_CROW_SLOT_SKILL_LEVEL, attack->skill_lev);
        SetWin_Num_int(this, IDC_CROW_SLOT_SKILL_TARGET, attack->skill_tar);
    }
    SetWin_Num_int(this, IDC_EDIT_BLOW, attack->emBLOW_TYPE);
    SetWin_Num_float(this, IDC_EDIT_BLOW_RATE, attack->fBLOW_RATE);
    SetWin_Num_float(this, IDC_EDIT_BLOW_LIFE, attack->fBLOW_LIFE);
    SetWin_Num_float(this, IDC_EDIT_BLOW_VALUE1, attack->fBLOW_VAR1);
    SetWin_Num_float(this, IDC_EDIT_BLOW_VALUE2, attack->fBLOW_VAR2);
    SetDlgItemText(IDC_EDIT_SELFBODYEFFECT, attack->strSelfBodyEffect.c_str());
    SetDlgItemText(IDC_EDIT_TARGETBODYEFFECT, attack->strTargBodyEffect.c_str());
    SetDlgItemText(IDC_EDIT_TARGETEFFECT, attack->strTargetEffect.c_str());
    SetDlgItemText(IDC_COMBO_ANI_ATTACKTYPE, attack->strAniFile.c_str());
    SetWin_Num_int(this, IDC_COMBO_MAINTYPE, attack->sAniAttack.m_MainType);
    SetWin_Num_int(this, IDC_COMBO_SUBTYPE, attack->sAniAttack.m_SubType);
}

void CCrowAttackTree::OnBnClickedEditSlot()
{
    if (!m_pCrowData) return;

	HTREEITEM hItem = m_ctrlItemTree.GetSelectedItem ();

	//CROWATTACK_VEC* pItemNode = NULL;
	if ( hItem )
	{
		//pItemNode = (CROWATTACK_VEC*)m_ctrlItemTree.GetItemData( hItem );
		DWORD dwID = (DWORD)m_ctrlItemTree.GetItemData( hItem );
		if ( SNATIVEID::ID_NULL != dwID ) 
		{
            SNATIVEID slot; slot.dwID = dwID;
            if (slot.Mid() > 1) return;
            const std::vector<CROWATTACK_VEC>& pages = slot.Mid() == 0
                ? m_pDummyCrowData->m_vecCrowAttackPage : m_pDummyCrowData->m_vecCrowAttackEventPage;
            if (slot.Sid() >= pages.size()) return;
			SetSelectItem ( dwID );
			m_pSheetTab->ActiveCrowAttackPage ( m_CallPage, m_pCrowData, dwID );

			m_pCrowData = NULL;
		}
	}
}
