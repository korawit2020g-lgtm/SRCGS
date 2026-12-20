#include "StdAfx.h"

#include "./PointShopCategory.h"

#include "../../InnerInterface.h"
#include "../../FeatureSet1/WindowStyle.h"

#include "../../../EngineLib/DeviceMan.h"
#include "../../../EngineLib/GUInterface/GameTextControl.h"
#include "../../../EngineLib/GUInterface/BasicTextBox.h"
#include "../../../EngineLib/DxTools/DxFontMan.h"
#include "../../../EngineLib/GUInterface/UITextControl.h"
#include "../../../SigmaCore/String/StringFormat.h"

// ----------------------------------------------------------------------------
#include "../../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

CPointShopCategory::CPointShopCategory(CInnerInterface* pInterface, EngineDeviceMan* pEngineDevice)
    : CUIGroup(pEngineDevice)
    , m_pInterface(pInterface)
    , m_pRowBack(NULL)
    , m_pRowAccent(NULL)
    , m_pCheckBack(NULL)
    , m_pCategoryCheck(NULL)
    , m_pCategoryUnCheck(NULL)
    , m_pText(NULL)
    , m_pCountText(NULL)
    , m_bCheck(false)
    , m_bEnableAll(false)
    , m_bForceChecked(false)
{
}

CPointShopCategory::~CPointShopCategory()
{
}

void CPointShopCategory::CreateSubControl()
{
    const UIRECT local = GetLocalPos();
    const UIRECT global = GetGlobalPos();
    SetLocalPos(UIRECT(local.left, local.top, (float)ROW_WIDTH, (float)ROW_HEIGHT));
    SetGlobalPos(UIRECT(global.left, global.top, (float)ROW_WIDTH, (float)ROW_HEIGHT));

    // Full-row subtle background + left accent bar for selected state
    {
        CUIControl* pBack = new CUIControl(m_pEngineDevice);
        pBack->CreateSub(this, "FRIEND_LIST_TEXTBOX", UI_FLAG_DEFAULT);
        pBack->SetLocalPos(UIRECT(0, 0, (float)ROW_WIDTH, (float)ROW_HEIGHT));
        pBack->SetUseRender(TRUE);
        pBack->SetDiffuse(D3DCOLOR_ARGB(255, 29, 34, 41));
        pBack->SetNoMessage(TRUE);
        RegisterControl(pBack);
        m_pRowBack = pBack;

        CUIControl* pAccent = new CUIControl(m_pEngineDevice);
        pAccent->CreateSub(this, "FRIEND_LIST_TEXTBOX", UI_FLAG_DEFAULT);
        pAccent->SetLocalPos(UIRECT(0, 1, 3, (float)(ROW_HEIGHT - 2)));
        pAccent->SetUseRender(TRUE);
        pAccent->SetDiffuse(D3DCOLOR_ARGB(255, 230, 192, 115));
        pAccent->SetNoMessage(TRUE);
        pAccent->SetVisibleSingle(FALSE);
        RegisterControl(pAccent);
        m_pRowAccent = pAccent;
    }

    // Checkbox aligned nicely inside the 20px row
    {
        CUIControl* pControl = new CUIControl(m_pEngineDevice);
        pControl->CreateSub(this, "POINT_SHOP_CATEGORY_CHECK", UI_FLAG_DEFAULT, CATEGORY_CHECK);
        pControl->SetLocalPos(UIRECT(6, 3, 14, 14));
        pControl->SetNoMessage(TRUE);
        RegisterControl(pControl);
        m_pCategoryCheck = pControl;
        m_pCategoryCheck->SetVisibleSingle(FALSE);

        pControl = new CUIControl(m_pEngineDevice);
        pControl->CreateSub(this, "POINT_SHOP_CATEGORY_UNCHECK", UI_FLAG_DEFAULT, CATEGORY_UNCHECK);
        pControl->SetLocalPos(UIRECT(6, 3, 14, 14));
        pControl->SetNoMessage(TRUE);
        RegisterControl(pControl);
        m_pCategoryUnCheck = pControl;
    }

    // Category label (fixed 9pt Thai, no shrinking) + separate right-aligned item count
    {
        CD3DFontPar* pFont9 = m_pEngineDevice->LoadFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_FLAG);

        CBasicTextBox* pTextBox = new CBasicTextBox(m_pEngineDevice);
        pTextBox->CreateSub(this, "POINT_SHOP_CATEGORY_TEXT", UI_FLAG_DEFAULT);
        pTextBox->SetLocalPos(UIRECT(25, 2, 114, 16));
        pTextBox->SetFont(pFont9);
        pTextBox->SetTextAlign(TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y);
        pTextBox->SetAutoChangeFontSize(false);
        pTextBox->SetNoMessage(TRUE);
        RegisterControl(pTextBox);
        m_pText = pTextBox;

        CBasicTextBox* pCountBox = new CBasicTextBox(m_pEngineDevice);
        pCountBox->CreateSub(this, "FRIEND_LIST_TEXTBOX", UI_FLAG_DEFAULT);
        pCountBox->SetLocalPos(UIRECT(138, 2, 34, 16));
        pCountBox->SetFont(pFont9);
        pCountBox->SetTextAlign(TEXT_ALIGN_RIGHT | TEXT_ALIGN_CENTER_Y);
        pCountBox->SetAutoChangeFontSize(false);
        pCountBox->SetNoMessage(TRUE);
        RegisterControl(pCountBox);
        m_pCountText = pCountBox;
    }

    // Full-row clickable hit area so users can click anywhere on the category row
    {
        CUIControl* pControl = new CUIControl(m_pEngineDevice);
        pControl->CreateSub(this, "POINT_SHOP_CATEGORY_CHECK_BACK", UI_FLAG_DEFAULT, CATEGORY_CHECK_BACK);
        pControl->SetLocalPos(UIRECT(0, 0, (float)ROW_WIDTH, (float)ROW_HEIGHT));
        RegisterControl(pControl);
        m_pCheckBack = pControl;
    }

    RefreshVisual();
}

void CPointShopCategory::Update( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
    CUIGroup::Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
    if (m_pRowBack && m_pCheckBack)
    {
        const DWORD dwMsg = m_pCheckBack->GetMessageEx();
        const bool bHover = (dwMsg & UIMSG_MOUSEIN) != 0;
        if (m_bCheck)
            m_pRowBack->SetDiffuse(bHover ? D3DCOLOR_ARGB(255, 58, 78, 98) : D3DCOLOR_ARGB(255, 44, 62, 78));
        else
            m_pRowBack->SetDiffuse(bHover ? D3DCOLOR_ARGB(255, 42, 48, 58) : D3DCOLOR_ARGB(255, 29, 34, 41));
    }
}

void CPointShopCategory::TranslateUIMessage( UIGUID ControlID, DWORD dwMsg )
{
    CUIGroup::TranslateUIMessage( ControlID, dwMsg );

    switch ( ControlID )
    {
    case CATEGORY_CHECK_BACK:
        {
            if ( CHECK_MOUSEIN_LBUPLIKE( dwMsg ) )
                PressCheckBox();

            if ( CHECK_MOUSEIN_RBUPLIKE( dwMsg ) )
            {
                m_pInterface->GetPointShopWindow()->SetAllCategory( false );

                Check();

                m_pInterface->GetPointShopWindow()->ReLoadItemList();
            }
        }
        break;
    }
}

void CPointShopCategory::SetCategoryData( std::string& strName, int nCount )
{
    m_pText->ClearText();
    m_pText->AddOneLineText(strName.c_str(), true, m_bCheck ? D3DCOLOR_ARGB(255, 255, 232, 168) : NS_UITEXTCOLOR::WHITE);
    if (m_pCountText)
    {
        m_pCountText->ClearText();
        std::string strCount = sc::string::format("(%d)", nCount);
        m_pCountText->AddOneLineText(strCount.c_str(), false,
            nCount > 0 ? (m_bCheck ? D3DCOLOR_ARGB(255, 230, 192, 115) : D3DCOLOR_ARGB(255, 165, 180, 198))
                       : D3DCOLOR_ARGB(255, 100, 108, 120));
    }
}

void CPointShopCategory::SetAllCount( int nCount )
{
    if (!m_pCountText) return;
    m_pCountText->ClearText();
    std::string strCount = sc::string::format("(%d)", nCount);
    m_pCountText->AddOneLineText(strCount.c_str(), false,
        m_bCheck ? D3DCOLOR_ARGB(255, 230, 192, 115) : D3DCOLOR_ARGB(255, 165, 180, 198));
}

void CPointShopCategory::RefreshVisual()
{
    if (m_pRowAccent)
        m_pRowAccent->SetVisibleSingle(m_bCheck ? TRUE : FALSE);
    if (m_pRowBack)
        m_pRowBack->SetDiffuse(m_bCheck ? D3DCOLOR_ARGB(255, 44, 62, 78) : D3DCOLOR_ARGB(255, 29, 34, 41));
}

void CPointShopCategory::PressCheckBox()
{
    if ( m_bCheck )
    {
        UnCheck();
    }
    else
    {
        Check();
    }

    if ( m_bEnableAll )
        m_pInterface->GetPointShopWindow()->SetAllCategory( m_bCheck );

    m_pInterface->GetPointShopWindow()->ReLoadItemList();
}

void CPointShopCategory::SetEnableCategoryAll( bool _bEnable )
{
    m_bEnableAll = _bEnable;

    if ( m_bEnableAll )
    {
        m_pText->ClearText();
        m_pText->AddOneLineText(ID2GAMEWORD("POINT_SHOP_ALL_CATEGORY"), true, D3DCOLOR_ARGB(255, 230, 192, 115));
    }
}

void CPointShopCategory::Check()
{
    if ( !m_bCheck )
    {
        m_bCheck = true;

        m_pCategoryUnCheck->SetVisibleSingle( FALSE );
        m_pCategoryCheck->SetVisibleSingle( TRUE );

        if ( !m_bForceChecked )
            m_pInterface->GetPointShopWindow()->UnCheckIncludeTextSearch();
    }
    RefreshVisual();
}

void CPointShopCategory::UnCheck()
{
    if ( m_bCheck )
    {
        m_bCheck = false;

        m_pCategoryUnCheck->SetVisibleSingle( TRUE );
        m_pCategoryCheck->SetVisibleSingle( FALSE );
    }
    RefreshVisual();
}
