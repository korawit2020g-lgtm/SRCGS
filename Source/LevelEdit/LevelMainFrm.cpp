// LevelMainFrm.cpp : CLevelMainFrame 클래스의 구현
//

#include "stdafx.h"

#include "./LevelEdit.h"

#include "./LevelEditDoc.h"
#include "./LevelEditView.h"

#include "../EngineLib/DxTools/DxEditMat.h"

#include "./LevelMainFrm.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CLevelMainFrame

BOOL g_bVIEW_NAVIGATION_MESH_FOR_LEVELEDIT(FALSE);
const UINT ID_VIEW_EDIT_BAR_RUNTIME = 32800;

IMPLEMENT_DYNCREATE(CLevelMainFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(CLevelMainFrame, CFrameWnd)
	ON_WM_CREATE()
    ON_MESSAGE(WM_ENTERSIZEMOVE, OnEnterSizeMove)
    ON_MESSAGE(WM_EXITSIZEMOVE, OnExitSizeMove)
    ON_WM_GETMINMAXINFO()
	ON_COMMAND(ID_VIEW_CURNONE, OnViewCurnone)
	ON_COMMAND(ID_VIEW_SELECT, OnViewSelect)
	ON_COMMAND(ID_VIEW_ROTATE, OnViewRotate)
	ON_COMMAND(ID_VIEW_SCALE, OnViewScale)
	ON_COMMAND(ID_VIEW_MOVE, OnViewMove)
	ON_COMMAND(ID_VIEW_CAMERA_CHAR, OnViewCameraChar)
	ON_COMMAND(ID_VIEW_CAMERA_TO, OnViewCameraTo)
	ON_COMMAND(ID_VIEW_SELECT_MOBSCH, OnViewSelectMobsch)
	ON_COMMAND(ID_VIEW_EDIT_BAR_RUNTIME, OnViewEditBar)
	ON_UPDATE_COMMAND_UI(ID_VIEW_EDIT_BAR_RUNTIME, OnUpdateViewEditBar)
	ON_COMMAND(ID_VIEW_ALL_90, OnViewAll90)
	ON_COMMAND(ID_VIEW_NAVIGATION_MESH, OnViewNavigationMesh)
END_MESSAGE_MAP()

static UINT indicators[] =
{
	ID_SEPARATOR,           // 상태 줄 표시기
	ID_INDICATOR_CAPS,
	ID_INDICATOR_NUM,
	ID_INDICATOR_SCRL,
};


// CLevelMainFrame 생성/소멸

CLevelMainFrame::CLevelMainFrame()    
{
	// TODO: 여기에 멤버 초기화 코드를 추가합니다.
    CLevelEditApp* pApp = (CLevelEditApp*) AfxGetApp();
    m_pGaeaServer = new GLGaeaServer(pApp->GetServiceProvider(), pApp->GetSubPath());
}

CLevelMainFrame::~CLevelMainFrame()
{
    //delete m_pGaeaServer;
	SAFE_DELETE(m_pGaeaServer);
    m_pGaeaServer = NULL;
}


int CLevelMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CFrameWnd::OnCreate(lpCreateStruct) == -1)
		return -1;
	
	if (!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP
		| CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC) ||
		!m_wndToolBar.LoadToolBar(IDR_MAINFRAME))
	{
		TRACE0("도구 모음을 만들지 못했습니다.\n");
		return -1;      // 만들지 못했습니다.
	}

	if (!m_wndToolBar.CreateComboBox(m_wndToolBar.m_comboMatrix, 14, ID_COMBO_MATRIX, 65, 100))
	{
		TRACE0("Failed to create toolbar's combo box\n");
		return -1;      // fail to create
	}

	m_wndToolBar.m_comboMatrix.InsertString( 0, "World" );
	m_wndToolBar.m_comboMatrix.InsertString( 1, "View" );
	m_wndToolBar.m_comboMatrix.InsertString( 2, "Local" );
	m_wndToolBar.m_comboMatrix.SetCurSel(0);

	if (!m_wndStatusBar.Create(this) ||
		!m_wndStatusBar.SetIndicators(indicators,
		  sizeof(indicators)/sizeof(UINT)))
	{
		TRACE0("상태 표시줄을 만들지 못했습니다.\n");
		return -1;      // 만들지 못했습니다.
	}
	// TODO: 도구 모음을 도킹할 수 없게 하려면 이 세 줄을 삭제하십시오.
	m_wndToolBar.EnableDocking(CBRS_ALIGN_ANY);
	EnableDocking(CBRS_ALIGN_ANY);
	DockControlBar(&m_wndToolBar);

	//	Note : Edit Bar
	//
	CString StrTitle1 = CString("Edit Bar");
	if ( !m_wndDialogBar1.Create ( this, &m_DlgLevelEdit, StrTitle1, IDD_DIALOG_LEVELEDIT ) )
	{
		TRACE0("Failed to create dialogbar\n");
		return -1;      // fail to create

	}

    CRect editorSize;
    m_DlgLevelEdit.GetWindowRect(&editorSize);
    m_wndDialogBar1.FitContentWidth(editorSize.Width() + ::GetSystemMetrics(SM_CXVSCROLL) + 9);
    m_wndDialogBar1.SetBarStyle(m_wndDialogBar1.GetBarStyle()|CBRS_TOOLTIPS|CBRS_SIZE_DYNAMIC);
	m_wndDialogBar1.EnableDocking(CBRS_ALIGN_ANY);
	DockControlBar(&m_wndDialogBar1,AFX_IDW_DOCKBAR_RIGHT);
	ShowControlBar(&m_wndDialogBar1, TRUE, FALSE);

	CMenu* pMainMenu = GetMenu();
	CMenu* pViewMenu = pMainMenu ? pMainMenu->GetSubMenu(2) : NULL;
	if (pViewMenu && pViewMenu->GetMenuState(ID_VIEW_EDIT_BAR_RUNTIME, MF_BYCOMMAND) == static_cast<UINT>(-1))
	{
		pViewMenu->InsertMenu(0, MF_BYPOSITION | MF_STRING, ID_VIEW_EDIT_BAR_RUNTIME, "Edit Bar");
	}
	RecalcLayout();

	// Note : 실행파일의 경로를 찾아서 저장한다.
	//
	CString strAppPath;

	TCHAR szPath[MAX_PATH] = {0};
	GetModuleFileName(::AfxGetInstanceHandle(), szPath, MAX_PATH);
	strAppPath = szPath;

	if ( !strAppPath.IsEmpty() )
	{
		m_strAppPath = strAppPath.Left ( strAppPath.ReverseFind ( '\\' ) );
		
		if ( !m_strAppPath.IsEmpty() )
		if ( m_strAppPath.GetAt(0) == '"' )
			m_strAppPath = m_strAppPath.Right ( m_strAppPath.GetLength() - 1 );
	}

	strcpy ( m_szAppPath, m_strAppPath.GetString() );    

	return 0;
}

BOOL CLevelMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
	if( !CFrameWnd::PreCreateWindow(cs) )
		return FALSE;
    RECT work = {0};
    if (::SystemParametersInfo(SPI_GETWORKAREA, 0, &work, 0))
    {
        const int width = work.right - work.left;
        const int height = work.bottom - work.top;
        cs.cx = min(width, max(960, min(1440, width * 9 / 10)));
        cs.cy = min(height, max(540, min(900, height * 9 / 10)));
        cs.x = work.left + (width - cs.cx) / 2;
        cs.y = work.top + (height - cs.cy) / 2;
    }
	// TODO: CREATESTRUCT cs를 수정하여 여기에서
	// Window 클래스 또는 스타일을 수정합니다.

	return TRUE;
}


// CLevelMainFrame 진단

#ifdef _DEBUG
void CLevelMainFrame::AssertValid() const
{
	CFrameWnd::AssertValid();
}

void CLevelMainFrame::Dump(CDumpContext& dc) const
{
	CFrameWnd::Dump(dc);
}

#endif //_DEBUG


// CLevelMainFrame 메시지 처리기

void CLevelMainFrame::OnViewCurnone()
{
	CLevelEditView *pView = (CLevelEditView*) GetActiveView ();

	CLevelEditView::SetCurType ( _CUR_NONE );
}

void CLevelMainFrame::OnViewSelect()
{
	CLevelEditView *pView = (CLevelEditView*) GetActiveView ();

	CLevelEditView::SetCurType ( _CUR_SELECT );
}

void CLevelMainFrame::OnViewMove()
{
	CLevelEditView *pView = (CLevelEditView*) GetActiveView ();

	CLevelEditView::SetCurType ( _CUR_MOVE );
	if ( pView )	pView->SetCurEditType ( TRANS_MAT );
}

void CLevelMainFrame::OnViewRotate()
{
	CLevelEditView *pView = (CLevelEditView*) GetActiveView ();

	CLevelEditView::SetCurType ( _CUR_ROTATE );
	if ( pView )	pView->SetCurEditType ( ROTATE_MAT );
}

void CLevelMainFrame::OnViewScale()
{
	CLevelEditView *pView = (CLevelEditView*) GetActiveView ();

	CLevelEditView::SetCurType ( _CUR_SCALE );
	if ( pView )	pView->SetCurEditType ( SCALE_MAT );
}

void CLevelMainFrame::OnViewCameraChar()
{
	
}

void CLevelMainFrame::OnViewCameraTo()
{
	// TODO: 여기에 명령 처리기 코드를 추가합니다.
	CLevelEditView *pView = (CLevelEditView*) GetActiveView ();
	pView->SetCharMoveTo ();
}

void CLevelMainFrame::OnViewSelectMobsch()
{
	// TODO: 여기에 명령 처리기 코드를 추가합니다.
	CLevelEditView *pView = (CLevelEditView*) GetActiveView ();
	CLevelEditView::SetCurType ( _CUR_SEL_MOBSCH );
}

void CLevelMainFrame::OnViewEditBar()
{
	const BOOL bShow = !m_wndDialogBar1.IsWindowVisible();
	ShowControlBar(&m_wndDialogBar1, bShow, FALSE);
	RecalcLayout();
}

void CLevelMainFrame::OnUpdateViewEditBar(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_wndDialogBar1.IsWindowVisible());
}

void CLevelMainFrame::OnViewAll90()
{
	if( IDYES == AfxMessageBox( "모든 셋팅값을 90도 회전 하시겠습니까 ?", MB_YESNO ) )
	{
		GLLandMan* pGLLandMan = m_pGaeaServer->GetRootMap();
		pGLLandMan->SetObjRotate90();
	}
}

void CLevelMainFrame::OnViewNavigationMesh()
{
	// TODO: 여기에 명령 처리기 코드를 추가합니다.
	g_bVIEW_NAVIGATION_MESH_FOR_LEVELEDIT = g_bVIEW_NAVIGATION_MESH_FOR_LEVELEDIT ? FALSE : TRUE;

	CMenu *pMenu = GetMenu ();
	pMenu->CheckMenuItem ( ID_VIEW_NAVIGATION_MESH, g_bVIEW_NAVIGATION_MESH_FOR_LEVELEDIT ? MF_CHECKED : MF_UNCHECKED );
}


LRESULT CLevelMainFrame::OnEnterSizeMove(WPARAM, LPARAM)
{
    CLevelEditView* view = DYNAMIC_DOWNCAST(CLevelEditView, GetActiveView());
    if (view) view->SetLiveSizing(true);
    return Default();
}

LRESULT CLevelMainFrame::OnExitSizeMove(WPARAM, LPARAM)
{
    const LRESULT result = Default();
    CLevelEditView* view = DYNAMIC_DOWNCAST(CLevelEditView, GetActiveView());
    if (view) view->SetLiveSizing(false);
    return result;
}

void CLevelMainFrame::OnGetMinMaxInfo(MINMAXINFO* info)
{
    CFrameWnd::OnGetMinMaxInfo(info);
    MONITORINFO monitor = {sizeof(MONITORINFO)};
    if (!::GetMonitorInfo(::MonitorFromWindow(GetSafeHwnd(), MONITOR_DEFAULTTONEAREST), &monitor)) return;
    const int workWidth = monitor.rcWork.right - monitor.rcWork.left;
    const int workHeight = monitor.rcWork.bottom - monitor.rcWork.top;
    const int editorWidth = ::IsWindow(m_wndDialogBar1.GetSafeHwnd()) ? m_wndDialogBar1.MinimumWidth() : 480;
    info->ptMinTrackSize.x = min(workWidth, max(info->ptMinTrackSize.x, editorWidth + 340));
    info->ptMinTrackSize.y = min(workHeight, max(info->ptMinTrackSize.y, 480));
}