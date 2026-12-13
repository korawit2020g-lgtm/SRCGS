// MapsListPage.cpp : 구현 파일입니다.
//
#include "stdafx.h"
#include "../../SigmaCore/String/StringUtils.h"
#include "../../SigmaCore/File/StringFile.h"
#include "../../SigmaCore/File/SerialFile.h"

#include "../../EngineLib/G-Logic/GLogic.h"

#include "../../RanLogic/GLogicDataMan.h"
#include "../../RanLogic/Land/GLMapList.h"

#include "../../MfcExLib/ExLibs/EtcFunction.h"

#include "../SpecialTool.h"
#include "../SheetWithTab.h"
#include "./MapsListPage.h"
#include "./MapsListData.h"
#include "../../RanLogic/RANPARAM.h"
#include "../../RanLogic/GLUseFeatures.h"

namespace
{
	CString MakeMapListFileName( const CString& requestedName, const char* extension )
	{
		CString fileName = requestedName;
		int slash = max( fileName.ReverseFind('\\'), fileName.ReverseFind('/') );
		if ( slash >= 0 ) fileName = fileName.Mid( slash + 1 );

		int dot = fileName.ReverseFind('.');
		if ( dot >= 0 ) fileName = fileName.Left( dot );

		fileName += extension;
		return fileName;
	}

	CString MakeLogicPath( const CString& fileName )
	{
		CString path = GLOGIC::GetPath();
		if ( !path.IsEmpty() && path.Right(1) != "\\" && path.Right(1) != "/" )
			path += "\\";
		return path + fileName;
	}

	bool FilesAreIdentical( const CString& leftPath, const CString& rightPath )
	{
		HANDLE leftFile = CreateFile( leftPath, GENERIC_READ,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL );
		if ( leftFile == INVALID_HANDLE_VALUE ) return false;

		HANDLE rightFile = CreateFile( rightPath, GENERIC_READ,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL );
		if ( rightFile == INVALID_HANDLE_VALUE )
		{
			CloseHandle( leftFile );
			return false;
		}

		LARGE_INTEGER leftSize = { 0 };
		LARGE_INTEGER rightSize = { 0 };
		bool identical = GetFileSizeEx( leftFile, &leftSize ) != FALSE &&
			GetFileSizeEx( rightFile, &rightSize ) != FALSE &&
			leftSize.QuadPart == rightSize.QuadPart;

		BYTE leftBuffer[64 * 1024];
		BYTE rightBuffer[64 * 1024];
		while ( identical )
		{
			DWORD leftRead = 0;
			DWORD rightRead = 0;
			if ( !ReadFile( leftFile, leftBuffer, sizeof(leftBuffer), &leftRead, NULL ) ||
				 !ReadFile( rightFile, rightBuffer, sizeof(rightBuffer), &rightRead, NULL ) )
			{
				identical = false;
				break;
			}

			if ( leftRead != rightRead || memcmp( leftBuffer, rightBuffer, leftRead ) != 0 )
			{
				identical = false;
				break;
			}

			if ( leftRead == 0 ) break;
		}

		CloseHandle( rightFile );
		CloseHandle( leftFile );
		return identical;
	}

	bool SaveMapListPair( CWnd* owner, GLMapList& mapList, const CString& requestedName )
	{
		const CString luaName = MakeMapListFileName( requestedName, ".lua" );
		const CString lucName = MakeMapListFileName( requestedName, ".luc" );
		const CString luaPath = MakeLogicPath( luaName );
		const CString lucPath = MakeLogicPath( lucName );

		if ( !mapList.SaveLua( luaName.GetString() ) )
		{
			owner->MessageBox( "Failure to save mapslist.lua", "Save Maps List", MB_OK | MB_ICONERROR );
			return false;
		}

		if ( !CopyFile( luaPath, lucPath, FALSE ) )
		{
			CString message;
			message.Format( "mapslist.lua was saved, but mapslist.luc could not be updated.\r\nError: %lu\r\n\r\n%s",
				GetLastError(), lucPath.GetString() );
			owner->MessageBox( message, "Save Maps List", MB_OK | MB_ICONERROR );
			return false;
		}

		if ( !FilesAreIdentical( luaPath, lucPath ) )
		{
			CString message;
			message.Format( "Save verification failed. The LUA and LUC files are not identical.\r\n\r\n%s\r\n%s",
				luaPath.GetString(), lucPath.GetString() );
			owner->MessageBox( message, "Save Maps List", MB_OK | MB_ICONERROR );
			return false;
		}


		return true;
	}
}

// CMapsListPage 대화 상자입니다.
IMPLEMENT_DYNAMIC(CMapsListPage, CPropertyPage)
CMapsListPage::CMapsListPage( LOGFONT logfont )
	: CPropertyPage(CMapsListPage::IDD)
	, m_sFindID( NATIVEID_NULL() )
	, m_bEdit(false)
	, m_nResultSortColumn( 0 )
	, m_bResultSortDirect( false )
	, m_bUpdate( false )
{
	m_pFont = new CFont();
	m_pFont->CreateFontIndirect(&logfont);
}

CMapsListPage::~CMapsListPage()
{
	SAFE_DELETE ( m_pFont );
}

void CMapsListPage::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LIST_MAPSLIST, m_ListMapsList);
}


BEGIN_MESSAGE_MAP(CMapsListPage, CPropertyPage)
	ON_BN_CLICKED(IDC_BUTTON_DEL, OnBnClickedButtonDel)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_MAPSLIST, OnNMDblclkListMapslist)
	ON_BN_CLICKED(IDC_BUTTON_EDIT, OnBnClickedButtonEdit)
	ON_BN_CLICKED(IDC_BUTTON_ADD, OnBnClickedButtonAdd)
	ON_BN_CLICKED(IDC_BUTTON_FIND_ID, OnBnClickedButtonFindId)
	ON_BN_CLICKED(IDC_BUTTON_FIND_MAPNAME, OnBnClickedButtonFindMapname)
	ON_NOTIFY(HDN_ITEMCLICK, 0, OnHdnItemclickListMapslist)
    ON_BN_CLICKED(IDC_BUTTON_CONVERT_TO_LUA, &CMapsListPage::OnBnClickedButtonConvertToLua)
END_MESSAGE_MAP()

BOOL CMapsListPage::OnInitDialog()
{
	CPropertyPage::OnInitDialog();

	// TODO:  여기에 추가 초기화 작업을 추가합니다.
	m_pSheetTab->ChangeDialogFont( this, m_pFont, CDF_TOPLEFT );

	RECT rectCtrl;
	LONG lnWidth;
	LV_COLUMN lvColumn;

	m_ListMapsList.SetExtendedStyle ( m_ListMapsList.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES );
	m_ListMapsList.GetClientRect ( &rectCtrl );
	lnWidth = rectCtrl.right - rectCtrl.left;

	const int nColumnCount = 35;	
	char* szColumnName1[nColumnCount] =
	{ 
		"Mid,Sid", "Map Name", "Map Key", "Used", "FileName", "FieldServer",
		"Bgm", "LoadingImg", "RateExpDrop", "RateItemDrop", "Piece",
		"CommissionFree", "PKEnable", "FreePK", "ItemDrop", "FriendCard", 
		"Resurrection Forbid", "PatActivity", "ExpDrop", "VehicleActivity", "ClubBattleZone", 
		"InstantMap", "QBoxDrop", "LunchBox Forbid", "CPRest", "PKMap", 
		"UIMapSelect", "UIMapInfo", "PartyMap", "ExpeditionMap", "PrivateMarketOpenalbe", 
		"Sparring", "Cull By Object Map", "Rebirth Block", "EnableSwitchMob"
	};

	int nColumnWidthPercent1[nColumnCount] =
	{
		7, 20, 10, 4, 16, 4,
		8, 8, 3, 3, 3, 
		3, 3, 3, 3, 3, 
		3, 3, 3, 3, 3, 
		3, 3, 3, 3, 3, 
		3, 3, 3, 3, 3,
		3, 3, 3, 3 };

	for ( int i = 0; i < nColumnCount; i++ )
	{		
		lvColumn.mask = LVCF_FMT | LVCF_SUBITEM | LVCF_TEXT | LVCF_WIDTH ;
		lvColumn.fmt = LVCFMT_CENTER;
		lvColumn.pszText = szColumnName1[i];
		lvColumn.iSubItem = i;
		lvColumn.cx = ( lnWidth*nColumnWidthPercent1[i] ) / 100;
		m_ListMapsList.InsertColumn (i, &lvColumn );
	}

	return TRUE;  // return TRUE unless you set the focus to a control
	// 예외: OCX 속성 페이지는 FALSE를 반환해야 합니다.
}

void CMapsListPage::Init()
{
	m_sMapsList.CleanUpMapList();
	LoadMapNames();
    m_sMapsList.LoadMapList(TRUE); // "mapslist.mst"
	UpdateItems();

	m_bEdit = false;
}

void CMapsListPage::UpdateItems ()
{
	if (m_mapNames.path.empty()) LoadMapNames();
	m_ListMapsList.DeleteAllItems();

	GLMapList::FIELDMAP_ITER iter = m_sMapsList.GetMapList().begin();
	GLMapList::FIELDMAP_ITER iter_end = m_sMapsList.GetMapList().end();

	CString strTemp;
	for ( ; iter != iter_end; ++iter )
	{		
		INT nCount = 0;
		const SMAPNODE* pMapNode = &(*iter).second;
		if ( !pMapNode ) continue;

		strTemp.Format( "%03d/%03d", pMapNode->m_NativeID.wMainID, pMapNode->m_NativeID.wSubID );
		int nIndex = m_ListMapsList.InsertItem( nCount++, strTemp );
		if ( nIndex == -1 )
			continue;

        m_ListMapsList.SetItemData( nIndex, pMapNode->m_NativeID.dwID );

        const std::string mapName = m_mapNames.Get(pMapNode->m_MapID);
        const int length = MultiByteToWideChar(CP_UTF8, 0, mapName.c_str(), -1, NULL, 0);
        std::vector<wchar_t> wideName(length > 0 ? length : 1, 0);
        if (length > 0) MultiByteToWideChar(CP_UTF8, 0, mapName.c_str(), -1, &wideName[0], length);
        LVITEMW item = {0};
        item.iSubItem = nCount++;
        item.pszText = &wideName[0];
        ::SendMessageW(m_ListMapsList.GetSafeHwnd(), LVM_SETITEMTEXTW, nIndex, (LPARAM)&item);
        m_ListMapsList.SetItemText( nIndex, nCount++, pMapNode->m_MapID.c_str() );
		
		strTemp.Format( "%d", ( INT ) pMapNode->m_bUse );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		m_ListMapsList.SetItemText( nIndex, nCount++, pMapNode->m_LevelFile.c_str() );

		strTemp.Format( "%d", pMapNode->m_FieldServerID );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		m_ListMapsList.SetItemText( nIndex, nCount++, pMapNode->m_BgmName.c_str() );

		m_ListMapsList.SetItemText( nIndex, nCount++, pMapNode->m_LoadingImageName.c_str() );

		strTemp.Format( "%f", pMapNode->m_fRateExpDrop );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%f", pMapNode->m_fRateItemDrop );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bPeaceZone );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) !pMapNode->m_bCommission );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bPKZone );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bFreePK );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bItemDrop );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bFriendMove );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bRestart );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bPetActivity );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bDecExp );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bVehicleActivity );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bClubBattleZone );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_emInstanceType );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bQBoxDrop );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bLunchBoxForbid );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bCPReset );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bPKMap );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bUIMapSelect );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bUIMapInfo );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bPartyMap );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

        strTemp.Format( "%d", ( INT ) pMapNode->m_bExpeditionMap );
        m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bPrivateMarketOpenable );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

        strTemp.Format( "%d", ( INT ) pMapNode->m_bSparring );
        m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bCullByObjectMap );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", (INT) pMapNode->m_bRebirthBlock  );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", (INT) pMapNode->m_bDropBlockItem );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", (INT) pMapNode->m_bDisableSwitchMob );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bChangeSchool );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bMacro );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bPrison );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );

		strTemp.Format( "%d", ( INT ) pMapNode->m_bChangeCharSlot );
		m_ListMapsList.SetItemText( nIndex, nCount++, strTemp );
	}
	m_bUpdate = true;
	LRESULT Result = 0;
	OnHdnItemclickListMapslist( &m_sNMHDR, &Result );
	m_bUpdate = false;
}

bool CMapsListPage::NewFile()
{
	m_sMapsList.CleanUpMapList();
	LoadMapNames();
	UpdateItems();

	return true;
}

bool CMapsListPage::LoadFile()
{
	CString szFilter = "Maps List Setting File (*.lua;*.mst)|*.lua;*.mst|";

	HRESULT hr;
	hr = m_sMapsList.LoadMapList ( TRUE );

	if ( FAILED ( hr ) )
	{
		MessageBox ( "Failure to Load File" );
		return false;
	}

	UpdateItems();
	LoadMapNames();
	UpdateItems();
	m_bEdit = false;
	MessageBox("Mapslist Load Complit");
	return true;
}

bool CMapsListPage::LoadFileOld()
{
	MessageBox("LoadFileOld Not Use");
// 	CString szFilter = "Item Mix Setting File (*.ini)|*.ini|";
// 
// 	//	Note : 파일 오픈 다이알로그를 만듬.
// 	CFileDialog dlg(TRUE,".ini",NULL,OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter,
// 		(CItemMixPage*)this);
// 
// 	dlg.m_ofn.lpstrInitialDir = GLOGIC::GetPath ();
// 	if ( dlg.DoModal() == IDOK )
// 	{
// 		HRESULT hr;
//         hr = m_sMapsList.LoadMapList( dlg.GetFileName().GetString(), TRUE );
// 
// 		if ( FAILED ( hr ) )
// 		{
// 			MessageBox ( "Failure to Load File OLD" );
// 			return false;
// 		}
// 
// 		UpdateItems();
// 		m_bEdit = false;
// 	}

	return true;
}

bool CMapsListPage::SaveFile()
{
	CString szFilter = "Maps List Lua File (*.lua)|*.lua||";
	CFileDialog dlg( FALSE, "lua", "mapslist.lua",
		OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, szFilter, this );

	dlg.m_ofn.lpstrInitialDir = GLOGIC::GetPath();
	if ( dlg.DoModal() != IDOK ) return false;

	if ( !SaveMapListPair( this, m_sMapsList, dlg.GetFileName() ) ) return false;
	if ( !SaveMapNames() ) return false;

	m_bEdit = false;
	return true;
}

bool CMapsListPage::SaveCsv()
{
	CString szFilter = "Maps List Csv File (*.csv)|*.csv|";

	//	Note : 파일 오픈 다이알로그를 만듬.
	CFileDialog dlg(FALSE,".csv",NULL,OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter,
		(CAutoLevelPage*)this);

	dlg.m_ofn.lpstrInitialDir = GLOGIC::GetPath ();
	if ( dlg.DoModal() == IDOK )
	{
		std::string strFileName = dlg.GetPathName();

		std::fstream streamFILE;
		streamFILE.open ( strFileName.c_str(), std::ios_base::out );
		bool bOK = m_sMapsList.SaveCsv( streamFILE );
		streamFILE.close();

		if ( !bOK )
		{
			MessageBox ( "CMapsListPage::SaveCsv, Error GLItemMixMan", "", MB_OK );
			return false;
		}

		return true;
	}

	return true;	
}

bool CMapsListPage::LoadCsv()
{
	CString szFilter = "Maps List Csv File (*.csv)|*.csv|";

	//	Note : 파일 오픈 다이알로그를 만듬.
	CFileDialog dlg(TRUE,".csv",NULL,OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter,
		(CAutoLevelPage*)this);

	dlg.m_ofn.lpstrInitialDir = GLOGIC::GetPath ();
	if ( dlg.DoModal() == IDOK )
	{
		std::string strFileName = dlg.GetPathName();
		bool bOK = m_sMapsList.LoadCsv( strFileName );
		if ( !bOK )
		{
			MessageBox ( "CMapsListPage::LoadCsv, Error GLItemMixMan", "", MB_OK );
			return false;
		}

		UpdateItems();

		return true;
	}

	return true;	
}

void CMapsListPage::OnBnClickedButtonAdd()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	CMapsListData dlg;
	dlg.m_bNameTableReady = m_mapNames.ready;
	dlg.m_strNameTable = m_mapNames.path.c_str();

	dlg.m_sMapNode.m_BgmName = "null";
	dlg.m_sMapNode.m_LevelFile = "null";
	dlg.m_sMapNode.m_LoadingImageName = "null";
	dlg.m_sMapNode.m_MapID = "null";

	if ( dlg.DoModal() == IDOK )
	{
		std::pair< GLMapList::FIELDMAP_ITER, bool > pr;
		pr = m_sMapsList.GetMapList().insert( std::make_pair( dlg.m_sMapNode.m_NativeID.dwID, dlg.m_sMapNode ) );
		if( pr.second != true )   
		{
			MessageBox( "Mid,Sid Exist" );
			return;
		}
		if (m_mapNames.ready) m_mapNames.Set(dlg.m_sMapNode.m_MapID, dlg.m_strMapNameUtf8);
		UpdateItems();

		int nSize = m_ListMapsList.GetItemCount();
		m_ListMapsList.SetItemState( nSize-1, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED ); 

		CSize sz(0,9999);
		m_ListMapsList.Scroll(sz);


		m_bEdit = true;
	}
}

void CMapsListPage::OnBnClickedButtonEdit()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	CMapsListData dlg;

	int nSelect = m_ListMapsList.GetNextItem(-1, LVNI_ALL | LVNI_SELECTED);
	if( nSelect == -1 ) return;

	DWORD dwKey = (DWORD)m_ListMapsList.GetItemData( nSelect );

	GLMapList::FIELDMAP_ITER iter = m_sMapsList.GetMapList().find( dwKey );
	GLMapList::FIELDMAP_ITER iter_end = m_sMapsList.GetMapList().end();

	if ( iter == iter_end ) return;
    dlg.m_sMapNode = iter->second;
    const std::string previousKey = iter->second.m_MapID;
    dlg.m_strMapNameUtf8 = m_mapNames.Get(previousKey);
    dlg.m_bNameTableReady = m_mapNames.ready;
    dlg.m_strNameTable = m_mapNames.path.c_str();

	if ( dlg.DoModal() == IDOK )
	{
		DWORD dwComp = dlg.m_sMapNode.m_NativeID.dwID;
		if( dwKey != dwComp )
		{
			GLMapList::FIELDMAP_ITER iter_comp = m_sMapsList.GetMapList().find( dwComp );

			if( iter_comp != iter_end)
			{
                MessageBox( "Mid,Sid Exist" );
				return;
			}
			else
			{
				m_sMapsList.GetMapList().erase( iter );
				m_sMapsList.GetMapList().insert( std::make_pair( dlg.m_sMapNode.m_NativeID.dwID, dlg.m_sMapNode ) );
			}
		}
		else
		{
			iter->second = dlg.m_sMapNode;
		}
        if (previousKey != dlg.m_sMapNode.m_MapID) m_mapNames.pending.erase(previousKey);
        if (m_mapNames.ready) m_mapNames.Set(dlg.m_sMapNode.m_MapID, dlg.m_strMapNameUtf8);
        int nPos = m_ListMapsList.GetScrollPos( SB_VERT );
        UpdateItems();

		m_ListMapsList.SetItemState( nSelect, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED ); 

		CRect ref;
		m_ListMapsList.GetItemRect(0,ref,LVIR_BOUNDS);   // 한칸의 높이를 측정

		CSize sz(0,nPos*ref.Height());
		m_ListMapsList.Scroll(sz);

		m_bEdit = true;
	}
}

void CMapsListPage::OnBnClickedButtonDel()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	int nSelect = m_ListMapsList.GetNextItem(-1, LVNI_ALL | LVNI_SELECTED);
	if( nSelect == -1 ) return;

	if ( IDNO == MessageBox ( "Delete?", "Caution", MB_YESNO ) )	return;

	DWORD dwKey = (DWORD)m_ListMapsList.GetItemData( nSelect );
	DWORD dwSize = (DWORD)m_ListMapsList.GetItemCount();

	GLMapList::FIELDMAP_ITER iter = m_sMapsList.GetMapList().find( dwKey );
	GLMapList::FIELDMAP_ITER iter_end = m_sMapsList.GetMapList().end();

	if ( iter == iter_end ) return;

	m_mapNames.pending.erase(iter->second.m_MapID);
	m_sMapsList.GetMapList().erase( iter );

	UpdateItems();

	m_bEdit = true;	
}

void CMapsListPage::OnNMDblclkListMapslist(NMHDR *pNMHDR, LRESULT *pResult)
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	NMITEMACTIVATE* pNMIA = ( NMITEMACTIVATE* ) pNMHDR;

	if ( pNMIA->iItem != -1 )
	{
		OnBnClickedButtonEdit();
	}
	*pResult = 0;
}


void CMapsListPage::OnBnClickedButtonFindId()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	m_sFindID.wMainID = GetWin_Num_int( this, IDC_EDIT_FINDMID );
	m_sFindID.wSubID = GetWin_Num_int( this, IDC_EDIT_FINDSID );

	int nSize = m_ListMapsList.GetItemCount();
	SNATIVEID sNativeID;
	for( INT i = 0; i < nSize; i++ )
	{
		sNativeID.dwID = ( DWORD )m_ListMapsList.GetItemData( i );
		if( sNativeID.dwID == m_sFindID.dwID )
		{
			int nPage = m_ListMapsList.GetCountPerPage();

			m_ListMapsList.SetItemState( i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED ); 

			//	스크롤바 설정
			{
				CRect ref;
				m_ListMapsList.GetItemRect(0,ref,LVIR_BOUNDS);   // 한칸의 높이를 측정

				int nSize = 0;
				int nIndex = i - ( nPage /2 );
				int nPos = m_ListMapsList.GetScrollPos( SB_VERT );

				if ( nIndex < 0 ) nIndex = 0;

				nIndex = nIndex - nPos;

				nSize = nIndex * ref.Height();		

				CSize sz( 0, nSize );
				m_ListMapsList.Scroll(sz);
			}
			return;
		}
	}

	MessageBox( "Not Find" );
}

void CMapsListPage::OnBnClickedButtonFindMapname()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	m_strFindMapName = GetWin_Text( this, IDC_EDIT_FIND_MAPNAME );

	int nSize = m_ListMapsList.GetItemCount();

	std::string strTemp;
	for( INT i = 0; i < nSize; i++ )
	{
		strTemp = m_ListMapsList.GetItemText( i, 1 );
		if( m_strFindMapName == strTemp || m_strFindMapName == m_ListMapsList.GetItemText(i, 2).GetString() )
		{
			int nPage = m_ListMapsList.GetCountPerPage();

			m_ListMapsList.SetItemState( i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED ); 

			//	스크롤바 설정
			{
				CRect ref;
				m_ListMapsList.GetItemRect(0,ref,LVIR_BOUNDS);   // 한칸의 높이를 측정

				int nSize = 0;
				int nIndex = i - ( nPage /2 );
				int nPos = m_ListMapsList.GetScrollPos( SB_VERT );

				if ( nIndex < 0 ) nIndex = 0;

				nIndex = nIndex - nPos;

				nSize = nIndex * ref.Height();		

				CSize sz( 0, nSize );
				m_ListMapsList.Scroll(sz);
			}
			return;
		}
	}
	MessageBox( "Not Find" );
}

INT CALLBACK CMapsListPage::CompareFunc(LPARAM LParam1, LPARAM lParam2, LPARAM lParamSort )
{
	CListCtrl* pListCtrl = ( ( SORTPARAM* ) lParamSort)->pList;
	INT nColumn = ( ( SORTPARAM* ) lParamSort)->sortColumn;
	bool bDirect = ( ( SORTPARAM* ) lParamSort)->sortDirect;

	LVFINDINFO info1, info2;
	info1.flags = LVFI_PARAM;
	info1.lParam = LParam1;

	info2.flags = LVFI_PARAM;
	info2.lParam = lParam2;

	int nRow1 = pListCtrl->FindItem( &info1, -1 );
	int nRow2 = pListCtrl->FindItem( &info2, -1 );

	CString strItem1 = pListCtrl->GetItemText( nRow1, nColumn );
	CString strItem2 = pListCtrl->GetItemText( nRow2, nColumn );

	return bDirect ? strcmp( strItem1, strItem2 ) : - strcmp( strItem1, strItem2 );
}


void CMapsListPage::OnHdnItemclickListMapslist(NMHDR *pNMHDR, LRESULT *pResult )
{
	LPNMHEADER phdr = reinterpret_cast<LPNMHEADER>(pNMHDR);
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.

	m_sNMHDR.code = pNMHDR->code;
	m_sNMHDR.hwndFrom = pNMHDR->hwndFrom;
	m_sNMHDR.idFrom = pNMHDR->idFrom;

	SORTPARAM sParam;
    if( !m_bUpdate )
	{
		if( phdr->hdr.hwndFrom == m_ListMapsList.GetDlgItem( 0 )->GetSafeHwnd() )
		{
			sParam.pList = &m_ListMapsList;
			if( m_nResultSortColumn == phdr->iItem )
			{
				m_bResultSortDirect = !m_bResultSortDirect;
			}
			else
			{
				m_nResultSortColumn = phdr->iItem;
				m_bResultSortDirect = true;
			}
			sParam.sortColumn = m_nResultSortColumn;
			sParam.sortDirect = m_bResultSortDirect;
		}
		else
		{
			return;
		}
	}
	else
	{
		//if( phdr->hdr.hwndFrom == m_ListMapsList.GetDlgItem( 0 )->GetSafeHwnd() )
		{
			sParam.pList = &m_ListMapsList;
			sParam.sortColumn = m_nResultSortColumn;
			sParam.sortDirect = m_bResultSortDirect;
		}
	}

	sParam.pList->SortItems( CompareFunc, ( LPARAM ) &sParam );
	*pResult = 0;
}

void CMapsListPage::OnBnClickedButtonConvertToLua()
{
	if ( SaveMapListPair( this, m_sMapsList, "mapslist.lua" ) && SaveMapNames() )
		m_bEdit = false;
}

void CMapsListPage::LoadMapNames()
{
    CString file = RANPARAM::strGameInText;
    if (GLUseFeatures::GetInstance().IsUsingDataIntegrate())
    {
        int dot = file.ReverseFind('.');
        if (dot >= 0) file = file.Left(dot) + "_" + RANPARAM::strCountry + file.Mid(dot);
    }
    CString path = GLOGIC::GetPath();
    path += "..\\Gui\\";
    path += file;
    char resolved[MAX_PATH] = {0};
    if (GetFullPathName(path, MAX_PATH, resolved, NULL)) path = resolved;
    if (!m_mapNames.Load(path.GetString(), RANPARAM::strCountry.GetString()))
    {
        CString message;
        message.Format("Map names cannot be loaded; name editing is disabled. Map settings still work.\r\n%s\r\n%s",
            path.GetString(), m_mapNames.error.c_str());
        MessageBox(message, "Map Names", MB_OK | MB_ICONWARNING);
    }
}

bool CMapsListPage::SaveMapNames()
{
    if (!m_mapNames.Save())
    {
        CString message;
        message.Format("LUA and LUC saved, but map names were NOT saved. Retry Save File.\r\n%s\r\n%s",
            m_mapNames.path.c_str(), m_mapNames.error.c_str());
        MessageBox(message, "Map Names", MB_OK | MB_ICONERROR);
        return false;
    }
    MessageBox("Save complete. LUA and LUC verified; pending map names saved to the Name File shown in Map Settings.",
        "Save Maps List", MB_OK | MB_ICONINFORMATION);
    return true;
}