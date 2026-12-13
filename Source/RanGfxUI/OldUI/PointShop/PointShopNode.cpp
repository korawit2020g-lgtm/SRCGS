#include "StdAfx.h"
#include "../../../RanLogic/FeatureSet1/PointShopText.h"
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
    , m_pImage(NULL)
    , m_pName(NULL)
    , m_pPrice(NULL)
    , m_pBuy(NULL)
    , m_pSend(NULL)
    , m_Action(ACTION_NONE)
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
    // Seven rows per column leave room for separate actions without shrinking
    // item names/prices or overlapping the icon and pagination controls.
    const UIRECT local=GetLocalPos(), global=GetGlobalPos();
    SetLocalPos(UIRECT(local.left,local.top,local.sizeX,NODE_HEIGHT));
    SetGlobalPos(UIRECT(global.left,global.top,global.sizeX,NODE_HEIGHT));
    {
        CBasicLineBoxSmart* pLinBoxSmart = new CBasicLineBoxSmart(m_pEngineDevice);
        pLinBoxSmart->CreateSub( this, "POINT_SHOP_ITEM_LIST_NODE_BACK", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
        pLinBoxSmart->CreateSubControl( "COMPETITION_CTF_PAGE_INFO_LINEBOX_TEXINFO_W_BLACK" );
        RegisterControl( pLinBoxSmart );
        m_pBack = pLinBoxSmart;
        m_pBack->SetDiffuse(D3DCOLOR_ARGB(255, 255, 255, 255));
        gsfeature::Place(m_pBack,UIRECT(0,0,GetLocalPos().sizeX,NODE_HEIGHT));
    }

    {
        CItemImage* pItemImage = new CItemImage( m_pGaeaClient, m_pEngineDevice );
        pItemImage->CreateSub( this, "POINT_SHOP_ITEM_LIST_NODE_IMAGE", UI_FLAG_DEFAULT, POINT_SHOP_IMAGE );
        pItemImage->CreateSubControl();
        RegisterControl( pItemImage );
        m_pImage = pItemImage;
        m_pImage->SetVisibleSingle( FALSE );
    }

    {
        CD3DFontPar* pFont9 = m_pEngineDevice->LoadFont( _DEFAULT_FONT, 9, _DEFAULT_FONT_FLAG );

        CBasicTextBox* pTextBox = new CBasicTextBox(m_pEngineDevice);
        pTextBox->CreateSub ( this, "POINT_SHOP_ITEM_LIST_NODE_NAME", UI_FLAG_DEFAULT );
        pTextBox->SetFont( pFont9 );
        pTextBox->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
        pTextBox->SetAutoChangeFontSize( false );
        RegisterControl( pTextBox );
        m_pName = pTextBox;
    }

    {
        CD3DFontPar* pFont9 = m_pEngineDevice->LoadFont( _DEFAULT_FONT, 9, _DEFAULT_FONT_FLAG );

        CBasicTextBox* pTextBox = new CBasicTextBox(m_pEngineDevice);
        pTextBox->CreateSub ( this, "POINT_SHOP_ITEM_LIST_NODE_PRICE", UI_FLAG_DEFAULT );
        pTextBox->SetFont( pFont9 );
        pTextBox->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
        pTextBox->SetAutoChangeFontSize( false );
        RegisterControl( pTextBox );
        m_pPrice = pTextBox;
    }

    const std::string labels[]={gsfeature::Thai(L"\u0e0b\u0e37\u0e49\u0e2d"),
        gsfeature::Thai(L"\u0e2a\u0e48\u0e07")};
    for(int i=0;i<2;++i){
        auto* button=new gsfeature::ClassicTextButton(m_pEngineDevice);
        button->CreateSub(this,"BASIC_TEXT_BUTTON18",UI_FLAG_XSIZE,POINT_SHOP_BUY+i);
        button->CreateBaseButton("BASIC_TEXT_BUTTON18",CBasicTextButton::SIZE18,
            CBasicButton::CLICK_FLIP,labels[i].c_str(),_DEFAULT_FONT_FLAG);
        gsfeature::Place(button,UIRECT(43.f+i*73.f,39,70,18));
        button->FullLabel(labels[i]);RegisterControl(button);
        if(i==0)m_pBuy=button;else m_pSend=button;
    }
    SetActionsEnabled(false);
}

void CPointShopNode::Update( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
    m_Action=ACTION_NONE;
    CUIGroup::Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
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

    // Layout before parsing text. Long names stay at a readable 9pt and use
    // the native single-line ellipsis instead of shrinking toward 1pt.
    const UIRECT node = GetGlobalPos();
    const UIRECT name(43,2,144,18), price(43,21,144,18);
    m_pName->SetLocalPos(name);
    m_pName->SetGlobalPos(UIRECT(node.left+name.left,node.top+name.top,name.sizeX,name.sizeY));
    m_pPrice->SetLocalPos(price);
    m_pPrice->SetGlobalPos(UIRECT(node.left+price.left,node.top+price.top,price.sizeX,price.sizeY));
    m_pName->ClearText();
    m_pName->AddOneLineText( m_Name.c_str(), true, NS_UITEXTCOLOR::WHITE );

	std::string strPrice=std::string(NS_UITEXTCONTROL::MAKE_MONEY_FORMAT(_Price,3,","))+" "+gsfeature::PointUnit();
    DWORD dwPriceColor = D3DCOLOR_ARGB( 0xFF,0xFF,0xCC,0x00 );
    m_pPrice->ClearText();
    m_pPrice->AddOneLineText( strPrice.c_str(), true, dwPriceColor);
}

void CPointShopNode::ResetItem()
{
    m_sID = NATIVEID_NULL();m_Name.clear();m_Price=0;m_Currency=0;m_Action=ACTION_NONE;
    m_pImage->ResetItem();m_pImage->SetVisibleSingle(FALSE);
    m_pName->ClearText();m_pPrice->ClearText();SetActionsEnabled(false);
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
