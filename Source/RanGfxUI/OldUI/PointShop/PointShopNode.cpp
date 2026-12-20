#include "StdAfx.h"
#include "../../../RanLogic/FeatureSet1/PointShopText.h"
#include "../../../RanLogic/FeatureSet1/ThaiText.h"
#include "../../../RanLogic/Msg/PointShopMsg.h"
#include "../../../SigmaCore/String/StringFormat.h"

#include "../../../EngineLib/DeviceMan.h"
#include "../../../EngineLib/GUInterface/BasicLineBoxSmart.h"
#include "../../../EngineLib/GUInterface/BasicTextBox.h"
#include "../../../EngineLib/DxTools/DxFontMan.h"

#include "../../../RanLogic/Item/GLItemMan.h"
#include "../../../RanLogic/GLogicDataMan.h"

#include "../../../RanLogicClient/GLGaeaClient.h"

#include "../../InnerInterface.h"
#include "../Item/ItemImage.h"
#include "./PointShopNode.h"
#include "../../FeatureSet1/ClassicUiSkin.h"

// ----------------------------------------------------------------------------
#include "../../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

CPointShopNode::CPointShopNode( GLGaeaClient* pGaeaClient, CInnerInterface* pInterface, EngineDeviceMan* pEngineDevice)
    : CUIGroup(pEngineDevice)
    , m_pGaeaClient(pGaeaClient)
    , m_pInterface(pInterface)
    , m_pBack(NULL)
    , m_pRowFill(NULL)
    , m_pRowRule(NULL)
    , m_pCurrencyFill(NULL)
    , m_pCurrencyText(NULL)
    , m_pImage(NULL)
    , m_pName(NULL)
    , m_pPrice(NULL)
    , m_pBuy(NULL)
    , m_pSend(NULL)
    , m_Action(ACTION_NONE)
    , m_nRowIndex(0)
    , m_sID(NATIVEID_NULL())
    , m_Price(0)
    , m_Currency(0)
{
}

CPointShopNode::~CPointShopNode()
{
}

void CPointShopNode::CreateSubControl()
{
    const UIRECT local=GetLocalPos(), global=GetGlobalPos();
    SetLocalPos(UIRECT(local.left,local.top,(float)NODE_WIDTH,(float)NODE_HEIGHT));
    SetGlobalPos(UIRECT(global.left,global.top,(float)NODE_WIDTH,(float)NODE_HEIGHT));

    // Zebra-striped table row background + subtle horizontal divider rule
    {
        CUIControl* fill = new CUIControl(m_pEngineDevice);
        fill->CreateSub(this, "FRIEND_LIST_TEXTBOX", UI_FLAG_DEFAULT);
        fill->SetLocalPos(UIRECT(0, 0, (float)NODE_WIDTH, (float)NODE_HEIGHT));
        fill->SetUseRender(TRUE);
        fill->SetDiffuse(D3DCOLOR_ARGB(255, 29, 33, 40));
        fill->SetNoMessage(TRUE);
        RegisterControl(fill);
        m_pRowFill = fill;

        CUIControl* rule = new CUIControl(m_pEngineDevice);
        rule->CreateSub(this, "FRIEND_LIST_TEXTBOX", UI_FLAG_DEFAULT);
        rule->SetLocalPos(UIRECT(0, (float)(NODE_HEIGHT - 1), (float)NODE_WIDTH, 1));
        rule->SetUseRender(TRUE);
        rule->SetDiffuse(D3DCOLOR_ARGB(255, 52, 58, 68));
        rule->SetNoMessage(TRUE);
        RegisterControl(rule);
        m_pRowRule = rule;

        // Column dividers aligning exactly with table header (parent x=211 -> global 527, 603, 699)
        const float dividers[3] = { 316.f, 392.f, 488.f };
        for (int i = 0; i < 3; ++i)
        {
            CUIControl* div = new CUIControl(m_pEngineDevice);
            div->CreateSub(this, "FRIEND_LIST_TEXTBOX", UI_FLAG_DEFAULT);
            div->SetLocalPos(UIRECT(dividers[i], 3, 1, (float)(NODE_HEIGHT - 6)));
            div->SetUseRender(TRUE);
            div->SetDiffuse(D3DCOLOR_ARGB(255, 50, 56, 66));
            div->SetNoMessage(TRUE);
            RegisterControl(div);
        }
    }

    // Item icon (35x35)
    {
        CItemImage* pItemImage = new CItemImage( m_pGaeaClient, m_pEngineDevice );
        pItemImage->CreateSub( this, "POINT_SHOP_ITEM_LIST_NODE_IMAGE", UI_FLAG_DEFAULT, POINT_SHOP_IMAGE );
        pItemImage->CreateSubControl();
        pItemImage->SetLocalPos(UIRECT(4, 1, 35, 35));
        RegisterControl( pItemImage );
        m_pImage = pItemImage;
        m_pImage->SetVisibleSingle( FALSE );
    }

    // Wide Thai item name column (x=45..310, 265px wide)
    {
        CD3DFontPar* pFont9 = m_pEngineDevice->LoadFont( _DEFAULT_FONT, 9, _DEFAULT_FONT_FLAG );

        CBasicTextBox* pTextBox = new CBasicTextBox(m_pEngineDevice);
        pTextBox->CreateSub ( this, "POINT_SHOP_ITEM_LIST_NODE_NAME", UI_FLAG_DEFAULT );
        pTextBox->SetLocalPos(UIRECT(45, 2, 265, 34));
        pTextBox->SetFont( pFont9 );
        pTextBox->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
        pTextBox->SetAutoChangeFontSize( false );
        pTextBox->SetNoMessage(TRUE);
        RegisterControl( pTextBox );
        m_pName = pTextBox;
    }

    // Currency badge pill (x=322..386)
    {
        CD3DFontPar* pFont9 = m_pEngineDevice->LoadFont( _DEFAULT_FONT, 9, _DEFAULT_FONT_FLAG );

        CUIControl* badge = new CUIControl(m_pEngineDevice);
        badge->CreateSub(this, "FRIEND_LIST_TEXTBOX", UI_FLAG_DEFAULT);
        badge->SetLocalPos(UIRECT(322, 9, 64, 20));
        badge->SetUseRender(TRUE);
        badge->SetDiffuse(D3DCOLOR_ARGB(255, 26, 59, 76));
        badge->SetNoMessage(TRUE);
        badge->SetVisibleSingle(FALSE);
        RegisterControl(badge);
        m_pCurrencyFill = badge;

        CBasicTextBox* pCur = new CBasicTextBox(m_pEngineDevice);
        pCur->CreateSub(this, "FRIEND_LIST_TEXTBOX", UI_FLAG_DEFAULT);
        pCur->SetLocalPos(UIRECT(322, 9, 64, 20));
        pCur->SetFont(pFont9);
        pCur->SetTextAlign(TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y);
        pCur->SetAutoChangeFontSize(false);
        pCur->SetNoMessage(TRUE);
        RegisterControl(pCur);
        m_pCurrencyText = pCur;
    }

    // Right-aligned price column (x=396..484)
    {
        CD3DFontPar* pFont9 = m_pEngineDevice->LoadFont( _DEFAULT_FONT, 9, _DEFAULT_FONT_FLAG );

        CBasicTextBox* pTextBox = new CBasicTextBox(m_pEngineDevice);
        pTextBox->CreateSub ( this, "POINT_SHOP_ITEM_LIST_NODE_PRICE", UI_FLAG_DEFAULT );
        pTextBox->SetLocalPos(UIRECT(396, 2, 88, 34));
        pTextBox->SetFont( pFont9 );
        pTextBox->SetTextAlign( TEXT_ALIGN_RIGHT | TEXT_ALIGN_CENTER_Y );
        pTextBox->SetAutoChangeFontSize( false );
        pTextBox->SetNoMessage(TRUE);
        RegisterControl( pTextBox );
        m_pPrice = pTextBox;
    }

    // Action buttons inside the last column (x=493..589)
    const std::string labels[]={gsfeature::Thai(L"\u0e0b\u0e37\u0e49\u0e2d"),
        gsfeature::Thai(L"\u0e2a\u0e48\u0e07")};
    for(int i=0;i<2;++i){
        auto* button=new gsfeature::ClassicTextButton(m_pEngineDevice);
        button->CreateSub(this,"BASIC_TEXT_BUTTON18",UI_FLAG_XSIZE,POINT_SHOP_BUY+i);
        button->CreateBaseButton("BASIC_TEXT_BUTTON18",CBasicTextButton::SIZE18,
            CBasicButton::CLICK_FLIP,labels[i].c_str(),_DEFAULT_FONT_FLAG);
        gsfeature::Place(button,UIRECT(493.f+i*50.f,10,46,18));
        button->FullLabel(labels[i]);RegisterControl(button);
        if(i==0)m_pBuy=button;else m_pSend=button;
    }
    SetActionsEnabled(false);
}

void CPointShopNode::SetRowIndex(int idx)
{
    m_nRowIndex = idx;
    if (m_pRowFill)
    {
        m_pRowFill->SetDiffuse((idx % 2 == 0)
            ? D3DCOLOR_ARGB(255, 29, 33, 40)
            : D3DCOLOR_ARGB(255, 36, 41, 49));
    }
}

void CPointShopNode::Update( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
    m_Action=ACTION_NONE;
    CUIGroup::Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
    if (m_pRowFill)
    {
        const bool bHover = (GetMessageEx() & UIMSG_MOUSEIN) != 0;
        if (bHover)
            m_pRowFill->SetDiffuse(D3DCOLOR_ARGB(255, 48, 56, 68));
        else
            m_pRowFill->SetDiffuse((m_nRowIndex % 2 == 0)
                ? D3DCOLOR_ARGB(255, 29, 33, 40)
                : D3DCOLOR_ARGB(255, 36, 41, 49));
    }
}

void CPointShopNode::TranslateUIMessage( UIGUID ControlID, DWORD dwMsg )
{
    CUIGroup::TranslateUIMessage( ControlID, dwMsg );

    if(ControlID==POINT_SHOP_BUY || ControlID==POINT_SHOP_SEND){
        CBasicTextButton* button=ControlID==POINT_SHOP_BUY?m_pBuy:m_pSend;
        if(button->IsEnable() && m_sID!=NATIVEID_NULL() && CHECK_MOUSEIN_LBUPLIKE(dwMsg)){
            m_Action=ControlID==POINT_SHOP_BUY?ACTION_BUY:ACTION_SEND;
            AddMessageEx(UIMSG_USER1);
        }
        return;
    }

    switch ( ControlID )
    {
    case POINT_SHOP_IMAGE:
        {
            if ( CHECK_MOUSEIN_LBUPLIKE( dwMsg ) )
            {
                if ( DxInputDevice::GetInstance().GetKeyState( DIK_LALT ) & DXKEY_PRESSED )
                {
                    SITEMCUSTOM sItemcustom( m_sID );

                    if ( m_pInterface->ItemPreviewWindowIsPreviewItem( sItemcustom ) )
                    {
                        m_pInterface->ItemPreviewWindowOpen( sItemcustom );
                    }
                }
            }
            else if ( CHECK_MOUSEIN_RBUPLIKE( dwMsg ) )
            {
                if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LALT ) & DXKEY_PRESSED )
                {
                    SITEMCUSTOM sItemCustom( m_sID );

                    const SITEM* pItem = GLItemMan::GetInstance().GetItem(sItemCustom.GetNativeID());
                    if (pItem && (pItem->BasicType() == ITEM_BOX || pItem->BasicType() == ITEM_RANDOMITEM))
                    {
                        m_pInterface->GetInvenItemTooltipGroup()->ShowItemToolTipMulti( sItemCustom, DxInputDevice::GetInstance().GetMouseLocateX(), DxInputDevice::GetInstance().GetMouseLocateY() );

                        ResetMessageEx();
                    }
                }
            }
        }
        break;
    }
}

void CPointShopNode::SetItem( SNATIVEID _sID, std::string _strName, __int64 _Price, WORD _Currency )
{
    ResetItem();
    m_sID = _sID;
    m_Name = _strName;
    m_Price = _Price;
	m_Currency = _Currency;

    if ( m_sID == NATIVEID_NULL() ) return;

    const SITEM* pItem = GLogicData::GetInstance().GetItem( m_sID );
    if ( !pItem )
    {
        ResetItem();
        GASSERT ( 0 && "등록되지 않은 ID입니다." );
        return ;
    }

    m_pImage->SetItem( pItem->sBasicOp.sNativeID );
    m_pImage->SetVisibleSingle( TRUE );
    SetActionsEnabled(true);

    // Sync child rects before measuring ellipsis
    const UIRECT node = GetGlobalPos();
    const UIRECT name(45, 2, 265, 34), price(396, 2, 88, 34), badge(322, 9, 64, 20);
    m_pName->SetLocalPos(name);
    m_pName->SetGlobalPos(UIRECT(node.left+name.left,node.top+name.top,name.sizeX,name.sizeY));
    m_pPrice->SetLocalPos(price);
    m_pPrice->SetGlobalPos(UIRECT(node.left+price.left,node.top+price.top,price.sizeX,price.sizeY));
    m_pCurrencyFill->SetLocalPos(badge);
    m_pCurrencyFill->SetGlobalPos(UIRECT(node.left+badge.left,node.top+badge.top,badge.sizeX,badge.sizeY));
    m_pCurrencyText->SetLocalPos(badge);
    m_pCurrencyText->SetGlobalPos(UIRECT(node.left+badge.left,node.top+badge.top,badge.sizeX,badge.sizeY));

    m_pName->ClearText();
    m_pName->AddOneLineText( m_Name.c_str(), true, NS_UITEXTCOLOR::WHITE );

    const bool isPremium = (_Currency == pointshop::POINT_SHOP_PREMIUM_POINT);
    m_pCurrencyFill->SetVisibleSingle(TRUE);
    m_pCurrencyFill->SetDiffuse(isPremium
        ? D3DCOLOR_ARGB(255, 24, 62, 82)
        : D3DCOLOR_ARGB(255, 74, 54, 22));
    m_pCurrencyText->ClearText();
    m_pCurrencyText->AddOneLineText(
        (isPremium ? gsfeature::Thai(L"\u0e40\u0e15\u0e34\u0e21\u0e40\u0e07\u0e34\u0e19")
                   : gsfeature::Thai(L"\u0e2d\u0e2d\u0e19\u0e44\u0e25\u0e19\u0e4c")).c_str(),
        false,
        isPremium ? D3DCOLOR_ARGB(255, 110, 225, 255)
                  : D3DCOLOR_ARGB(255, 255, 210, 102));

	std::string strPrice=std::string(NS_UITEXTCONTROL::MAKE_MONEY_FORMAT(_Price,3,","))+" "+gsfeature::PointUnit();
    DWORD dwPriceColor = isPremium
        ? D3DCOLOR_ARGB( 0xFF,0x80,0xE8,0xFF )
        : D3DCOLOR_ARGB( 0xFF,0xFF,0xCC,0x00 );
    m_pPrice->ClearText();
    m_pPrice->AddOneLineText( strPrice.c_str(), true, dwPriceColor);
}

void CPointShopNode::ResetItem()
{
    m_sID = NATIVEID_NULL();m_Name.clear();m_Price=0;m_Currency=0;m_Action=ACTION_NONE;
    m_pImage->ResetItem();m_pImage->SetVisibleSingle(FALSE);
    m_pName->ClearText();m_pPrice->ClearText();
    if (m_pCurrencyFill) m_pCurrencyFill->SetVisibleSingle(FALSE);
    if (m_pCurrencyText) m_pCurrencyText->ClearText();
    SetActionsEnabled(false);
}

void CPointShopNode::SetActionsEnabled(bool enabled)
{
    enabled=enabled && m_sID!=NATIVEID_NULL();
    CBasicTextButton* buttons[]={m_pBuy,m_pSend};
    for(int i=0;i<2;++i)if(buttons[i] && buttons[i]->IsEnable()!=enabled){
        buttons[i]->SetEnable(enabled);
        buttons[i]->SetDiffuse(enabled?D3DCOLOR_XRGB(255,255,255):D3DCOLOR_XRGB(120,120,120));
    }
}
