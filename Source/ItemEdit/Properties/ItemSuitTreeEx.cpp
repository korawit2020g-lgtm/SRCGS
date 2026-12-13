#include "stdafx.h"
#include <vector>
#include "../ItemEdit.h"
#include "SheetWithTab.h"
#include "ItemSuitTree.h"
#include "ItemGenSearch.h"
#include "../RanLogic/GLStringTable.h"
#include "../RanLogic/GLogicDataMan.h"
 #include "../../EngineLib/GUInterface/GameTextLoader.h"
 #include "../../Enginelib/GUInterface/GameTextControl.h"
 #include "../../RanLogic/GLUseFeatures.h"
 #include "../../RanLogic/RANPARAM.h"

// ----------------------------------------------------------------------------
#include "../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

BOOL CItemSuitTree::UpdateItem(SITEM* pItem, HTREEITEM hMainItem)
{
	CString strItem;
	strItem = GetFormatName ( pItem );
	
	if ( !hMainItem )
	{
		hMainItem = m_ctrlItemTree.InsertItem ( strItem, m_TreeRoot );
		m_ctrlItemTree.SetItemData ( hMainItem, (DWORD_PTR)pItem );
	}
	else
	{
		HTREEITEM hSubItem = m_ctrlItemTree.InsertItem ( strItem, hMainItem );
		m_ctrlItemTree.SetItemData ( hSubItem, (DWORD_PTR)pItem );
	}

	return TRUE;
}

BOOL CItemSuitTree::DelItem ()
{
	if ( GetSelectItem() )
	{
		WORD WID = GetSelectItem()->m_sItem.sBasicOp.sNativeID.wMainID;
		WORD SID = GetSelectItem()->m_sItem.sBasicOp.sNativeID.wSubID;

		if ( SID == 0 )	// 루트를 삭제하는 것이면...
		{
			for ( int i = 0; i < GLItemMan::MAX_SID; i++ )
			{
 				if ( GLUseFeatures::GetInstance().IsUsingDataIntegrate() )
 				{
 					CString strId;
 					strId.Format( "IN_%03d_%03d", WID, SID );
 					CGameTextMan::GetInstance().DeleteString( strId.GetBuffer(), CGameTextMan::EM_ITEM_TEXT );
 					strId.Format( "ID_%03d_%03d", WID, SID );
 					CGameTextMan::GetInstance().DeleteString( strId.GetBuffer(), CGameTextMan::EM_ITEM_TEXT );
 				}
 				else
 				{
					GLStringTable::GetInstance().DeleteString( WID, i, GLStringTable::ITEM );
				}
				GLStringTable::GetInstance().DeleteString( WID, i, GLStringTable::ITEM );
				GLItemMan::GetInstance().DeleteItem ( WID, i );
			}
		}
		else
		{
 			if ( GLUseFeatures::GetInstance().IsUsingDataIntegrate() )
 			{
 				CString strId;
 				strId.Format( "IN_%03d_%03d", WID, SID );
 				CGameTextMan::GetInstance().DeleteString( strId.GetBuffer(), CGameTextMan::EM_ITEM_TEXT );
 				strId.Format( "ID_%03d_%03d", WID, SID );
 				CGameTextMan::GetInstance().DeleteString( strId.GetBuffer(), CGameTextMan::EM_ITEM_TEXT );
 			}
 			else
 			{
				GLStringTable::GetInstance().DeleteString( GetSelectItem()->m_sItem.sBasicOp.strName,
					GetSelectItem()->m_sItem.sBasicOp.strComment, GLStringTable::ITEM );
			}
			GLItemMan::GetInstance().DeleteItem ( GetSelectItem()->m_sItem.sBasicOp.sNativeID );
		}		
		
		m_ctrlItemTree.DeleteItem ( m_ctrlItemTree.GetSelectedItem () );

		return TRUE;	
	}

	return FALSE;
}

void CItemSuitTree::UpdateName ()
{
	HTREEITEM hItem = m_ctrlItemTree.GetSelectedItem ();
	GASSERT ( hItem );
	PITEMNODE pItemNode = (PITEMNODE)m_ctrlItemTree.GetItemData ( hItem );
	GASSERT ( pItemNode );

	m_ctrlItemTree.SetItemText ( hItem, GetFormatName ( &pItemNode->m_sItem ) );
}

const char* CItemSuitTree::GetFormatName(SITEM* pItem)
{
	GASSERT ( pItem );

	//** !!Add New Sex!!     
	static	CString strItem;

	const EMITEMLEVEL emItemLevel = pItem->GetItemLevel();
	std::string strItemLevel = sc::string::format(
		"%1%",
		ID2GAMEWORD( "ITEM_INFO_LEVEL", static_cast< int >( emItemLevel ) + 1 ) );

	if ( pItem->sBasicOp.dwReqCharClass==GLCC_NONE)
	{
		strItem.Format ( "[%04d/%02d]  %s - %s  [{%s}]",
			pItem->sBasicOp.sNativeID.wMainID,
			pItem->sBasicOp.sNativeID.wSubID,
			strItemLevel.c_str(),
			pItem->GetName(),
			"Unusable" );
	}
	else if ( pItem->sBasicOp.dwReqCharClass==GLCC_ALL_ACTOR)
	{
		strItem.Format ( "[%04d/%02d]  %s - %s  [{%s}]",
			pItem->sBasicOp.sNativeID.wMainID,
			pItem->sBasicOp.sNativeID.wSubID,
			strItemLevel.c_str(),
			pItem->GetName(),
			"Common" );
	}
	else
	{
		strItem.Format ( "[%04d/%02d]  %s - %s  [",
			pItem->sBasicOp.sNativeID.wMainID,
			pItem->sBasicOp.sNativeID.wSubID,
			strItemLevel.c_str(),
			pItem->GetName() );

		if ( pItem->sBasicOp.dwReqCharClass&GLCC_FIGHTER_M )		strItem += "FighterM|";
		if ( pItem->sBasicOp.dwReqCharClass&GLCC_FIGHTER_W )		strItem += "FighterW|";
		if ( pItem->sBasicOp.dwReqCharClass&GLCC_ARMS_M )			strItem += "ArmsM|";
		if ( pItem->sBasicOp.dwReqCharClass&GLCC_ARMS_W )			strItem += "ArmsW|";
		if ( pItem->sBasicOp.dwReqCharClass&GLCC_ARCHER_M )		strItem += "ArcherM|";
		if ( pItem->sBasicOp.dwReqCharClass&GLCC_ARCHER_W )		strItem += "ArcherW|";
		if ( pItem->sBasicOp.dwReqCharClass&GLCC_SPIRIT_M )			strItem += "SpiritM|";
		if ( pItem->sBasicOp.dwReqCharClass&GLCC_SPIRIT_W )			strItem += "SpiritW|";
		if ( pItem->sBasicOp.dwReqCharClass&GLCC_EXTREME_M )		strItem += "ExtremeM|";
		if ( pItem->sBasicOp.dwReqCharClass&GLCC_EXTREME_W )		strItem += "ExtremeW|";
		if ( pItem->sBasicOp.dwReqCharClass&GLCC_SCIENTIST_M )	strItem += "ScientistM|";
		if ( pItem->sBasicOp.dwReqCharClass&GLCC_SCIENTIST_W )	strItem += "ScientistW|";
        if ( pItem->sBasicOp.dwReqCharClass&GLCC_ASSASSIN_M )		strItem += "AssassinM|";
        if ( pItem->sBasicOp.dwReqCharClass&GLCC_ASSASSIN_W )	strItem += "AssassinW|";
        if ( pItem->sBasicOp.dwReqCharClass&GLCC_TRICKER_M )    	strItem += "TrickerM|";
        if ( pItem->sBasicOp.dwReqCharClass&GLCC_TRICKER_W )	    strItem += "TrickerW";
		if ( pItem->sBasicOp.dwReqCharClass&GLCC_ACTOR_M )    	strItem += "ActorM|";
		if ( pItem->sBasicOp.dwReqCharClass&GLCC_ACTOR_W )	    strItem += "ActorW";

		strItem += "]";
	}

	CString strNewName;
	strNewName.Format( "IN_%03d_%03d", pItem->sBasicOp.sNativeID.wMainID, pItem->sBasicOp.sNativeID.wSubID );
	pItem->sBasicOp.strName = strNewName;
	strNewName.Format( "ID_%03d_%03d", pItem->sBasicOp.sNativeID.wMainID, pItem->sBasicOp.sNativeID.wSubID );
	pItem->sBasicOp.strComment = strNewName;

	return strItem.GetString ();
}

BOOL	CItemSuitTree::AddItem ()
{
	HTREEITEM hMainItem = m_ctrlItemTree.GetSelectedItem ();
	if ( hMainItem && GetSelectItem () )	//	서브로 추가시
	{		
		return AddItemMain( hMainItem );
	}
	else	//	메인으로 추가시
	{
		return AddItemSub ();
	}
	
	return FALSE;
}

BOOL CItemSuitTree::AddItemMain( HTREEITEM hMainItem )
{
	WORD MID = GetSelectItem()->m_sItem.sBasicOp.sNativeID.wMainID;
	WORD SID = GLItemMan::GetInstance().FindFreeSID ( MID );
	if ( SID == ITEMID_NOTFOUND )
	{
		return FALSE;
	}

	CItemNode sItemNode;
	sItemNode = *m_pDummyItemNode;
	sItemNode.m_sItem.sBasicOp.sNativeID.wMainID = MID;
	sItemNode.m_sItem.sBasicOp.sNativeID.wSubID = SID;

	char szNewName[ITEM_SZNAME];
	sprintf ( szNewName, "IN_%03d_%03d", MID, SID );
	sItemNode.m_sItem.sBasicOp.strName = szNewName;
	sprintf ( szNewName, "ID_%03d_%03d", MID, SID );
	sItemNode.m_sItem.sBasicOp.strComment = szNewName;
	GLItemMan::GetInstance().InsertItem ( MID, SID, &sItemNode );
	SITEM *pITEM = GLogicData::GetInstance().GetItem ( MID, SID );

    HTREEITEM hParentItem = m_ctrlItemTree.GetParentItem ( hMainItem );
	if ( hParentItem != m_TreeRoot )
	{
		UpdateItem ( pITEM, hParentItem );
	}
	else
	{
		UpdateItem ( pITEM, hMainItem );
	}	
	GLStringTable::GetInstance().InsertString(sItemNode.m_sItem.sBasicOp.strName, sItemNode.m_sItem.sBasicOp.strName, GLStringTable::ITEM);
	GLStringTable::GetInstance().InsertString(sItemNode.m_sItem.sBasicOp.strComment, sItemNode.m_sItem.sBasicOp.strComment, GLStringTable::ITEM);

	return TRUE;
}

BOOL CItemSuitTree::AddItemSub ()
{
	WORD MID = GLItemMan::GetInstance().FindFreeMID ();
	if ( MID == ITEMID_NOTFOUND )
	{
		return FALSE;
	}
	WORD SID = GLItemMan::GetInstance().FindFreeSID ( MID );
	if ( SID == ITEMID_NOTFOUND )
	{
		return FALSE;
	}
	
	CItemNode sItemNode;
	sItemNode = *m_pDummyItemNode;
	sItemNode.m_sItem.sBasicOp.sNativeID.wMainID = MID;
	sItemNode.m_sItem.sBasicOp.sNativeID.wSubID = SID;
	
	char szNewName[ITEM_SZNAME];
	sprintf ( szNewName, "IN_%03d_%03d", MID, SID );
	sItemNode.m_sItem.sBasicOp.strName = szNewName;
	sprintf ( szNewName, "ID_%03d_%03d", MID, SID );
	sItemNode.m_sItem.sBasicOp.strComment = szNewName;
	GLItemMan::GetInstance().InsertItem ( MID, SID, &sItemNode );
	SITEM *pITEM = GLogicData::GetInstance().GetItem ( MID, SID );

	UpdateItem ( pITEM, NULL );
	GLStringTable::GetInstance().InsertString(sItemNode.m_sItem.sBasicOp.strName, sItemNode.m_sItem.sBasicOp.strName, GLStringTable::ITEM);
	GLStringTable::GetInstance().InsertString(sItemNode.m_sItem.sBasicOp.strComment, sItemNode.m_sItem.sBasicOp.strComment, GLStringTable::ITEM);
	return TRUE;
}

void CItemSuitTree::ForceSelectOnRightClick ( POINT pt )
{		
	m_ctrlItemTree.ScreenToClient( &pt );

	UINT uFlag = 0;
	PITEMNODE pItemNode = NULL;
	HTREEITEM hItem = m_ctrlItemTree.HitTest ( CPoint(pt), &uFlag );


    SetSelectItem ( NULL );	
	if ( hItem )
	{
		m_ctrlItemTree.SelectItem ( hItem );
		if ( uFlag & TVHT_ONITEMLABEL )
		{			
			SetSelectItem ( (PITEMNODE)m_ctrlItemTree.GetItemData ( hItem ) );
		}
	}
}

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
	unsigned long genTypeId = 0;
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
	else if (dwType == 5)
	{
		if (!ItemSearch::ParseGenTypeId(szItemName, genTypeId)) return;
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

			case 5:
				matched = ItemSearch::MatchesGenTypeId(pItem->sGenerateOp.dwSpecID, genTypeId);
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
			if (dwType == 5)
				sprintf_s(result.szItemValue, MAX_PATH, "Gen Type ID: %lu", pItem->sGenerateOp.dwSpecID);
			m_vecSearchItemList.push_back(result);
		}
	}
}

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
